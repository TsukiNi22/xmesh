// The capture screen: the camera, the live guide (directions covered, blur), the photos kept
package io.github.tsukini22.xmesh;

import io.github.tsukini22.x.shell.Ui;
import android.Manifest;
import android.app.Activity;
import android.app.AlertDialog;
import android.content.res.ColorStateList;
import android.content.Intent;
import android.content.pm.PackageManager;
import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import android.graphics.Color;
import android.graphics.SurfaceTexture;
import android.hardware.Sensor;
import android.hardware.SensorEvent;
import android.hardware.SensorEventListener;
import android.hardware.SensorManager;
import android.os.Build;
import android.os.Bundle;
import android.os.SystemClock;
import android.util.Size;
import android.view.Gravity;
import android.view.TextureView;
import android.view.View;
import android.view.WindowManager;
import android.widget.Button;
import android.widget.FrameLayout;
import android.widget.LinearLayout;
import android.widget.TextView;
import android.widget.Toast;
import java.io.IOException;
import java.util.Locale;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;

public final class CaptureActivity extends Activity implements Camera.Listener, SensorEventListener, TextureView.SurfaceTextureListener {
	private static final int PERMISSION = 1;
	private static final int ADVISED = 20; // photos under which a model often fails
	private static final double STILL = 0.5; // rad/s: faster, the photo would be blurred
	private static final double TURN = Math.toRadians(12); // between two photos of a covered direction
	private static final long INTERVAL = 700; // ms between two automatic photos
	private static final long WALK = 1500; // ms: in a room the phone moves without turning
	private static final long STEP = 1500; // ms: the object turns, the phone does not move

	private final ExecutorService _files = Executors.newSingleThreadExecutor();
	private final float[] _rotation = new float[9];

	private CaptureSession _session;
	private Guide _guide;
	private Camera _camera;
	private SensorManager _sensors;
	private TextureView _texture;
	private CoverageView _coverage;
	private TextView _status;
	private TextView _indicator;
	private Button _mode;
	private Button _auto;
	private Button _background; // turntable only
	private Button _walk; // room only, with ARCore

	private String _kind = "object"; // object (walked around), place (a room), turntable (the object turns)
	private boolean _empty = false; // the photo asked is the scene without the object
	private boolean _running = false; // photos taken by themselves
	private boolean _busy = false; // a photo asked and not yet read
	private boolean _manual = false; // the photo asked was asked by hand
	private boolean _saving = false;
	private double[] _direction; // looked at now, null: no sensor yet
	private double[] _shot; // looked at by the photo asked
	private double[] _last; // looked at by the last photo kept
	private long _time = 0; // of the last photo asked
	private double _speed = 0; // rad/s

	private static String tr(String en, String fr) {
		return Locale.getDefault().getLanguage().equals("fr") ? fr : en;
	}

	@Override
	protected void onCreate(Bundle saved) {
		super.onCreate(saved);
		this.getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
		this._sensors = (SensorManager) this.getSystemService(SENSOR_SERVICE);
		this._session = new CaptureSession(new CaptureStore(this));
		this._guide = new Guide(false);
		this.setContentView(this.build());
		if (Build.VERSION.SDK_INT >= 23 && this.checkSelfPermission(Manifest.permission.CAMERA) != PackageManager.PERMISSION_GRANTED)
			this.requestPermissions(new String[]{Manifest.permission.CAMERA}, PERMISSION);
		this.status(this._session.count() == 0 ? "" : tr("Capture taken back", "Capture reprise"));
	}

