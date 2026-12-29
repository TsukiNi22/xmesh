// The HTTP side of the link from the phone: chunks of a capture up, a model down
package io.github.tsukini22.xmesh;

import android.content.ContentResolver;
import android.content.ContentValues;
import android.content.Context;
import android.net.Uri;
import android.os.Build;
import android.os.Environment;
import android.os.SystemClock;
import android.provider.MediaStore;
import io.github.tsukini22.x.shell.Shell;
import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.io.RandomAccessFile;
import java.security.MessageDigest;
import javax.net.ssl.HttpsURLConnection;
import org.json.JSONObject;

final class Transfer {
	private static final int TIMEOUT = 120000; // ms
	private static final long PATIENCE = 600000; // ms without going forward before an upload or a download is given up
	private static final long LONGEST = 30000; // ms between two attempts

	// Where a transfer is, or how long it waits before it tries again
	interface Watcher {
		void at(int percent);
		void waiting(int seconds);
	}

	// An answer of the node which says no
	private static final class Refused extends IOException {
		final int status; // HTTP, 0: not an answer of the node
		final long offset; // where the node is in the upload, -1: not told

		Refused(String reason, int status, long offset) {
			super(reason);
			this.status = status;
			this.offset = offset;
		}

		// Worth another attempt: the computer is busy or not ready
		boolean passing() {
			return this.status == 408 || this.status == 429 || this.status == 500 || this.status == 502 || this.status == 503 || this.status == 504;
		}
	}

	private final Context _context;
	private final String _origin;
	private final String _token;
	private long _moved; // ms awake, when the transfer last went forward
	private long _delay; // ms before the next attempt, 0: none failed since

	Transfer(Context context, String origin, String token) {
		this._context = context;
		this._origin = origin;
		this._token = token;
	}

	// The node knows an upload by its digest and keeps what it received: after a cut it goes on from there.
	// One upload for the whole call, so that a lost answer never makes a second model
	void send(File file, Watcher watcher) throws Exception {
		String digest = digest(file);
		long size = file.length();
		byte[] body = new JSONObject().put("name", file.getName()).put("size", size).put("sha256", digest).toString().getBytes("UTF-8");
		String id = null;
		long offset = 0;
		int chunk = 0;
		boolean restarted = false;

		this.moved();
		try (RandomAccessFile in = new RandomAccessFile(file, "r")) {
			while (true) {
				try {
					if (id == null) {
						JSONObject started = this.post("/api/upload", body);

						offset = started.getLong("offset");
						chunk = started.getInt("chunk");
						id = started.getString("id");
					}
					while (offset < size) {
						watcher.at((int) (offset * 100 / size));
						offset = this.post("/api/upload/" + id + "?offset=" + offset, part(in, offset, (int) Math.min(chunk, size - offset)))
							.getLong("offset");
						this.moved();
					}
					watcher.at(100);
					this.post("/api/finish/" + id, new byte[0]);
					return;
				} catch (Refused e) {
					if (e.status == 409 && e.offset >= 0 && e.offset != offset) offset = e.offset; // a piece whose answer was lost
					else if ("unknown upload".equals(e.getMessage()) && !restarted) { // the computer was restarted
						restarted = true;
						id = null;
					} else if (e.passing()) this.pause(e, watcher);
					else throw e;
				} catch (IOException e) {
					this.pause(e, watcher);
				}
			}
		}
	}

	// A file of the phone which cannot be read is not a lost network
	private static byte[] part(RandomAccessFile in, long offset, int count) throws Refused {
		byte[] part = new byte[count];

		try {
			in.seek(offset);
			in.readFully(part);
		} catch (IOException e) {
			throw new Refused("the capture could not be read", 0, -1);
		}
		return part;
	}

	private void moved() {
		this._moved = SystemClock.uptimeMillis(); // the sleep of the phone does not count
		this._delay = 0;
	}

	// Before another attempt, or the failure for good once nothing went forward for too long
	private void pause(IOException failure, Watcher watcher) throws IOException, InterruptedException {
		if (SystemClock.uptimeMillis() - this._moved > PATIENCE) throw failure;
		this._delay = this._delay == 0 ? 1000 : Math.min(this._delay * 2, LONGEST);
		watcher.waiting((int) (this._delay / 1000));
		Thread.sleep(this._delay);
	}

