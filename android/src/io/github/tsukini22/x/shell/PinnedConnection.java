// The connection of the shell to its pinned host, for the native code of xmesh.
// Pins is private to the package of the shell: this class goes away once libx makes it public
package io.github.tsukini22.x.shell;

import android.content.Context;
import javax.net.ssl.HttpsURLConnection;

public final class PinnedConnection {
	private PinnedConnection() {}

	// A connection to origin + path which only trusts the certificate accepted for the host
	public static HttpsURLConnection open(Context context, String origin, String path) throws Exception {
		Config config = new Config(context);
		Hosts hosts = new Hosts(context.getSharedPreferences(config.preferences, Context.MODE_PRIVATE));
		String pin = hosts.pin();

		// Never without a pin: the certificates of the system are not the ones of a node
		if (pin.isEmpty()) throw new IllegalStateException("no pinned host");
		return Pins.open(origin + path, pin, config.userAgent());
	}
}
