// The surface seen by the depth sensor during a walk: a coarse mesh, to know what is covered before the computation
package io.github.tsukini22.xmesh;

import java.io.IOException;
import java.io.OutputStream;
import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.nio.charset.StandardCharsets;
import java.util.Arrays;
import java.util.HashMap;
import java.util.Map;

// A signed distance (positive in front of the surface) kept in the voxels near what was seen, in blocks made when reached.
// Synchronized: the depth is added on one thread, the result is read on others
final class Preview {
	static final float VOXEL = 0.04f; // m
	private static final float TRUNCATION = 3 * VOXEL; // behind and in front of the surface
	private static final float NEAREST = 0.2f; // m, of a depth kept
	private static final float FARTHEST = 5f;
	private static final int SIDE = 8; // voxels of a side of a block
	private static final int MAX_BLOCKS = 20000; // about 50 MB
	private static final int CONFIRMED = 3; // measures under which a voxel is noise
	private static final int HEAVIEST = 100; // the average stops getting stiffer
	private static final int OFFSET = 1 << 19; // voxel coordinates made positive, 20 bits each
	// Six tetrahedra of a cube around its diagonal 0-7, a corner being the bits of x, y and z
	private static final int[][] TETRAHEDRA = {{0, 1, 3, 7}, {0, 1, 5, 7}, {0, 2, 3, 7}, {0, 2, 6, 7}, {0, 4, 5, 7}, {0, 4, 6, 7}};

	static final class Surface {
		final float[] vertices; // x, y, z of each
		final int[] triangles; // 3 vertices of each, seen counterclockwise from the free side

		Surface(float[] vertices, int[] triangles) {
			this.vertices = vertices;
			this.triangles = triangles;
		}
	}

	private static final class Block {
		final int x; // in blocks
		final int y;
		final int z;
		final float[] distance = new float[SIDE * SIDE * SIDE]; // in truncations
		final byte[] weight = new byte[SIDE * SIDE * SIDE];

		Block(int x, int y, int z) {
			this.x = x;
			this.y = y;
			this.z = z;
		}
	}

	// The surface being made: a vertex on an edge is shared by the triangles around it
	private static final class Builder {
		final Map<Long, Integer> edges = new HashMap<>();
		float[] vertices = new float[3 * 1024];
		int[] triangles = new int[3 * 1024];
		int points = 0; // numbers written in vertices
		int corners = 0; // numbers written in triangles

		void triangle(int a, int b, int c) {
			if (this.corners + 3 > this.triangles.length) this.triangles = Arrays.copyOf(this.triangles, this.triangles.length * 2);
			this.triangles[this.corners++] = a;
			this.triangles[this.corners++] = b;
			this.triangles[this.corners++] = c;
		}

		int vertex(float x, float y, float z) {
			if (this.points + 3 > this.vertices.length) this.vertices = Arrays.copyOf(this.vertices, this.vertices.length * 2);
			this.vertices[this.points++] = x;
			this.vertices[this.points++] = y;
			this.vertices[this.points++] = z;
			return this.points / 3 - 1;
		}
	}

	private final Map<Long, Block> _blocks = new HashMap<>();
	private Block _last = null; // most measures fall in the block of the one before

	private static long key(int x, int y, int z) {
		return ((long) (x + OFFSET) << 40) | ((long) (y + OFFSET) << 20) | (z + OFFSET);
	}

	private static int index(int x, int y, int z) {
		return ((x & (SIDE - 1)) * SIDE + (y & (SIDE - 1))) * SIDE + (z & (SIDE - 1));
	}

	synchronized boolean empty() {return this._blocks.isEmpty();}

	// depth: millimetres along the axis of the camera, row by row, 0 when unknown. fx, fy, cx, cy: the lens at the size of the
	// depth. pose: of the camera (x right, y up, z back), column by column
	synchronized void integrate(short[] depth, int width, int height, float fx, float fy, float cx, float cy, float[] pose) {
		for (int v = 0; v < height; ++v) {
			for (int u = 0; u < width; ++u) {
				float measured = (depth[v * width + u] & 0xffff) / 1000f;

				if (measured < NEAREST || measured > FARTHEST) continue;
				this.ray((u - cx) / fx, -(v - cy) / fy, measured, pose);
			}
		}
	}