	private static String digest(File file) throws Exception {
		MessageDigest sha = MessageDigest.getInstance("SHA-256");
		byte[] buffer = new byte[1 << 16];
		StringBuilder hex = new StringBuilder();

		try (InputStream in = new FileInputStream(file)) {
			for (int n; (n = in.read(buffer)) > 0;) sha.update(buffer, 0, n);
		}
		for (byte b : sha.digest()) hex.append(String.format("%02x", b & 0xff));
		return hex.toString();
	}

	// Into the downloads of the phone, its name is returned
	String save(String path, String name, Watcher watcher) throws Exception {
		String safe = name.replaceAll("[^A-Za-z0-9._-]", "_");

		if (Build.VERSION.SDK_INT < 29) {
			File folder = this._context.getExternalFilesDir(Environment.DIRECTORY_DOWNLOADS);
			File part = new File(folder, safe + ".part"); // never a half written model under its name

			try (OutputStream out = new FileOutputStream(part)) {
				this.fetch(path, out, watcher);
			} catch (Exception e) {
				part.delete();
				throw e;
			}
			if (!part.renameTo(new File(folder, safe))) {
				part.delete();
				throw new IOException("the download was not written");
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
		try {
			try (OutputStream out = resolver.openOutputStream(target)) {
				this.fetch(path, out, watcher);
			}
		} catch (Exception e) {
			resolver.delete(target, null, null); // never a half written model
			throw e;
		}
		values.clear();
		values.put(MediaStore.MediaColumns.IS_PENDING, 0);
		resolver.update(target, values, null, null);
		return safe;
	}

	// One piece of a file and the size the node announces for the whole
	private static final class Piece {
		final byte[] data;
		final long size;

		Piece(byte[] data, long size) {
			this.data = data;
			this.size = size;
		}
	}

	// The file comes in pieces: each request starts where the last one ended, up to the announced size.
	// Only a whole piece is written: a cut one is asked again
	private void fetch(String path, OutputStream out, Watcher watcher) throws Exception {
		long offset = 0;
		long size = -1;

		this.moved();
		do {
			Piece piece;

			try {
				piece = this.piece(path + "?offset=" + offset);
			} catch (Refused e) {
				if (!e.passing()) throw e;
				this.pause(e, watcher);
				continue;
			} catch (IOException e) {
				this.pause(e, watcher);
				continue;
			}
			if (size < 0) size = piece.size;
			if (piece.size != size || offset + piece.data.length > size || piece.data.length == 0 && offset < size)
				throw new IOException("the file did not arrive whole");
			out.write(piece.data);
			offset += piece.data.length;
			this.moved();
			if (offset < size) watcher.at((int) (offset * 100 / size));
		} while (size < 0 || offset < size);
	}

	private Piece piece(String path) throws Exception {
		HttpsURLConnection connection = this.open(path);

		try {
			this.check(connection);

			String announced = connection.getHeaderField("X-File-Size");

			if (announced == null) throw new Refused("no size announced", 0, -1);
			try (InputStream in = connection.getInputStream()) {
				return new Piece(read(in), Long.parseLong(announced));
			}
		} finally {
			connection.disconnect();
		}
	}

	private static byte[] read(InputStream in) throws IOException {
		ByteArrayOutputStream out = new ByteArrayOutputStream();
		byte[] buffer = new byte[1 << 16];

		for (int n; (n = in.read(buffer)) > 0;) out.write(buffer, 0, n);
		return out.toByteArray();
	}

	private HttpsURLConnection open(String path) throws Exception {
		HttpsURLConnection connection = Shell.openPinned(this._context, this._origin, path);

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
				return new JSONObject(new String(read(in), "UTF-8"));
			}
		} finally {
			connection.disconnect();
		}
	}

	private void check(HttpsURLConnection connection) throws Exception {
		int status = connection.getResponseCode();

		if (status == 200) return;

		String reason = "HTTP " + status;
		long offset = -1;

		try (InputStream in = connection.getErrorStream()) {
			if (in != null) {
				JSONObject error = new JSONObject(new String(read(in), "UTF-8"));

				reason = error.optString("error", reason);
				offset = error.optLong("offset", -1);
			}
		} catch (Exception e) { /* the status says enough */ }
		if (status == 401) reason = "the pairing is over: pair this phone again";
		throw new Refused(reason, status, offset);
	}
}
