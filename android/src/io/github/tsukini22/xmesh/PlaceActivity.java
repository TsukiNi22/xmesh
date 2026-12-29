// The walk through a room with ARCore: photos taken by themselves, each with the position of the phone
package io.github.tsukini22.xmesh;

import io.github.tsukini22.x.shell.Ui;
import android.Manifest;
import android.app.Activity;
import android.app.AlertDialog;
import android.content.res.ColorStateList;
import android.content.Context;
import android.content.pm.PackageManager;
import android.graphics.Color;
import android.graphics.ImageFormat;
import android.graphics.Rect;
import android.graphics.YuvImage;
import android.media.ExifInterface;
import android.media.Image;
import android.opengl.GLES20;
import android.opengl.GLSurfaceView;
import android.opengl.Matrix;
import android.os.Build;
import android.os.Bundle;
import android.os.SystemClock;
import android.util.Size;
import android.view.Gravity;
import android.view.View;
import android.view.WindowManager;
import android.widget.Button;
import android.widget.FrameLayout;
import android.widget.LinearLayout;
import android.widget.TextView;
import android.widget.Toast;
import com.google.ar.core.ArCoreApk;
import com.google.ar.core.CameraConfig;
import com.google.ar.core.CameraConfigFilter;
import com.google.ar.core.CameraIntrinsics;
import com.google.ar.core.Config;
import com.google.ar.core.Frame;
import com.google.ar.core.Pose;
import com.google.ar.core.Session;
import com.google.ar.core.TrackingState;
import com.google.ar.core.exceptions.CameraNotAvailableException;
import com.google.ar.core.exceptions.NotYetAvailableException;
import com.google.ar.core.exceptions.UnavailableException;
import java.io.ByteArrayOutputStream;
import java.io.File;
import java.io.IOException;
import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.util.Locale;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import javax.microedition.khronos.egl.EGLConfig;
import javax.microedition.khronos.opengles.GL10;

public final class PlaceActivity extends Activity implements GLSurfaceView.Renderer {
	private static final int PERMISSION = 1;
	private static final int ADVISED = 20; // photos under which a model often fails
	private static final int QUALITY = 92; // of the JPEG
	private static final int MEASURED = 480; // width enough to measure the sharpness
	private static final long SAMPLED = 200; // ms between two depths added to the preview
	private static final long SHOWN = 1000; // ms between two updates of its points

	private final ExecutorService _files = Executors.newSingleThreadExecutor(); // the capture is written here only
	private final PlaceBackground _background = new PlaceBackground();
	private final Guide _guide = new Guide(true); // for the blurred photos
	private final Walk _walk = new Walk();
	private final ExecutorService _depths = Executors.newSingleThreadExecutor(); // the preview, never delaying the photos
	private final Preview _preview = new Preview();
	private final PreviewPoints _points = new PreviewPoints();

	private CaptureSession _capture;
	private GLSurfaceView _surface;
	private TextView _status;
	private TextView _indicator;
	private Button _auto;
	private boolean _asked = false; // the installation of ARCore was asked
	private int _rotation = 0; // of the screen, the activity staying upright
	private volatile Session _session; // ARCore, null: not opened
	private volatile boolean _running = false; // photos taken by themselves
	private volatile boolean _busy = false; // a photo being written
	private volatile boolean _tracking = false; // ARCore knows where the phone is
	private volatile String _camera = "{}\n"; // lens of the last photo
	private boolean _saving = false;
	private volatile boolean _depth = false; // the phone measures depths
	private volatile boolean _integrating = false; // a depth being added
	private long _sampled = 0; // of the last depth taken (GL thread)
	private long _shown = 0; // of the last points made (preview thread)
	private boolean _resized = true; // the screen is to be told to ARCore (GL thread)
	private int _width = 0;
	private int _height = 0;

	private static String tr(String en, String fr) {
		return Locale.getDefault().getLanguage().equals("fr") ? fr : en;
	}

