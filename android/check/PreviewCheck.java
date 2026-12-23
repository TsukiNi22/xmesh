// Checks of the preview of a walk, run by ../check.sh
package io.github.tsukini22.xmesh;

import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.util.Arrays;

public final class PreviewCheck {
	private static final int WIDTH = 160;
	private static final int HEIGHT = 90;
	private static int failures = 0;

	private static void check(boolean passed, String what) {
		if (passed) return;
		System.err.println("failed: " + what);
		++failures;
	}

	// A flat wall 1 m in front of a camera at the origin, seen a few times
	private static Preview wall(int times) {
		Preview preview = new Preview();
		short[] depth = new short[WIDTH * HEIGHT];
		float[] pose = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};

		Arrays.fill(depth, (short) 1000);
		for (int i = 0; i < times; ++i) preview.integrate(depth, WIDTH, HEIGHT, 130, 130, 80, 45, pose);
		return preview;
	}

	private static void surface() {
		Preview.Surface surface = wall(4).surface();
		float[] v = surface.vertices;
		int[] t = surface.triangles;
		boolean flat = true;
		boolean facing = true;

		check(t.length > 300, "a wall gives triangles");
		for (int i = 2; i < v.length; i += 3) flat &= Math.abs(v[i] + 1) < 0.005f;
		check(flat, "the surface is where the wall is");
		for (int i = 0; i < t.length; i += 3) {
			int a = t[i] * 3;
			int b = t[i + 1] * 3;
			int c = t[i + 2] * 3;

			// z of the normal: towards the camera, or flat when the triangle has no area
			facing &= (v[b] - v[a]) * (v[c + 1] - v[a + 1]) - (v[b + 1] - v[a + 1]) * (v[c] - v[a]) >= 0;
		}
		check(facing, "the triangles face the camera");
	}

	private static void points() {
		Preview preview = wall(4);
		float[] all = preview.points(100000);
		float[] few = preview.points(100);

		check(all.length > 300 && all.length % 3 == 0, "points on the wall");
		check(few.length > 0 && few.length <= 300, "no more points than asked");
	}

	private static void nothing() {
		Preview preview = new Preview();

		preview.integrate(new short[WIDTH * HEIGHT], WIDTH, HEIGHT, 130, 130, 80, 45, new float[16]);
		check(preview.empty(), "an unknown depth adds nothing");
		check(preview.surface().triangles.length == 0 && preview.points(10).length == 0, "nothing seen, nothing made");
	}

	private static void file() throws IOException {
		ByteArrayOutputStream out = new ByteArrayOutputStream();
		Preview preview = wall(4);
		Preview.Surface surface = preview.surface();

		preview.write(out);

		String text = new String(out.toByteArray(), StandardCharsets.ISO_8859_1);
		int body = text.indexOf("end_header\n") + "end_header\n".length();

		check(text.startsWith("ply\nformat binary_little_endian 1.0\n"), "the header of a PLY");
		check(out.size() - body == surface.vertices.length * 4 + surface.triangles.length / 3 * 13, "the size of the body");
	}

	public static void main(String[] args) throws IOException {
		surface();
		points();
		nothing();
		file();
		if (failures > 0) System.exit(1);
		System.out.println("preview: ok");
	}
}
