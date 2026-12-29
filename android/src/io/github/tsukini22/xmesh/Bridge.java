// What the page of a node asks of the phone: scan, send a capture, keep a model
package io.github.tsukini22.xmesh;

import android.app.Activity;
import android.content.Context;
import android.content.Intent;
import android.os.Build;
import android.webkit.JavascriptInterface;
import android.webkit.WebView;
import java.io.File;
import java.util.Set;
import java.util.concurrent.ConcurrentHashMap;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import org.json.JSONArray;
import org.json.JSONObject;

final class Bridge {
	// The only paths a page may have saved
	private static final String SAVABLE = "/api/(result|log)/[A-Za-z0-9_-]+";

	// Transfers belong to the application: they go on when the page is left, and its next page is told
	private static final ExecutorService WORKER = Executors.newSingleThreadExecutor(); // one transfer at a time
	private static final Set<String> UNDER_WAY = ConcurrentHashMap.newKeySet(); // never twice the same
	private static volatile WebView page; // the one now shown, null: none

	private final Activity _activity;
	private final String _origin;

	Bridge(Activity activity, WebView web, String origin) {
		this._activity = activity;
		this._origin = origin;
		page = web;
		awake();
	}

	void close() {page = null;}

	@JavascriptInterface
	public String name() {return Build.MODEL;}

	@JavascriptInterface
	public void capture() {
		this._activity.runOnUiThread(() -> this._activity.startActivity(new Intent(this._activity, CaptureActivity.class)));
	}

	@JavascriptInterface
	public String captures() {
		JSONArray out = new JSONArray();

		try {
			for (File file: new CaptureStore(this._activity).captures())
				out.put(new JSONObject().put("name", file.getName()).put("size", file.length()));
		} catch (Exception e) {
			return "[]";
		}
		return out.toString();
	}

	@JavascriptInterface
	public void remove(String name) {
		File file = new CaptureStore(this._activity).find(name);

		if (UNDER_WAY.contains(name)) call("nativeError", "being sent: " + name);
		else if (file != null && !file.delete()) call("nativeError", "not deleted: " + name);
	}

	@JavascriptInterface
	public void send(String name, String token) {
		Context context = this._activity.getApplicationContext();
		File file = new CaptureStore(context).find(name);

		if (file == null) {
			call("nativeFailed", name, "no such capture");
			return;
		}
		if (!UNDER_WAY.add(name)) return;
		awake();
		WORKER.execute(() -> {
			try {
				new Transfer(context, this._origin, token).send(file, new Transfer.Watcher() {
					@Override
					public void at(int percent) {script("nativeProgress", JSONObject.quote(name) + "," + percent);}

					@Override
					public void waiting(int seconds) {script("nativeWaiting", JSONObject.quote(name) + "," + seconds);}
				});
				done(name);
				call("nativeSent", name);
			} catch (Exception e) {
				done(name);
				call("nativeFailed", name, e.getMessage());
			}
		});
	}

	@JavascriptInterface
	public void save(String path, String name, String token) {
		if (path == null || !path.matches(SAVABLE) || !UNDER_WAY.add(path)) return;

		Context context = this._activity.getApplicationContext();

		awake();
		WORKER.execute(() -> {
			try {
				String saved = new Transfer(context, this._origin, token).save(path, name, new Transfer.Watcher() {
					@Override
					public void at(int percent) {script("nativeDownloading", String.valueOf(percent));}

					@Override
					public void waiting(int seconds) {script("nativeWaiting", JSONObject.quote(name) + "," + seconds);}
				});

				done(path);
				call("nativeSaved", saved);
			} catch (Exception e) {
				done(path);
				call("nativeNotSaved", name, e.getMessage());
			}
		});
	}

	private static void done(String key) {
		UNDER_WAY.remove(key);
		awake();
	}

	// The screen stays on while something is under way: a phone which sleeps cuts its network
	private static void awake() {
		WebView web = page;

		if (web != null) web.post(() -> web.setKeepScreenOn(!UNDER_WAY.isEmpty()));
	}

	private static void call(String function, String text) {
		script(function, JSONObject.quote(String.valueOf(text)));
	}

	private static void call(String function, String name, String text) {
		script(function, JSONObject.quote(String.valueOf(name)) + "," + JSONObject.quote(String.valueOf(text)));
	}

	private static void script(String function, String arguments) {
		WebView web = page;

		if (web != null) web.post(() -> web.evaluateJavascript("window.xmesh." + function + "(" + arguments + ")", null));
	}
}