	// The phone can walk with ARCore, or could after its installation
	static boolean supported(Context context) {
		ArCoreApk.Availability availability = ArCoreApk.getInstance().checkAvailability(context);

		return !availability.isTransient() && availability.isSupported();
	}

	@Override
	protected void onCreate(Bundle saved) {
		super.onCreate(saved);
		this.getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
		this._capture = new CaptureSession(new CaptureStore(this));
		this.setContentView(this.build());
		if (Build.VERSION.SDK_INT >= 23 && this.checkSelfPermission(Manifest.permission.CAMERA) != PackageManager.PERMISSION_GRANTED)
			this.requestPermissions(new String[]{Manifest.permission.CAMERA}, PERMISSION);
		this.status("");
	}

	@SuppressWarnings("deprecation") // getDisplay() is not on Android 10 and older
	private View build() {
		FrameLayout root = new FrameLayout(this);
		LinearLayout top = new LinearLayout(this);
		LinearLayout bottom = new LinearLayout(this);

		this._rotation = this.getWindowManager().getDefaultDisplay().getRotation();
		root.setBackgroundColor(Color.BLACK);
		this._surface = new GLSurfaceView(this);
		this._surface.setPreserveEGLContextOnPause(true);
		this._surface.setEGLContextClientVersion(2);
		this._surface.setRenderer(this);
		root.addView(this._surface, new FrameLayout.LayoutParams(-1, -1));

		top.setOrientation(LinearLayout.VERTICAL);
		top.setBackgroundColor(0x99000000);
		top.setPadding(32, 32, 32, 16);
		this._indicator = this.label(16);
		this._status = this.label(14);

		TextView notice = this.label(11);

		// Asked by the terms of ARCore to every application using it
		notice.setText(tr("Runs on Google Play Services for AR (ARCore), provided by Google and governed by the Google Privacy Policy. The photos stay on the phone.",
			"Utilise les Services Google Play pour la RA (ARCore), fournis par Google et régis par les Règles de confidentialité de Google. Les photos restent sur le téléphone."));
		top.addView(this._indicator);
		top.addView(this._status);
		top.addView(notice);
		root.addView(top, new FrameLayout.LayoutParams(-1, -2, Gravity.TOP));

		this._auto = this.button(bottom, "", view -> this.toggle());
		this._auto.setTextColor(Ui.DARK.onAccent);
		this._auto.setBackgroundTintList(ColorStateList.valueOf(Ui.DARK.accent));
		this.button(bottom, tr("Save", "Enregistrer"), view -> this.finishCapture());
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
		boolean fresh = this._capture.count() == 0 && !this._running;

		this._indicator.setText(this._running ? "● " + tr("capturing", "capture en cours")
			: fresh ? tr("ready", "prêt") : tr("paused", "en pause"));
		if (message.isEmpty() && fresh) message = tr("press Start, then walk slowly", "appuyez sur Démarrer, puis marchez lentement");
		this._indicator.setTextColor(this._running ? Ui.DARK.warn : Color.WHITE);

		String state = this._tracking ? "" : tr("move slowly, looking for landmarks", "bougez lentement, recherche de repères");

		this._status.setText(this._capture.count() + " " + tr("photos", "photos")
			+ " · " + String.format(Locale.getDefault(), "%.1f m", this._walk.walked())
			+ (state.isEmpty() ? "" : " · " + state)
			+ (message.isEmpty() ? "" : " · " + message));
		this._auto.setText(this._running ? tr("Pause", "Pause") : tr("Start", "Démarrer"));
	}

	private void toggle() {
		this._running = !this._running;
		this.status("");
	}

	private void report(String message) {
		this.runOnUiThread(() -> this.status(message));
	}

	// ---------- ARCore, on the GL thread ----------

	@Override
	public void onSurfaceCreated(GL10 gl, EGLConfig config) {
		GLES20.glClearColor(0, 0, 0, 1);
		this._background.create();
		this._points.create();
	}

