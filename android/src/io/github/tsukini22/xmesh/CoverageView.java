// The directions covered, seen from above: one ring per height of view, the lowest inside
package io.github.tsukini22.xmesh;

import io.github.tsukini22.x.shell.Ui;
import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.RectF;
import android.view.View;

final class CoverageView extends View {
	private static final int SEEN = Ui.DARK.accent; // on the camera picture
	private static final int MISSING = 0x66ffffff;

	private final Paint _paint = new Paint(Paint.ANTI_ALIAS_FLAG);
	private final RectF _bounds = new RectF();
	private Guide _guide;
	private double _heading = 0; // azimuth looked at, radians

	CoverageView(Context context) {
		super(context);
		this._paint.setStyle(Paint.Style.STROKE);
	}

	void show(Guide guide, double heading) {
		this._guide = guide;
		this._heading = heading;
		this.invalidate();
	}

	@Override
	protected void onDraw(Canvas canvas) {
		if (this._guide == null) return;

		float radius = Math.min(this.getWidth(), this.getHeight()) / 2f;
		float thickness = radius / (Guide.RINGS + 1.5f);
		float step = 360f / Guide.SECTORS;

		this._paint.setStrokeWidth(thickness * 0.8f);
		for (int ring = 0; ring < Guide.RINGS; ++ring) {
			float r = thickness * (ring + 1.5f);

			this._bounds.set(this.getWidth() / 2f - r, this.getHeight() / 2f - r, this.getWidth() / 2f + r, this.getHeight() / 2f + r);
			for (int sector = 0; sector < Guide.SECTORS; ++sector) {
				// Turned so that what is looked at is at the top
				double azimuth = (sector + 0.5) / Guide.SECTORS * 2 * Math.PI - Math.PI;
				float start = (float) Math.toDegrees(azimuth - this._heading) - 90 - step / 2;

				this._paint.setColor(this._guide.seen(ring, sector) ? SEEN : MISSING);
				canvas.drawArc(this._bounds, start + 1, step - 2, false, this._paint);
			}
		}
	}
}
