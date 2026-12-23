// The capture under way: its folder of photos, kept until it is saved or discarded
package io.github.tsukini22.xmesh;

import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.text.SimpleDateFormat;
import java.util.Date;
import java.util.LinkedHashMap;
import java.util.Locale;
import java.util.Map;

final class CaptureSession {
	static final int MAX_PHOTOS = 600;

	private final CaptureStore _store;
	private final String _name;
	private final File _folder;
	private volatile int _count;
	private final Map<String, float[]> _poses = new LinkedHashMap<>(); // of the photos of this walk

	// A folder left by a stopped application is taken back, not lost
	CaptureSession(CaptureStore store) {
		this._store = store;

		String left = store.unfinished();

		this._name = left != null ? left : "scan-" + new SimpleDateFormat("yyyyMMdd-HHmmss", Locale.ROOT).format(new Date());
		this._folder = store.folder(this._name);

		File[] photos = new File(this._folder, "images").listFiles();

		if (photos != null)
			for (File photo: photos) this._count = Math.max(this._count, number(photo.getName()));
	}

	private static int number(String name) {
		return name.matches("\\d{4}\\.jpg") ? Integer.parseInt(name.substring(0, 4)) : 0;
	}

	int count() {return this._count;}

	// The number of the next photo, taken at once: two writes never share one
	int reserve() {return ++this._count;}

	File write(int number, byte[] jpeg) throws IOException {
		File images = new File(this._folder, "images");

		if (!images.isDirectory() && !images.mkdirs()) throw new IOException("folder not made");

		File photo = new File(images, photo(number));

		try (FileOutputStream out = new FileOutputStream(photo)) {
			out.write(jpeg);
		}
		return photo;
	}

	private static String photo(int number) {
		return String.format(Locale.ROOT, "%04d.jpg", number);
	}

	// Where the phone was for that photo (ARCore). The positions of one walk only: a file left by an earlier one is replaced
	void pose(int number, float[] position) throws IOException {
		this._poses.put(photo(number), position.clone());
		XcapWriter.write(new File(this._folder, "poses.json"), XcapWriter.poses(this._poses));
	}

	// The scene without the object (turntable), one a capture: the last one taken
	void writeBackground(byte[] jpeg) throws IOException {
		if (!this._folder.isDirectory() && !this._folder.mkdirs()) throw new IOException("folder not made");
		try (FileOutputStream out = new FileOutputStream(new File(this._folder, "background.jpg"))) {
			out.write(jpeg);
		}
	}

	// The surface the depth sensor saw during this walk. Nothing seen: the file of an earlier walk goes, its frame being another
	void writePreview(Preview preview) throws IOException {
		File file = new File(this._folder, "preview.ply");

		if (preview.empty()) {
			if (file.exists() && !file.delete()) throw new IOException("old preview not removed");
			return;
		}

		File partial = new File(file.getPath() + ".part");

		try (FileOutputStream out = new FileOutputStream(partial)) {
			preview.write(out);
		} catch (IOException e) {
			partial.delete();
			throw e;
		}
		if (!partial.renameTo(file)) throw new IOException("preview not written");
	}

	// Saved as one .xcap, the folder removed once the archive is whole
	String save(String mode, String device, String camera) throws IOException {
		String created = new SimpleDateFormat("yyyy-MM-dd HH:mm:ss", Locale.ROOT).format(new Date());
		File archive = this._store.archive(this._name);

		XcapWriter.write(new File(this._folder, "manifest.toml"), XcapWriter.manifest(mode, this._name, device, created));
		XcapWriter.write(new File(this._folder, "camera.json"), camera);
		XcapWriter.pack(this._folder, archive);
		CaptureStore.delete(this._folder);
		return archive.getName();
	}

	void discard() {CaptureStore.delete(this._folder);}
}
