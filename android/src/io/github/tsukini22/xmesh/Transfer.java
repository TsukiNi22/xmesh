// The HTTP side of the link from the phone: chunks of a capture up, a model down
package io.github.tsukini22.xmesh;

import android.content.ContentResolver;
import android.content.ContentValues;
import android.content.Context;
import android.net.Uri;
import android.os.Build;
import android.os.Environment;
import android.provider.MediaStore;
import io.github.tsukini22.x.shell.PinnedConnection;
import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.io.RandomAccessFile;
import javax.net.ssl.HttpsURLConnection;
import org.json.JSONObject;

final class Transfer {
	private static final int ATTEMPTS = 5; // of an upload which lost the network
	private static final int TIMEOUT = 120000; // ms

	interface Progress {
		void at(int percent);
	}

	// An answer of the node which says no: not worth another attempt
	private static final class Refused extends IOException {
		Refused(String reason) {super(reason);}
	}

	private final Context _context;
	private final String _origin;
	private final String _token;

	Transfer(Context context, String origin, String token) {
		this._context = context;
		this._origin = origin;
		this._token = token;
	}

	// The node keeps what it received: each attempt goes on from there
	void send(File file, Progress progress) throws Exception {
		for (int attempt = 1;; ++attempt) {
			try {
				this.upload(file, progress);
				return;
			} catch (Refused e) {
				throw e;
			} catch (IOException e) {
				if (attempt >= ATTEMPTS) throw e;
				Thread.sleep(2000L * attempt);
			}
		}
	}

	private void upload(File file, Progress progress) throws Exception {
		long size = file.length();
		JSONObject body = new JSONObject().put("name", file.getName()).put("size", size);
		JSONObject started = this.post("/api/upload", body.toString().getBytes("UTF-8"));
		String id = started.getString("id");
		long offset = started.getLong("offset");
		byte[] chunk = new byte[started.getInt("chunk")];

		try (RandomAccessFile in = new RandomAccessFile(file, "r")) {
			while (offset < size) {
				int count = (int) Math.min(chunk.length, size - offset);

				progress.at((int) (offset * 100 / size));
				in.seek(offset);
				in.readFully(chunk, 0, count);

				byte[] part = chunk;

				if (count != chunk.length) {
					part = new byte[count];
					System.arraycopy(chunk, 0, part, 0, count);
				}
				offset = this.post("/api/upload/" + id + "?offset=" + offset, part).getLong("offset");
			}
		}
		this.post("/api/finish/" + id, new byte[0]);
	}

	// Into the downloads of the phone, its name is returned
	String save(String path, String name) throws Exception {
		String safe = name.replaceAll("[^A-Za-z0-9._-]", "_");
		HttpsURLConnection connection = this.open(path);

		try {
			this.check(connection);
			if (Build.VERSION.SDK_INT < 29) {
				File folder = this._context.getExternalFilesDir(Environment.DIRECTORY_DOWNLOADS);

				try (InputStream in = connection.getInputStream(); OutputStream out = new FileOutputStream(new File(folder, safe))) {
					copy(in, out);
				}
				return safe;
			}

			ContentResolver resolver = this._context.getContentResolver();
			ContentValues values = new ContentValues();

			values.put(MediaStore.MediaColumns.DISPLAY_NAME, safe);
			values.put(MediaStore.MediaColumns.MIME_TYPE, safe.endsWith(".glb") ? "model/gltf-binary" : "text/plain");
			values.put(MediaStore.MediaColumns.IS_PENDING, 1);

			Uri target = resolver.insert(MediaStore.Downloads.EXTERNAL_CONTENT_URI, values);

			if (target == null) throw new IOException("no place in the downloads");
			try (InputStream in = connection.getInputStream(); OutputStream out = resolver.openOutputStream(target)) {
				copy(in, out);
			} catch (Exception e) {
				resolver.delete(target, null, null); // never a half written model
				throw e;
			}
			values.clear();
			values.put(MediaStore.MediaColumns.IS_PENDING, 0);
			resolver.update(target, values, null, null);
			return safe;
		} finally {
			connection.disconnect();
		}
	}

	private static void copy(InputStream in, OutputStream out) throws IOException {
		byte[] buffer = new byte[1 << 16];

		for (int n; (n = in.read(buffer)) > 0;) out.write(buffer, 0, n);
	}

	private HttpsURLConnection open(String path) throws Exception {
		HttpsURLConnection connection = PinnedConnection.open(this._context, this._origin, path);

		connection.setReadTimeout(TIMEOUT);
		connection.setRequestProperty("Authorization", "Bearer " + this._token);
		return connection;
	}

	private JSONObject post(String path, byte[] body) throws Exception {
		HttpsURLConnection connection = this.open(path);

		try {
			connection.setRequestMethod("POST");
			connection.setDoOutput(true);
			connection.setFixedLengthStreamingMode(body.length);
			try (OutputStream out = connection.getOutputStream()) {
				out.write(body);
			}
			this.check(connection);
			try (InputStream in = connection.getInputStream()) {
				ByteArrayOutputStream out = new ByteArrayOutputStream();

				copy(in, out);
				return new JSONObject(new String(out.toByteArray(), "UTF-8"));
			}
		} finally {
			connection.disconnect();
		}
	}

	private void check(HttpsURLConnection connection) throws Exception {
		int status = connection.getResponseCode();

		if (status == 200) return;

		String reason = "HTTP " + status;

		try (InputStream in = connection.getErrorStream()) {
			ByteArrayOutputStream out = new ByteArrayOutputStream();

			if (in != null) copy(in, out);
			reason = new JSONObject(new String(out.toByteArray(), "UTF-8")).optString("error", reason);
		} catch (Exception e) { /* the status says enough */ }
		throw new Refused(reason);
	}
}