	@Override
	public void onSurfaceChanged(GL10 gl, int width, int height) {
		GLES20.glViewport(0, 0, width, height);
		this._width = width;
		this._height = height;
		this._resized = true;
	}

	@Override
	public void onDrawFrame(GL10 gl) {
		GLES20.glClear(GLES20.GL_COLOR_BUFFER_BIT | GLES20.GL_DEPTH_BUFFER_BIT);

		Session session = this._session;

		if (session == null) return;
		try {
			if (this._resized) {
				session.setDisplayGeometry(this._rotation, this._width, this._height);
				this._resized = false;
			}
			session.setCameraTextureName(this._background.texture());

			Frame frame = session.update();

			this._background.draw(frame);
			this.track(frame);
			this.measure(frame);
			this.overlay(frame);
		} catch (CameraNotAvailableException e) {
			this.report(tr("camera not available", "caméra indisponible"));
		}
	}

	private void track(Frame frame) {
		com.google.ar.core.Camera camera = frame.getCamera(); // not the camera of the photo mode
		boolean tracking = camera.getTrackingState() == TrackingState.TRACKING;

		if (tracking != this._tracking) {
			this._tracking = tracking;
			this.report("");
		}
		if (!tracking || !this._running || this._busy) return;
		if (this._capture.count() >= CaptureSession.MAX_PHOTOS) {
			this._running = false;
			this.report(tr("limit reached, save", "limite atteinte, enregistrez"));
			return;
		}

		Pose pose = camera.getPose();
		float[] position = pose.getTranslation();
		float[] axis = pose.getZAxis();

		if (!this._walk.due(position, axis, SystemClock.elapsedRealtime())) return;
		// The image is given back to ARCore as soon as it is copied
		try (Image image = frame.acquireCameraImage()) {
			Image.Plane[] planes = image.getPlanes();
			int width = image.getWidth();
			int height = image.getHeight();
			byte[] pixels = Yuv.nv21(planes[0].getBuffer(), planes[0].getRowStride(), planes[1].getBuffer(), planes[2].getBuffer(),
				planes[1].getRowStride(), planes[1].getPixelStride(), width, height);
			CameraIntrinsics lens = camera.getImageIntrinsics();
			float[] focal = lens.getFocalLength();
			float[] center = lens.getPrincipalPoint();

			this._camera = "{\"fx\":" + focal[0] + ",\"fy\":" + focal[1] + ",\"cx\":" + center[0] + ",\"cy\":" + center[1]
				+ ",\"width\":" + width + ",\"height\":" + height + ",\"device\":" + XcapWriter.quoted(Build.MODEL) + "}\n";
			this._busy = true;
			this._files.execute(() -> this.keep(pixels, width, height, focal[0], position, axis));
		} catch (NotYetAvailableException e) {
			// The next frames will have it
		}
	}

	// A depth of the frame for the preview, a few times a second while capturing
	private void measure(Frame frame) {
		long now = SystemClock.elapsedRealtime();

		if (!this._depth || !this._tracking || !this._running || this._integrating || now - this._sampled < SAMPLED) return;
		try (Image image = frame.acquireDepthImage16Bits()) {
			Image.Plane plane = image.getPlanes()[0];
			ByteBuffer bytes = plane.getBuffer().order(ByteOrder.LITTLE_ENDIAN);
			int width = image.getWidth();
			int height = image.getHeight();
			short[] depth = new short[width * height];

			for (int y = 0; y < height; ++y) {
				for (int x = 0; x < width; ++x) depth[y * width + x] = bytes.getShort(y * plane.getRowStride() + x * plane.getPixelStride());
			}

			// The depth covers the picture of the screen: its lens, brought to the size of the depth
			com.google.ar.core.Camera camera = frame.getCamera();
			CameraIntrinsics lens = camera.getTextureIntrinsics();
			int[] size = lens.getImageDimensions();
			float wide = (float) width / size[0];
			float high = (float) height / size[1];
			float fx = lens.getFocalLength()[0] * wide;
			float fy = lens.getFocalLength()[1] * high;
			float cx = lens.getPrincipalPoint()[0] * wide;
			float cy = lens.getPrincipalPoint()[1] * high;
			float[] pose = new float[16];

			camera.getPose().toMatrix(pose, 0);
			this._sampled = now;
			this._integrating = true;
			this._depths.execute(() -> this.add(depth, width, height, fx, fy, cx, cy, pose));
		} catch (NotYetAvailableException e) {
			// The first depths come after a few movements
		}
	}

