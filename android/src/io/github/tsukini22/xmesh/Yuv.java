// The pictures of ARCore: the planes of a YUV_420_888 image to NV21, and to gray
package io.github.tsukini22.xmesh;

import java.nio.ByteBuffer;

final class Yuv {
	private Yuv() {}

	// The luma whole, then V and U interleaved, the rows without their padding. Even sides
	static byte[] nv21(ByteBuffer y, int yStride, ByteBuffer u, ByteBuffer v, int uvStride, int uvStep, int width, int height) {
		byte[] out = new byte[width * height * 3 / 2];
		ByteBuffer luma = y.duplicate();

		for (int row = 0; row < height; ++row) {
			luma.position(row * yStride);
			luma.get(out, row * width, width);
		}

		int at = width * height;

		for (int row = 0; row < height / 2; ++row) {
			for (int column = 0; column < width / 2; ++column) {
				int index = row * uvStride + column * uvStep;

				out[at++] = v.get(index);
				out[at++] = u.get(index);
			}
		}
		return out;
	}

	// One pixel of `step` each way, as gray ARGB: enough to measure the sharpness
	static int[] gray(byte[] nv21, int width, int height, int step) {
		int columns = width / step;
		int rows = height / step;
		int[] pixels = new int[columns * rows];

		for (int row = 0; row < rows; ++row) {
			for (int column = 0; column < columns; ++column) {
				int light = nv21[row * step * width + column * step] & 0xff;

				pixels[row * columns + column] = 0xff000000 | light << 16 | light << 8 | light;
			}
		}
		return pixels;
	}
}
