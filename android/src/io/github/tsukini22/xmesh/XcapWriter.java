// A capture folder into its .xcap: a zip of stored entries, the only kind xmesh reads
package io.github.tsukini22.xmesh;

import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.nio.charset.StandardCharsets;
import java.util.Arrays;
import java.util.Map;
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

	// <photo, position of the camera in metres, Y up>: the format of poses.json
	static String poses(Map<String, float[]> poses) {
		StringBuilder text = new StringBuilder("{\"images\": {");
		String separator = "";

		for (Map.Entry<String, float[]> pose: poses.entrySet()) {
			float[] at = pose.getValue();

			text.append(separator).append(quoted(pose.getKey())).append(": [")
				.append(at[0]).append(", ").append(at[1]).append(", ").append(at[2]).append(']');
			separator = ", ";
		}
		return text.append("}}\n").toString();
	}

	static void write(File file, String text) throws IOException {
		write(file, text.getBytes(StandardCharsets.UTF_8));
	}

	// The file appears once it is whole: an application stopped or a phone full never leaves half of it
	static void write(File file, byte[] data) throws IOException {
		File partial = new File(file.getPath() + ".part");

		try (FileOutputStream out = new FileOutputStream(partial)) {
			out.write(data);
		} catch (IOException e) {
			partial.delete();
			throw e;
		}
		if (!partial.renameTo(file)) throw new IOException("not written: " + file.getName());
	}

	// folder: manifest.toml, camera.json, images/ and, when there are, poses.json, background.jpg and preview.ply.
	// The archive appears once it is whole
	static void pack(File folder, File archive) throws IOException {
		File partial = new File(archive.getPath() + ".part");

		try (ZipOutputStream zip = new ZipOutputStream(new FileOutputStream(partial))) {
			store(zip, new File(folder, "manifest.toml"), "manifest.toml");
			store(zip, new File(folder, "camera.json"), "camera.json");

			for (String name: new String[]{"poses.json", "background.jpg", "preview.ply"}) {
				File file = new File(folder, name);

				if (file.isFile()) store(zip, file, name);
			}

			File[] images = new File(folder, "images").listFiles();

			if (images == null) throw new IOException("no photo");
			Arrays.sort(images);
			for (File image: images)
				if (image.getName().endsWith(".jpg")) store(zip, image, "images/" + image.getName()); // not a half written one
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