	// x, y: of the ray for 1 m of depth
	private void ray(float x, float y, float measured, float[] pose) {
		long last = -1;

		for (float z = measured - TRUNCATION; z <= measured + TRUNCATION; z += VOXEL * 0.8f) {
			int i = (int) Math.floor((pose[0] * x * z + pose[4] * y * z - pose[8] * z + pose[12]) / VOXEL);
			int j = (int) Math.floor((pose[1] * x * z + pose[5] * y * z - pose[9] * z + pose[13]) / VOXEL);
			int k = (int) Math.floor((pose[2] * x * z + pose[6] * y * z - pose[10] * z + pose[14]) / VOXEL);
			long voxel = key(i, j, k);

			if (voxel == last) continue;
			last = voxel;

			// The depth of the centre of the voxel, along the axis of the camera
			float along = -(((i + 0.5f) * VOXEL - pose[12]) * pose[8]
				+ ((j + 0.5f) * VOXEL - pose[13]) * pose[9]
				+ ((k + 0.5f) * VOXEL - pose[14]) * pose[10]);

			this.add(i, j, k, measured - along);
		}
	}

	private void add(int i, int j, int k, float distance) {
		if (distance < -TRUNCATION) return; // hidden behind the surface

		int x = Math.floorDiv(i, SIDE);
		int y = Math.floorDiv(j, SIDE);
		int z = Math.floorDiv(k, SIDE);
		Block block = this._last;

		if (block == null || block.x != x || block.y != y || block.z != z) {
			block = this._blocks.get(key(x, y, z));
			if (block == null) {
				if (this._blocks.size() >= MAX_BLOCKS) return;
				block = new Block(x, y, z);
				this._blocks.put(key(x, y, z), block);
			}
			this._last = block;
		}

		int at = index(i, j, k);
		int weight = block.weight[at];

		block.distance[at] = (block.distance[at] * weight + Math.min(distance, TRUNCATION) / TRUNCATION) / (weight + 1);
		if (weight < HEAVIEST) block.weight[at] = (byte) (weight + 1);
	}

	// The centres of the voxels the surface goes through, x, y, z of each, at most most of them
	synchronized float[] points(int most) {
		float near = VOXEL / 2 / TRUNCATION;
		float[] found = new float[3 * 1024];
		int count = 0;

		for (Block block: this._blocks.values()) {
			for (int at = 0; at < block.weight.length; ++at) {
				if (block.weight[at] < CONFIRMED || Math.abs(block.distance[at]) > near) continue;
				if (count + 3 > found.length) found = Arrays.copyOf(found, found.length * 2);
				found[count++] = (block.x * SIDE + at / (SIDE * SIDE) + 0.5f) * VOXEL;
				found[count++] = (block.y * SIDE + at / SIDE % SIDE + 0.5f) * VOXEL;
				found[count++] = (block.z * SIDE + at % SIDE + 0.5f) * VOXEL;
			}
		}
		if (count <= most * 3) return Arrays.copyOf(found, count);

		// Too many: one out of every few, over the whole scene
		int step = (count / 3 + most - 1) / most;
		float[] kept = new float[(count / 3 + step - 1) / step * 3];

		for (int i = 0; i * step * 3 < count; ++i) System.arraycopy(found, i * step * 3, kept, i * 3, 3);
		return kept;
	}

	// NaN: not seen enough
	private float distance(Block own, int i, int j, int k) {
		int x = Math.floorDiv(i, SIDE);
		int y = Math.floorDiv(j, SIDE);
		int z = Math.floorDiv(k, SIDE);
		Block block = own.x == x && own.y == y && own.z == z ? own : this._blocks.get(key(x, y, z));

		if (block == null) return Float.NaN;

		int at = index(i, j, k);

		return block.weight[at] < CONFIRMED ? Float.NaN : block.distance[at];
	}

	// Marching tetrahedra over the cubes whose 8 corners were all seen
	synchronized Surface surface() {
		Builder builder = new Builder();
		float[] corner = new float[8];

		for (Block block: this._blocks.values()) {
			for (int at = 0; at < block.weight.length; ++at) {
				int i = block.x * SIDE + at / (SIDE * SIDE);
				int j = block.y * SIDE + at / SIDE % SIDE;
				int k = block.z * SIDE + at % SIDE;
				boolean seen = true;
				int inside = 0;

				for (int c = 0; c < 8 && seen; ++c) {
					corner[c] = this.distance(block, i + (c & 1), j + (c >> 1 & 1), k + (c >> 2 & 1));
					seen = !Float.isNaN(corner[c]);
					if (corner[c] < 0) ++inside;
				}
				if (!seen || inside == 0 || inside == 8) continue;
				for (int[] tetrahedron: TETRAHEDRA) cut(builder, tetrahedron, corner, i, j, k);
			}
		}
		return new Surface(Arrays.copyOf(builder.vertices, builder.points), Arrays.copyOf(builder.triangles, builder.corners));
	}

