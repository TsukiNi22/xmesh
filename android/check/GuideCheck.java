// The plain Java of the application: the guide and the manifest of a capture
package io.github.tsukini22.xmesh;

public final class GuideCheck {
	private static int failures = 0;

	private static void check(boolean passed, String what) {
		if (passed) return;
		System.err.println("failed: " + what);
		++failures;
	}

	public static void main(String[] args) {
		float[] down = {1, 0, 0, 0, 1, 0, 0, 0, 1}; // lying flat: the camera looks at the floor
		double[] direction = Guide.direction(down);

		check(Math.abs(Math.toDegrees(direction[1]) + 90) < 1e-6, "a flat phone looks down");

		check(Guide.sector(-Math.PI) == 0, "first sector");
		check(Guide.sector(Math.PI) == 0, "the circle closes");
		check(Guide.sector(0) == Guide.SECTORS / 2, "middle sector");

		Guide object = new Guide(false);

		check(object.ring(Math.toRadians(-70)) == 0, "object from above");
		check(object.ring(Math.toRadians(0)) == 2, "object from its side");
		check(object.percent() == 0, "nothing covered");
		check(object.cover(0, 0), "a new direction");
		check(!object.cover(0, 0), "the same direction");
		check(object.percent() == 1, "one cell");

		Guide place = new Guide(true);

		check(place.ring(Math.toRadians(-45)) == 0, "floor of a room");
		check(place.ring(Math.toRadians(45)) == 2, "ceiling of a room");

		int[] flat = new int[16 * 16];
		int[] squares = new int[16 * 16];

		for (int i = 0; i < squares.length; ++i) squares[i] = ((i % 16) / 2 + (i / 16) / 2) % 2 == 0 ? 0xffffff : 0;
		check(Guide.sharpness(flat, 16, 16) == 0, "a flat image has no edge");
		check(Guide.sharpness(squares, 16, 16) > 1000, "squares have edges");
		check(Guide.sharpness(flat, 2, 2) == 0, "too small to measure");

		Guide blur = new Guide(false);

		check(!blur.blurred(0), "nothing to compare with");
		for (int i = 0; i < 5; ++i) blur.kept(100);
		check(blur.blurred(10), "much less sharp than the others");
		check(!blur.blurred(90), "as sharp as the others");

		check(XcapWriter.quoted("a\"b\\c\n").equals("\"a\\\"b\\\\c \""), "quoted string");
		check(XcapWriter.manifest("object", "n", "d", "c").startsWith("format = 1\nmode = \"object\"\n"), "manifest");

		if (failures > 0) System.exit(1);
		System.out.println("ok");
	}
}
