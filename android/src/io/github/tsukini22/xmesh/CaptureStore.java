// The captures kept by the application, private to it until they are sent
package io.github.tsukini22.xmesh;

import android.content.Context;
import java.io.File;
import java.util.Arrays;

final class CaptureStore {
	static final String EXTENSION = ".xcap";

	private final File _root;

	CaptureStore(Context context) {
		this._root = new File(context.getFilesDir(), "captures");
		this._root.mkdirs();
	}

	// The newest first
	File[] captures() {
		File[] files = this._root.listFiles((folder, name) -> name.endsWith(EXTENSION));

		if (files == null) return new File[0];
		Arrays.sort(files, (a, b) -> b.getName().compareTo(a.getName()));
		return files;
	}

	// Only a capture of the list: a name is never used as a path
	File find(String name) {
		for (File file: this.captures())
			if (file.getName().equals(name)) return file;
		return null;
	}

	File archive(String name) {return new File(this._root, name + EXTENSION);}

	// Where the photos of the capture under way go
	File folder(String name) {return new File(this._root, name);}

	// The name of a capture started and never saved, null: none
	String unfinished() {
		File[] folders = this._root.listFiles(File::isDirectory);

		return folders == null || folders.length == 0 ? null : folders[0].getName();
	}

	static void delete(File folder) {
		File[] files = folder.listFiles();

		if (files != null)
			for (File file: files) delete(file);
		folder.delete();
	}
}