	// The triangles of the surface in one tetrahedron of the cube at i, j, k
	private static void cut(Builder builder, int[] tetrahedron, float[] corner, int i, int j, int k) {
		int[] inside = new int[4];
		int[] outside = new int[4];
		int in = 0;
		int out = 0;

		for (int c: tetrahedron) {
			if (corner[c] < 0) inside[in++] = c;
			else outside[out++] = c;
		}
		if (in == 0 || out == 0) return;

		// From the hidden side to the free one: where the triangles face
		float[] facing = new float[3];

		for (int axis = 0; axis < 3; ++axis) {
			float free = 0;
			float hidden = 0;

			for (int n = 0; n < out; ++n) free += outside[n] >> axis & 1;
			for (int n = 0; n < in; ++n) hidden += inside[n] >> axis & 1;
			facing[axis] = free / out - hidden / in;
		}

		if (in == 1) {
			face(builder, facing, on(builder, corner, inside[0], outside[0], i, j, k), on(builder, corner, inside[0], outside[1], i, j, k),
				on(builder, corner, inside[0], outside[2], i, j, k));
		} else if (out == 1) {
			face(builder, facing, on(builder, corner, inside[0], outside[0], i, j, k), on(builder, corner, inside[1], outside[0], i, j, k),
				on(builder, corner, inside[2], outside[0], i, j, k));
		} else {
			int a = on(builder, corner, inside[0], outside[0], i, j, k);
			int b = on(builder, corner, inside[0], outside[1], i, j, k);
			int c = on(builder, corner, inside[1], outside[1], i, j, k);
			int d = on(builder, corner, inside[1], outside[0], i, j, k);

			face(builder, facing, a, b, c);
			face(builder, facing, a, c, d);
		}
	}

	// The vertex where the surface crosses the edge between two corners, the lower one being part of the bits of the other
	private static int on(Builder builder, float[] corner, int one, int other, int i, int j, int k) {
		int low = Math.min(one, other);
		int way = one ^ other;
		long edge = key(i + (low & 1), j + (low >> 1 & 1), k + (low >> 2 & 1)) << 3 | way;
		Integer known = builder.edges.get(edge);

		if (known != null) return known;

		float t = corner[low] / (corner[low] - corner[low ^ way]);
		int vertex = builder.vertex((i + (low & 1) + t * (way & 1) + 0.5f) * VOXEL,
			(j + (low >> 1 & 1) + t * (way >> 1 & 1) + 0.5f) * VOXEL,
			(k + (low >> 2 & 1) + t * (way >> 2 & 1) + 0.5f) * VOXEL);

		builder.edges.put(edge, vertex);
		return vertex;
	}

	private static void face(Builder builder, float[] facing, int a, int b, int c) {
		float[] v = builder.vertices;
		float ux = v[b * 3] - v[a * 3];
		float uy = v[b * 3 + 1] - v[a * 3 + 1];
		float uz = v[b * 3 + 2] - v[a * 3 + 2];
		float wx = v[c * 3] - v[a * 3];
		float wy = v[c * 3 + 1] - v[a * 3 + 1];
		float wz = v[c * 3 + 2] - v[a * 3 + 2];
		float towards = (uy * wz - uz * wy) * facing[0] + (uz * wx - ux * wz) * facing[1] + (ux * wy - uy * wx) * facing[2];

		if (towards < 0) builder.triangle(a, c, b);
		else builder.triangle(a, b, c);
	}

	// A binary PLY of the surface, in metres in the frame of the walk
	void write(OutputStream out) throws IOException {
		Surface surface = this.surface();
		ByteBuffer block = ByteBuffer.allocate(13 * 4096).order(ByteOrder.LITTLE_ENDIAN);

		out.write(("ply\nformat binary_little_endian 1.0\nelement vertex " + surface.vertices.length / 3
			+ "\nproperty float x\nproperty float y\nproperty float z\nelement face " + surface.triangles.length / 3
			+ "\nproperty list uchar int vertex_indices\nend_header\n").getBytes(StandardCharsets.US_ASCII));

		for (float value: surface.vertices) {
			if (block.remaining() < 4) flush(block, out);
			block.putFloat(value);
		}
		for (int i = 0; i < surface.triangles.length; i += 3) {
			if (block.remaining() < 13) flush(block, out);
			block.put((byte) 3).putInt(surface.triangles[i]).putInt(surface.triangles[i + 1]).putInt(surface.triangles[i + 2]);
		}
		flush(block, out);
	}

	private static void flush(ByteBuffer block, OutputStream out) throws IOException {
		out.write(block.array(), 0, block.position());
		block.clear();
	}
}