	private void add(short[] depth, int width, int height, float fx, float fy, float cx, float cy, float[] pose) {
		this._preview.integrate(depth, width, height, fx, fy, cx, cy, pose);
		if (SystemClock.elapsedRealtime() - this._shown >= SHOWN) {
			this._points.show(this._preview.points(PreviewPoints.MOST));
			this._shown = SystemClock.elapsedRealtime();
		}
		this._integrating = false;
	}

	// What is already covered, over the picture
	private void overlay(Frame frame) {
		com.google.ar.core.Camera camera = frame.getCamera();

		if (!this._depth || camera.getTrackingState() != TrackingState.TRACKING) return;

		float[] view = new float[16];
		float[] projection = new float[16];
		float[] both = new float[16];

		camera.getViewMatrix(view, 0);
		camera.getProjectionMatrix(projection, 0, 0.1f, 30);
		Matrix.multiplyMM(both, 0, projection, 0, view, 0);
		this._points.draw(both);
	}

	// ---------- The photos, on their thread ----------

	// A blurred photo is dropped: the walk asks again a moment later
	private void keep(byte[] pixels, int width, int height, float focal, float[] position, float[] axis) {
		try {
			int step = Math.max(1, width / MEASURED);
			double sharpness = Guide.sharpness(Yuv.gray(pixels, width, height, step), width / step, height / step);

			if (this._guide.blurred(sharpness)) {
				this.report(tr("blurred, not kept: move slower", "flou, non gardée : bougez moins vite"));
				return;
			}

			ByteArrayOutputStream jpeg = new ByteArrayOutputStream();

			new YuvImage(pixels, ImageFormat.NV21, width, height, null).compressToJpeg(new Rect(0, 0, width, height), QUALITY, jpeg);

			int number = this._capture.reserve();
			File photo = this._capture.write(number, jpeg.toByteArray());

			// The focal length as a camera writes it: where the reconstruction starts from
			ExifInterface exif = new ExifInterface(photo.getPath());

			exif.setAttribute("FocalLengthIn35mmFilm", String.valueOf(Math.round(focal * 36 / Math.max(width, height))));
			exif.saveAttributes();
			this._capture.pose(number, position);
			this._guide.kept(sharpness);
			this._walk.kept(position, axis);
			this.report("");
		} catch (IOException e) {
			this._running = false;
			this.report(tr("not written: ", "non écrite : ") + e.getMessage());
		} finally {
			this._busy = false;
		}
	}

	// ----------------------------------------------

