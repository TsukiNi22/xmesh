// The live guide: which directions are covered, and whether a photo is sharp. Plain Java, checked alone
package io.github.tsukini22.xmesh;

import java.util.ArrayList;
import java.util.Collections;
import java.util.List;

final class Guide {
	static final int SECTORS = 24; // around, 15 degrees each
	static final int RINGS = 3; // heights of view

	private static final double BLUR = 0.4; // of the median sharpness of the photos kept
	private static final int SAMPLES = 5; // photos before one can be called blurred

	private final boolean _place; // inside a room, else around an object
	private final boolean[][] _seen = new boolean[RINGS][SECTORS];
	private final List<Double> _sharpness = new ArrayList<>();

	Guide(boolean place) {this._place = place;}

	// rotation: 3 x 3, row major, device to world (z up). The camera looks along -z of the device
	static double[] direction(float[] rotation) {
		double x = -rotation[2], y = -rotation[5], z = -rotation[8];
		double azimuth = Math.atan2(x, y);
		double elevation = Math.asin(Math.max(-1, Math.min(1, z)));

		return new double[]{azimuth, elevation};
	}

	static int sector(double azimuth) {
		int sector = (int) Math.floor((azimuth + Math.PI) / (2 * Math.PI) * SECTORS);

		return Math.floorMod(sector, SECTORS);
	}

	// 0: the lowest view. An object is looked at from its side down to from above, a room from floor to ceiling
	int ring(double elevation) {
		double degrees = Math.toDegrees(elevation);
		double low = this._place ? -20 : -50;
		double high = this._place ? 20 : -20;

		if (degrees < low) return 0;
		return degrees < high ? 1 : 2;
	}

	// true: this direction was not covered yet
	boolean cover(double azimuth, double elevation) {
		int ring = this.ring(elevation);
		int sector = sector(azimuth);
		boolean fresh = !this._seen[ring][sector];

		this._seen[ring][sector] = true;
		return fresh;
	}

	boolean seen(int ring, int sector) {return this._seen[ring][sector];}

	int percent() {
		int count = 0;

		for (boolean[] ring: this._seen)
			for (boolean cell: ring)
				if (cell) ++count;
		return count * 100 / (RINGS * SECTORS);
	}

	// Variance of the Laplacian of a grey image: low when nothing has a sharp edge
	static double sharpness(int[] argb, int width, int height) {
		double sum = 0, squares = 0;
		int count = 0;

		for (int y = 1; y < height - 1; ++y) {
			for (int x = 1; x < width - 1; ++x) {
				int at = y * width + x;
				int value = 4 * grey(argb[at]) - grey(argb[at - 1]) - grey(argb[at + 1]) - grey(argb[at - width]) - grey(argb[at + width]);

				sum += value;
				squares += (double) value * value;
				++count;
			}
		}
		if (count == 0) return 0;
		return squares / count - (sum / count) * (sum / count);
	}

	private static int grey(int argb) {
		return (((argb >> 16) & 0xff) * 299 + ((argb >> 8) & 0xff) * 587 + (argb & 0xff) * 114) / 1000;
	}

	// A plain wall is never sharp: a photo is only blurred compared with the ones of this scan
	boolean blurred(double sharpness) {
		if (this._sharpness.size() < SAMPLES) return false;

		List<Double> sorted = new ArrayList<>(this._sharpness);

		Collections.sort(sorted);
		return sharpness < BLUR * sorted.get(sorted.size() / 2);
	}

	void kept(double sharpness) {this._sharpness.add(sharpness);}
}
