// What the page of a node asks of the phone: scan, send a capture, keep a model
package io.github.tsukini22.xmesh;

import android.app.Activity;
import android.content.Intent;
import android.os.Build;
import android.webkit.JavascriptInterface;
import android.webkit.WebView;
import java.io.File;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import org.json.JSONArray;
import org.json.JSONObject;

final class Bridge {
	// The only paths a page may have saved
	private static final String SAVABLE = "/api/(result|log)/[A-Za-z0-9_-]+";

	private final Activity _activity;
	private final WebView _web;
	private final String _origin;
	private final ExecutorService _worker = Executors.newSingleThreadExecutor(); // one transfer at a time

	Bridge(Activity activity, WebView web, String origin) {
		this._activity = activity;
		this._web = web;
		this._origin = origin;
	}

	void close() {this._worker.shutdownNow();}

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

		if (file != null && !file.delete()) this.call("nativeFailed", "not deleted: " + name);
	}

	@JavascriptInterface
	public void send(String name, String token) {
		File file = new CaptureStore(this._activity).find(name);

		if (file == null) {
			this.call("nativeFailed", "no such capture: " + name);
			return;
		}
		this._worker.execute(() -> {
			try {
				new Transfer(this._activity, this._origin, token).send(file,
					percent -> this.script("window.xmesh.nativeProgress(" + JSONObject.quote(name) + "," + percent + ")"));
				this.call("nativeSent", name);
			} catch (Exception e) {
				this.call("nativeFailed", e.getMessage());
			}
		});
	}

	@JavascriptInterface
	public void save(String path, String name, String token) {
		if (path == null || !path.matches(SAVABLE)) return;
		this._worker.execute(() -> {
			try {
				this.call("nativeSaved", new Transfer(this._activity, this._origin, token).save(path, name));
			} catch (Exception e) {
				this.call("nativeFailed", e.getMessage());
			}
		});
	}

	private void call(String function, String text) {
		this.script("window.xmesh." + function + "(" + JSONObject.quote(String.valueOf(text)) + ")");
	}

	private void script(String code) {
		this._web.post(() -> this._web.evaluateJavascript(code, null));
	}
}