	private void finishCapture() {
		if (this._saving) return;
		this._running = false;
		this.status("");
		if (this._capture.count() == 0) {
			this.status(tr("no photo yet", "aucune photo"));
		} else if (this._capture.count() < ADVISED) {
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
		this._saving = true;
		this.status(tr("saving…", "enregistrement…"));
		// Behind the photo still being written
		this._files.execute(() -> {
			try {
				this.keepPreview();

				String name = this._capture.save("place", Build.MODEL, this._camera);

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

	// The preview is a help: the photos are saved without it when it cannot be written
	private void keepPreview() {
		try {
			this._capture.writePreview(this._preview);
		} catch (IOException e) {
			this.runOnUiThread(() -> Toast.makeText(this, tr("Preview not saved", "Aperçu non enregistré"), Toast.LENGTH_LONG).show());
		}
	}

	// Leaving with photos is asked. Kept, they are taken back by the photo mode: the positions hold within one walk
	@SuppressWarnings("deprecation") // the dispatcher of Android 13 is not on the older ones
	@Override
	public void onBackPressed() {
		if (this._saving) return;
		if (this._capture.count() == 0) {
			super.onBackPressed();
			return;
		}
		this._running = false;
		this.status("");
		new AlertDialog.Builder(this)
			.setMessage(tr("The photos are not saved yet.", "Les photos ne sont pas encore enregistrées."))
			.setPositiveButton(tr("Keep for later", "Garder pour plus tard"), (dialog, which) -> this.finish())
			.setNegativeButton(tr("Delete them", "Les supprimer"), (dialog, which) -> {
				this._files.execute(this._capture::discard);
				this.finish();
			})
			.setNeutralButton(tr("Continue", "Continuer"), null)
			.show();
	}

	@Override
	public void onRequestPermissionsResult(int request, String[] permissions, int[] results) {
		if (request != PERMISSION) return;
		// Given: the resume that follows opens the session
		if (results.length == 0 || results[0] != PackageManager.PERMISSION_GRANTED)
			this.leave(tr("The camera is needed to scan", "La caméra est nécessaire pour scanner"));
	}

	private void leave(String message) {
		Toast.makeText(this, message, Toast.LENGTH_LONG).show();
		this.finish();
	}

	// The biggest pictures ARCore can give: the ones by default are too small to rebuild from
	private static void largest(Session session) {
		CameraConfig best = null;

		for (CameraConfig config: session.getSupportedCameraConfigs(new CameraConfigFilter(session))) {
			Size size = config.getImageSize();

			if (best == null || size.getWidth() * size.getHeight() > best.getImageSize().getWidth() * best.getImageSize().getHeight())
				best = config;
		}
		if (best != null) session.setCameraConfig(best);
	}

	// False: ARCore is being installed, or is not to be had
	private boolean open() {
		if (this._session != null) return true;
		try {
			if (ArCoreApk.getInstance().requestInstall(this, !this._asked) == ArCoreApk.InstallStatus.INSTALL_REQUESTED) {
				this._asked = true;
				return false;
			}

			Session session = new Session(this);

			largest(session);

			Config config = new Config(session);

			config.setFocusMode(Config.FocusMode.AUTO);
			config.setPlaneFindingMode(Config.PlaneFindingMode.DISABLED);
			config.setLightEstimationMode(Config.LightEstimationMode.DISABLED);
			this._depth = session.isDepthModeSupported(Config.DepthMode.AUTOMATIC);
			if (this._depth) config.setDepthMode(Config.DepthMode.AUTOMATIC);
			session.configure(config);
			this._session = session;
			return true;
		} catch (UnavailableException e) {
			this.leave(tr("ARCore is not available: use the photo mode, then a marker or a measure for the scale",
				"ARCore n'est pas disponible : utilisez le mode photo, puis un marqueur ou une mesure pour l'échelle"));
			return false;
		}
	}

	@Override
	protected void onResume() {
		super.onResume();
		if (Build.VERSION.SDK_INT >= 23 && this.checkSelfPermission(Manifest.permission.CAMERA) != PackageManager.PERMISSION_GRANTED) return;
		if (!this.open()) return;
		try {
			this._session.resume();
		} catch (CameraNotAvailableException e) {
			this.leave(tr("camera not available", "caméra indisponible"));
			return;
		}
		this._surface.onResume();
		this.status("");
	}

	@Override
	protected void onPause() {
		this._running = false;
		// The drawing stops before the session: it must not ask a paused one
		this._surface.onPause();
		if (this._session != null) this._session.pause();
		this.status("");
		super.onPause();
	}

	@Override
	protected void onDestroy() {
		this._files.shutdown(); // what is queued is still written
		this._depths.shutdown();
		if (this._session != null) this._session.close();
		this._session = null;
		super.onDestroy();
	}
}