	private View build() {
		FrameLayout root = new FrameLayout(this);
		LinearLayout top = new LinearLayout(this);
		LinearLayout bottom = new LinearLayout(this);

		root.setBackgroundColor(Color.BLACK);
		this._texture = new TextureView(this);
		this._texture.setSurfaceTextureListener(this);
		root.addView(this._texture, new FrameLayout.LayoutParams(-1, -1, Gravity.CENTER));

		top.setOrientation(LinearLayout.VERTICAL);
		top.setBackgroundColor(0x99000000);
		top.setPadding(32, 32, 32, 16);
		this._indicator = this.label(16);
		this._status = this.label(14);
		top.addView(this._indicator);
		top.addView(this._status);
		root.addView(top, new FrameLayout.LayoutParams(-1, -2, Gravity.TOP));

		int size = (int) (140 * this.getResources().getDisplayMetrics().density);

		this._coverage = new CoverageView(this);
		root.addView(this._coverage, new FrameLayout.LayoutParams(size, size, Gravity.BOTTOM | Gravity.CENTER_HORIZONTAL));
		// Above the two rows of buttons
		((FrameLayout.LayoutParams) this._coverage.getLayoutParams()).bottomMargin =
			(int) (120 * this.getResources().getDisplayMetrics().density);

		// Two rows, so that no name is cut on a narrow phone: what is set up, then what is done
		LinearLayout setup = new LinearLayout(this);
		LinearLayout actions = new LinearLayout(this);

		this._mode = this.button(setup, "", view -> this.nextMode());
		this._walk = this.button(setup, tr("Walk (scale)", "Marcher (échelle)"), view -> this.walk());
		this._background = this.button(setup, tr("Empty shot", "Fond vide"), view -> this.shootEmpty());
		this._auto = this.button(actions, "", view -> this.toggleAuto());
		this._auto.setTextColor(Ui.DARK.onAccent);
		this._auto.setBackgroundTintList(ColorStateList.valueOf(Ui.DARK.accent));
		this.button(actions, tr("Photo", "Photo"), view -> this.shoot(true));
		this.button(actions, tr("Save", "Enregistrer"), view -> this.finishCapture());
		bottom.setOrientation(LinearLayout.VERTICAL);
		bottom.addView(setup, new LinearLayout.LayoutParams(-1, -2));
		bottom.addView(actions, new LinearLayout.LayoutParams(-1, -2));
		root.addView(bottom, new FrameLayout.LayoutParams(-1, -2, Gravity.BOTTOM));
		return root;
	}

	private TextView label(int size) {
		TextView view = new TextView(this);

		view.setTextColor(Color.WHITE);
		view.setTextSize(size);
		return view;
	}

	// The camera picture is behind: the dark colors of the suite, the tint keeps the press feedback
	private Button button(LinearLayout row, String text, View.OnClickListener click) {
		Button button = new Button(this);
		LinearLayout.LayoutParams params = new LinearLayout.LayoutParams(0, -2, 1);
		int gap = Ui.dp(this, 3);

		button.setText(text);
		button.setAllCaps(false);
		button.setTextColor(Ui.DARK.text);
		button.setBackgroundTintList(ColorStateList.valueOf(Ui.DARK.surface));
		button.setOnClickListener(click);
		params.setMargins(gap, 0, gap, 0);
		row.addView(button, params);
		return button;
	}

	// What is happening, always visible: the capture is never silent
	private void status(String message) {
		boolean fresh = this._session.count() == 0 && !this._running;

		this._indicator.setText(this._running ? "● " + tr("capturing", "capture en cours")
			: fresh ? tr("ready", "prêt") : tr("paused", "en pause"));
		this._indicator.setTextColor(this._running ? Ui.DARK.warn : Color.WHITE);
		boolean turntable = this._kind.equals("turntable");

		// Nothing taken yet: what to do first
		if (message.isEmpty() && fresh && !turntable)
			message = this._kind.equals("place") ? tr("press Start, then move around the room", "appuyez sur Démarrer, puis parcourez la pièce")
				: tr("press Start, then turn around the object", "appuyez sur Démarrer, puis tournez autour de l'objet");

		// The directions covered mean nothing when the phone does not move
		this._status.setText(this._session.count() + " " + tr("photos", "photos")
			+ (turntable ? "" : " · " + this._guide.percent() + " %")
			+ (message.isEmpty() ? "" : " · " + message));
		this._coverage.setVisibility(turntable ? View.GONE : View.VISIBLE);
		this._background.setVisibility(turntable ? View.VISIBLE : View.GONE);
		// A walk gives the scale: offered before the first photo, one capture never mixing the two ways
		boolean walk = this._kind.equals("place") && this._session.count() == 0 && PlaceActivity.supported(this);

		this._walk.setVisibility(walk ? View.VISIBLE : View.GONE);
		if (turntable) this._mode.setText(tr("Turntable", "Plateau"));
		else this._mode.setText(this._kind.equals("place") ? tr("Room", "Pièce") : tr("Object", "Objet"));
		this._auto.setText(this._running ? tr("Pause", "Pause") : tr("Start", "Démarrer"));
	}

