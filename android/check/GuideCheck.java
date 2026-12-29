// The plain Java of the application: the guide, the walk, the pictures of ARCore and the capture file
package io.github.tsukini22.xmesh;

import java.io.File;
import java.io.IOException;
import java.nio.ByteBuffer;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.util.Arrays;
import java.util.LinkedHashMap;
import java.util.Map;
import java.util.zip.ZipFile;

public final class GuideCheck {
	private static int failures = 0;

	private static void check(boolean passed, String what) {
		if (passed) return;
		System.err.println("failed: " + what);
		++failures;
	}

	// Every file of a capture is written whole or not at all, and a half written photo is never packed
	private static void files() throws IOException {
		File folder = Files.createTempDirectory("xcap").toFile();
		File images = new File(folder, "images");
		File archive = new File(folder.getPath() + ".xcap");
		String text = "\u00e9 \u20ac \ud83d\ude00 e\u0301";

		images.mkdir();
		XcapWriter.write(new File(folder, "manifest.toml"), text);
		XcapWriter.write(new File(folder, "camera.json"), new byte[0]);
		XcapWriter.write(new File(images, "0001.jpg"), new byte[1 << 20]);
		Files.write(new File(images, "0002.jpg.part").toPath(), new byte[3]);
		check(Arrays.equals(Files.readAllBytes(new File(folder, "manifest.toml").toPath()), text.getBytes(StandardCharsets.UTF_8)), "text written whole");
		check(!new File(images, "0001.jpg.part").exists(), "no partial file left");
		XcapWriter.pack(folder, archive);
		try (ZipFile zip = new ZipFile(archive)) {
			check(zip.getEntry("images/0001.jpg").getSize() == 1 << 20, "the photo is packed whole");
			check(zip.getEntry("images/0002.jpg.part") == null, "a half written photo is not packed");
		}
		for (File file: images.listFiles()) file.delete();
		images.delete();
		for (File file: folder.listFiles()) file.delete();
		folder.delete();
		archive.delete();
	}

	public static void main(String[] args) throws IOException {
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

		Walk walk = new Walk();
		float[] origin = {0, 0, 0};
		float[] ahead = {0, 0, 1};
		float[] side = {1, 0, 0};

		check(walk.due(origin, ahead, 0), "the first photo");
		walk.kept(origin, ahead);
		check(!walk.due(new float[]{1, 0, 0}, ahead, 100), "too soon");
		check(!walk.due(new float[]{0.1f, 0, 0}, ahead, 1000), "not far enough, not turned");
		check(walk.due(new float[]{0.3f, 0, 0}, ahead, 2000), "walked far enough");
		walk.kept(new float[]{0.3f, 0, 0}, ahead);
		check(Math.abs(walk.walked() - 0.3) < 1e-6, "the length walked");
		check(!walk.due(origin, side, 2030), "turning too fast");
		check(walk.due(new float[]{0.3f, 0, 0}, side, 8000), "turned enough");
		check(Walk.distance(origin, new float[]{3, 4, 0}) == 5, "distance");

		// 2 x 2 pixels, one byte of padding after each row, the chroma interleaved
		ByteBuffer luma = ByteBuffer.wrap(new byte[]{1, 2, 0, 3, 4});
		byte[] nv21 = Yuv.nv21(luma, 3, ByteBuffer.wrap(new byte[]{9}), ByteBuffer.wrap(new byte[]{8}), 2, 2, 2, 2);

		check(Arrays.equals(nv21, new byte[]{1, 2, 3, 4, 8, 9}), "nv21");
		check(Arrays.equals(Yuv.gray(nv21, 2, 2, 2), new int[]{0xff010101}), "gray");

		Map<String, float[]> poses = new LinkedHashMap<>();

		poses.put("0001.jpg", new float[]{1, 2.5f, -3});
		check(XcapWriter.poses(poses).equals("{\"images\": {\"0001.jpg\": [1.0, 2.5, -3.0]}}\n"), "poses");

		files();

		if (failures > 0) System.exit(1);
		System.out.println("ok");
	}
}
