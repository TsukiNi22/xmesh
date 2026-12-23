// A capture folder into its .xcap: a zip of stored entries, the only kind xmesh reads
package io.github.tsukini22.xmesh;

import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.nio.charset.StandardCharsets;
import java.util.Arrays;
import java.util.zip.CRC32;
import java.util.zip.ZipEntry;
import java.util.zip.ZipOutputStream;

final class XcapWriter {
	static final int FORMAT = 1;

	private XcapWriter() {}

	static String quoted(String text) {
		return "\"" + text.replace("\\", "\\\\").replace("\"", "\\\"").replaceAll("\\p{Cntrl}", " ") + "\"";
	}

	static String manifest(String mode, String name, String device, String created) {
		return "format = " + FORMAT + "\n"
			+ "mode = " + quoted(mode) + "\n"
			+ "name = " + quoted(name) + "\n"
			+ "device = " + quoted(device) + "\n"
			+ "created = " + quoted(created) + "\n";
	}

	static void write(File file, String text) throws IOException {
		try (FileOutputStream out = new FileOutputStream(file)) {
			out.write(text.getBytes(StandardCharsets.UTF_8));
		}
	}

	// folder: manifest.toml, camera.json, images/ and, when taken, background.jpg. The archive appears once it is whole
	static void pack(File folder, File archive) throws IOException {
		File partial = new File(archive.getPath() + ".part");

		try (ZipOutputStream zip = new ZipOutputStream(new FileOutputStream(partial))) {
			store(zip, new File(folder, "manifest.toml"), "manifest.toml");
			store(zip, new File(folder, "camera.json"), "camera.json");

			File background = new File(folder, "background.jpg");

			if (background.isFile()) store(zip, background, "background.jpg");

			File[] images = new File(folder, "images").listFiles();

			if (images == null) throw new IOException("no photo");
			Arrays.sort(images);
			for (File image: images) store(zip, image, "images/" + image.getName());
		} catch (IOException e) {
			partial.delete();
			throw e;
		}
		if (!partial.renameTo(archive)) throw new IOException("not written: " + archive.getName());
	}

	// A stored entry gives its size and checksum before its bytes: the file is read twice
	private static void store(ZipOutputStream zip, File file, String name) throws IOException {
		CRC32 crc = new CRC32();
		byte[] buffer = new byte[1 << 16];
		long size = 0;

		try (InputStream in = new FileInputStream(file)) {
			for (int n; (n = in.read(buffer)) > 0;) {
				crc.update(buffer, 0, n);
				size += n;
			}
		}

		ZipEntry entry = new ZipEntry(name);

		entry.setMethod(ZipEntry.STORED);
		entry.setSize(size);
		entry.setCompressedSize(size);
		entry.setCrc(crc.getValue());
		zip.putNextEntry(entry);
		try (InputStream in = new FileInputStream(file)) {
			for (int n; (n = in.read(buffer)) > 0;) zip.write(buffer, 0, n);
		}
		zip.closeEntry();
	}
}