	// Object, room, turntable, and again
	private void nextMode() {
		if (this._kind.equals("object")) this._kind = "place";
		else this._kind = this._kind.equals("place") ? "turntable" : "object";
		this._guide = new Guide(this._kind.equals("place")); // the rings mean other heights
		this._last = null;
		this._running = false; // the phone has to be put down, or taken back
		this.status(this._kind.equals("turntable")
			? tr("fix the phone, take an empty shot, then turn the object", "fixez le téléphone, prenez le fond vide, puis tournez l'objet") : "");
	}

	// The scene without the object, what the masks are cut against
	private void shootEmpty() {
		if (this._busy) return; // the answer to come is of another photo
		this._running = false;
		this.shoot(true);
		this._empty = this._busy;
		this.status("");
	}

	// The camera is given back when this screen leaves, before the walk takes it
	private void walk() {
		this.startActivity(new Intent(this, PlaceActivity.class));
		this.finish();
	}

	private void toggleAuto() {
		this._running = !this._running;
		this.status("");
	}

	private void shoot(boolean manual) {
		if (this._busy || this._saving || this._camera == null) return;
		if (this._session.count() >= CaptureSession.MAX_PHOTOS) {
			this._running = false;
			this.status(tr("limit reached, save", "limite atteinte, enregistrez"));
			return;
		}
		if (!this._camera.shoot()) return;
		this._busy = true;
		this._empty = false;
		this._manual = manual;
		this._shot = this._direction;
		this._time = SystemClock.elapsedRealtime();
	}

	// ---------- The camera, on its thread ----------

	@Override
	public void opened(Size preview) {
		// The sensor is landscape, the screen upright: its sides are swapped
		this.runOnUiThread(() -> {
			View parent = (View) this._texture.getParent();
			int width = parent.getWidth();
			int height = width * preview.getWidth() / preview.getHeight();

			if (height > parent.getHeight()) {
				height = parent.getHeight();
				width = height * preview.getHeight() / preview.getWidth();
			}
			this._texture.setLayoutParams(new FrameLayout.LayoutParams(width, height, Gravity.CENTER));
		});
	}

	@Override
	public void photo(byte[] jpeg) {
		BitmapFactory.Options options = new BitmapFactory.Options();

		options.inSampleSize = 8;

		Bitmap small = BitmapFactory.decodeByteArray(jpeg, 0, jpeg.length, options);

		if (small == null) {
			this.failed(tr("photo not readable", "photo illisible"));
			return;
		}

		int[] pixels = new int[small.getWidth() * small.getHeight()];

		small.getPixels(pixels, 0, small.getWidth(), 0, 0, small.getWidth(), small.getHeight());

		double sharpness = Guide.sharpness(pixels, small.getWidth(), small.getHeight());

		small.recycle();
		this.runOnUiThread(() -> this.decide(jpeg, sharpness));
	}

	@Override
	public void failed(String message) {
		this.runOnUiThread(() -> {
			this._busy = false;
			this.status(message);
		});
	}

	// ----------------------------------------------

