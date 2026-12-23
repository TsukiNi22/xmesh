// The native side of the page of a node: window.xmeshNative
package io.github.tsukini22.xmesh;

import android.app.Activity;
import android.webkit.WebView;
import io.github.tsukini22.x.shell.Hook;

public final class XmeshHook implements Hook {
	private static final String NAME = "xmeshNative";

	private Bridge _bridge;
	private WebView _web;

	// The shell only loads pages of the pinned host in this view: nothing else reaches the interface
	@Override
	public void opening(Activity activity, WebView web, String origin) {
		this.closed();
		this._web = web;
		this._bridge = new Bridge(activity, web, origin);
		web.addJavascriptInterface(this._bridge, NAME);
	}

	@Override
	public void closed() {
		if (this._web != null) this._web.removeJavascriptInterface(NAME);
		if (this._bridge != null) this._bridge.close();
		this._web = null;
		this._bridge = null;
	}
}
