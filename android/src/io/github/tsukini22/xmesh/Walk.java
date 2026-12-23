// When the next photo of a walk is taken: far enough from the last one or turned enough, never while turning fast
package io.github.tsukini22.xmesh;

final class Walk {
	static final double STEP = 0.25; // metres between two photos
	static final double TURN = Math.toRadians(15); // or this much turned
	static final double STILL = 0.8; // rad/s: faster, the photo would be blurred
	static final long INTERVAL = 600; // ms between two photos asked

	private float[] _seen; // where the last frame looked, null: none
	private long _time = 0; // of that frame
	private float[] _position; // of the last photo kept, null: none
	private float[] _axis;
	private long _asked = -INTERVAL;
	private double _walked = 0; // metres, from photo to photo

	static double distance(float[] a, float[] b) {
		double x = a[0] - b[0];
		double y = a[1] - b[1];
		double z = a[2] - b[2];

		return Math.sqrt(x * x + y * y + z * z);
	}

	static double angle(float[] a, float[] b) {
		double dot = a[0] * b[0] + a[1] * b[1] + a[2] * b[2];

		return Math.acos(Math.max(-1, Math.min(1, dot)));
	}

	// Asked at each frame, `now` in ms: true when a photo is to be taken from it
	synchronized boolean due(float[] position, float[] axis, long now) {
		double speed = this._seen != null && now > this._time ? angle(this._seen, axis) * 1000 / (now - this._time) : 0;

		this._seen = axis.clone();
		this._time = now;
		if (speed > STILL || now - this._asked < INTERVAL) return false;
		if (this._position != null && distance(this._position, position) < STEP && angle(this._axis, axis) < TURN) return false;
		this._asked = now;
		return true;
	}

	// The photo was good: the next one is counted from here
	synchronized void kept(float[] position, float[] axis) {
		if (this._position != null) this._walked += distance(this._position, position);
		this._position = position.clone();
		this._axis = axis.clone();
	}

	synchronized double walked() {return this._walked;}
}