	// A blurred photo is dropped, unless it was asked by hand
	private void decide(byte[] jpeg, double sharpness) {
		boolean blurred = this._guide.blurred(sharpness);

		this._busy = false;
		if (this._empty) {
			this.keepEmpty(jpeg);
			return;
		}
		if (blurred && !this._manual) {
			this.status(tr("blurred, not kept: move slower", "flou, non gardée : bougez moins vite"));
			return;
		}

		int number = this._session.reserve();

		this._guide.kept(sharpness);
		if (this._shot != null) {
			this._guide.cover(this._shot[0], this._shot[1]);
			this._last = this._shot;
		}
		this._files.execute(() -> {
			try {
				this._session.write(number, jpeg);
			} catch (IOException e) {
				this.runOnUiThread(() -> {
					this._running = false;
					this.status(tr("not written: ", "non écrite : ") + e.getMessage());
				});
			}
		});
		this.status(blurred ? tr("kept, but looks blurred", "gardée, mais semble floue") : "");
	}

	private void keepEmpty(byte[] jpeg) {
		this._empty = false;
		this._files.execute(() -> {
			try {
				this._session.writeBackground(jpeg);
			} catch (IOException e) {
				this.runOnUiThread(() -> this.status(tr("not written: ", "non écrite : ") + e.getMessage()));
			}
		});
		this.status(tr("empty shot kept: put the object, then start", "fond vide gardé : posez l'objet, puis démarrez"));
	}

	// ---------- The sensors ----------

	@Override
	public void onSensorChanged(SensorEvent event) {
		if (event.sensor.getType() == Sensor.TYPE_GYROSCOPE) {
			this._speed = Math.sqrt(event.values[0] * event.values[0] + event.values[1] * event.values[1] + event.values[2] * event.values[2]);
			return;
		}
		SensorManager.getRotationMatrixFromVector(this._rotation, event.values);
		this._direction = Guide.direction(this._rotation);
		this._coverage.show(this._guide, this._direction[0]);
		if (this._running && this.due()) this.shoot(false);
	}

	@Override
	public void onAccuracyChanged(Sensor sensor, int accuracy) {}

	// Still enough, and either a new direction, far enough from the last photo, or walked for a while in a room
	private boolean due() {
		long elapsed = SystemClock.elapsedRealtime() - this._time;

		if (this._busy || this._speed > STILL || elapsed < INTERVAL) return false;
		if (this._kind.equals("turntable")) return elapsed >= STEP;
		if (this._last == null) return true;
		if (this._kind.equals("place") && elapsed >= WALK) return true;

		double azimuth = Math.IEEEremainder(this._direction[0] - this._last[0], 2 * Math.PI);
		double turned = Math.hypot(azimuth * Math.cos(this._direction[1]), this._direction[1] - this._last[1]);

		return turned > TURN || !this._guide.seen(this._guide.ring(this._direction[1]), Guide.sector(this._direction[0]));
	}

	// ----------------------------------------------

	private String camera() {
		Size size = this._camera == null ? null : this._camera.photoSize();

		return "{\"focal_mm\":" + (this._camera == null ? 0 : this._camera.focal())
			+ ",\"sensor_width_mm\":" + (this._camera == null ? 0 : this._camera.sensorWidth())
			+ ",\"width\":" + (size == null ? 0 : size.getWidth())
			+ ",\"height\":" + (size == null ? 0 : size.getHeight())
			+ ",\"device\":" + XcapWriter.quoted(Build.MODEL) + "}\n";
	}

	private void finishCapture() {
		if (this._saving) return;
		this._running = false;
		this.status("");
		if (this._session.count() == 0) {
			this.status(tr("no photo yet", "aucune photo"));
		} else if (this._session.count() < ADVISED) {
			new AlertDialog.Builder(this)
				.setMessage(tr("Few photos: the model may fail. Save anyway?", "Peu de photos : le modèle risque d'échouer. Enregistrer quand même ?"))
				.setPositiveButton(tr("Save", "Enregistrer"), (dialog, which) -> this.save())
				.setNegativeButton(tr("Continue", "Continuer"), null)
				.show();
		} else {
			this.save();
		}
	}

	private void save() {
		String mode = this._kind;
		String camera = this.camera();

		this._saving = true;
		this.status(tr("saving…", "enregistrement…"));
		// Behind the photos still being written
		this._files.execute(() -> {
			try {
				String name = this._session.save(mode, Build.MODEL, camera);

				this.runOnUiThread(() -> {
					Toast.makeText(this, tr("Saved: ", "Enregistré : ") + name, Toast.LENGTH_LONG).show();
					this.finish();
				});
			} catch (IOException e) {
				this.runOnUiThread(() -> {
					this._saving = false;
					this.status(tr("not saved: ", "non enregistré : ") + e.getMessage());
				});
			}
		});
	}

	// Leaving with photos is asked: keep them for later, or remove them
	@SuppressWarnings("deprecation") // the dispatcher of Android 13 is not on the older ones
	@Override
	public void onBackPressed() {
		if (this._saving) return;
		if (this._session.count() == 0) {
			super.onBackPressed();
			return;
		}
		this._running = false;
		this.status("");
		new AlertDialog.Builder(this)
			.setMessage(tr("The photos are not saved yet.", "Les photos ne sont pas encore enregistrées."))
			.setPositiveButton(tr("Keep for later", "Garder pour plus tard"), (dialog, which) -> this.finish())
			.setNegativeButton(tr("Delete them", "Les supprimer"), (dialog, which) -> {
				this._files.execute(this._session::discard);
				this.finish();
			})
			.setNeutralButton(tr("Continue", "Continuer"), null)
			.show();
	}

	@Override
	public void onRequestPermissionsResult(int request, String[] permissions, int[] results) {
		if (request != PERMISSION) return;
		if (results.length > 0 && results[0] == PackageManager.PERMISSION_GRANTED) {
			this.open();
			return;
		}
		Toast.makeText(this, tr("The camera is needed to scan", "La caméra est nécessaire pour scanner"), Toast.LENGTH_LONG).show();
		this.finish();
	}

	private void open() {
		if (this._camera != null || !this._texture.isAvailable()) return;
		if (Build.VERSION.SDK_INT >= 23 && this.checkSelfPermission(Manifest.permission.CAMERA) != PackageManager.PERMISSION_GRANTED) return;
		this._camera = new Camera(this, this);
		this._camera.open(this._texture.getSurfaceTexture());
	}

	@Override
	protected void onResume() {
		super.onResume();

		// The game rotation vector does not use the magnetometer: steady indoors, its north being arbitrary
		Sensor rotation = this._sensors.getDefaultSensor(Sensor.TYPE_GAME_ROTATION_VECTOR);
		Sensor gyroscope = this._sensors.getDefaultSensor(Sensor.TYPE_GYROSCOPE);

		if (rotation != null) this._sensors.registerListener(this, rotation, SensorManager.SENSOR_DELAY_UI);
		else this.status(tr("no orientation sensor: take photos by hand", "pas de capteur d'orientation : photos à la main"));
		if (gyroscope != null) this._sensors.registerListener(this, gyroscope, SensorManager.SENSOR_DELAY_UI);
		this.open();
	}

	@Override
	protected void onPause() {
		this._sensors.unregisterListener(this);
		this._running = false;
		this._busy = false;
		if (this._camera != null) this._camera.close();
		this._camera = null;
		this.status("");
		super.onPause();
	}

	@Override
	protected void onDestroy() {
		this._files.shutdown(); // what is queued is still written
		super.onDestroy();
	}

	@Override
	public void onSurfaceTextureAvailable(SurfaceTexture texture, int width, int height) {this.open();}

	@Override
	public void onSurfaceTextureSizeChanged(SurfaceTexture texture, int width, int height) {}

	@Override
	public boolean onSurfaceTextureDestroyed(SurfaceTexture texture) {return true;}

	@Override
	public void onSurfaceTextureUpdated(SurfaceTexture texture) {}
}
