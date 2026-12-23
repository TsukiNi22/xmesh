// The back camera: a preview on the screen, a JPEG when asked. Every callback comes on its own thread
package io.github.tsukini22.xmesh;

import android.annotation.SuppressLint;
import android.content.Context;
import android.graphics.ImageFormat;
import android.graphics.SurfaceTexture;
import android.hardware.camera2.CameraAccessException;
import android.hardware.camera2.CameraCaptureSession;
import android.hardware.camera2.CameraCharacteristics;
import android.hardware.camera2.CameraDevice;
import android.hardware.camera2.CameraManager;
import android.hardware.camera2.CaptureFailure;
import android.hardware.camera2.CaptureRequest;
import android.hardware.camera2.params.StreamConfigurationMap;
import android.media.Image;
import android.media.ImageReader;
import android.os.Handler;
import android.os.HandlerThread;
import android.util.Size;
import android.util.SizeF;
import android.view.Surface;
import java.nio.ByteBuffer;
import java.util.Arrays;

final class Camera {
	interface Listener {
		void opened(Size preview); // the size of the preview, landscape as the sensor
		void photo(byte[] jpeg);
		void failed(String message);
	}

	private static final long MAX_PIXELS = 12_600_000; // more costs hours of compute for little detail

	private final CameraManager _manager;
	private final Listener _listener;
	private final HandlerThread _thread = new HandlerThread("camera");
	private final Handler _handler;

	private String _id;
	private int _orientation = 90; // of the sensor, the screen being locked upright
	private float _focal = 0; // mm, 0: not told
	private float _sensorWidth = 0; // mm, 0: not told
	private Size _photo;
	private Size _preview;
	private CameraDevice _device;
	private CameraCaptureSession _session;
	private ImageReader _reader;
	private Surface _surface;
	private boolean _closed = false;

	Camera(Context context, Listener listener) {
		this._manager = (CameraManager) context.getSystemService(Context.CAMERA_SERVICE);
		this._listener = listener;
		this._thread.start();
		this._handler = new Handler(this._thread.getLooper());
	}

	float focal() {return this._focal;}

	float sensorWidth() {return this._sensorWidth;}

	Size photoSize() {return this._photo;}

	// The permission is the caller's: asked before
	@SuppressLint("MissingPermission")
	void open(SurfaceTexture texture) {
		try {
			this.choose();
			texture.setDefaultBufferSize(this._preview.getWidth(), this._preview.getHeight());
			this._surface = new Surface(texture);
			this._reader = ImageReader.newInstance(this._photo.getWidth(), this._photo.getHeight(), ImageFormat.JPEG, 2);
			this._reader.setOnImageAvailableListener(this::read, this._handler);
			this._manager.openCamera(this._id, new CameraDevice.StateCallback() {
				@Override
				public void onOpened(CameraDevice device) {Camera.this.start(device);}

				@Override
				public void onDisconnected(CameraDevice device) {
					device.close();
					Camera.this._listener.failed("the camera was taken by another application");
				}

				@Override
				public void onError(CameraDevice device, int error) {
					device.close();
					Camera.this._listener.failed("camera error " + error);
				}
			}, this._handler);
		} catch (CameraAccessException | IllegalArgumentException | SecurityException e) {
			this._listener.failed("camera: " + e.getMessage());
		}
	}

	private void choose() throws CameraAccessException {
		for (String id: this._manager.getCameraIdList()) {
			CameraCharacteristics characteristics = this._manager.getCameraCharacteristics(id);
			Integer facing = characteristics.get(CameraCharacteristics.LENS_FACING);

			if (facing == null || facing != CameraCharacteristics.LENS_FACING_BACK) continue;

			StreamConfigurationMap map = characteristics.get(CameraCharacteristics.SCALER_STREAM_CONFIGURATION_MAP);

			if (map == null) continue;

			Integer orientation = characteristics.get(CameraCharacteristics.SENSOR_ORIENTATION);
			float[] focals = characteristics.get(CameraCharacteristics.LENS_INFO_AVAILABLE_FOCAL_LENGTHS);
			SizeF sensor = characteristics.get(CameraCharacteristics.SENSOR_INFO_PHYSICAL_SIZE);

			this._id = id;
			if (orientation != null) this._orientation = orientation;
			if (focals != null && focals.length > 0) this._focal = focals[0];
			if (sensor != null) this._sensorWidth = sensor.getWidth();
			this._photo = largest(map.getOutputSizes(ImageFormat.JPEG), MAX_PIXELS, null);
			this._preview = largest(map.getOutputSizes(SurfaceTexture.class), 1920L * 1440L, this._photo);
			return;
		}
		throw new IllegalArgumentException("no back camera");
	}

	// The largest under the limit, of the shape asked when one has it, else the smallest
	private static Size largest(Size[] sizes, long limit, Size shape) {
		Size best = null;
		Size smallest = sizes[0];
		boolean shaped = false;

		for (Size size: sizes) {
			long pixels = (long) size.getWidth() * size.getHeight();
			boolean same = shape != null && (long) size.getWidth() * shape.getHeight() == (long) size.getHeight() * shape.getWidth();

			if (pixels < (long) smallest.getWidth() * smallest.getHeight()) smallest = size;
			if (pixels > limit || (shaped && !same)) continue;
			if (best == null || (same && !shaped) || pixels > (long) best.getWidth() * best.getHeight()) {
				best = size;
				shaped = same;
			}
		}
		return best == null ? smallest : best;
	}

	@SuppressWarnings("deprecation") // the newer form needs Android 9
	private synchronized void start(CameraDevice device) {
		if (this._closed) {
			device.close();
			return;
		}
		this._device = device;
		try {
			device.createCaptureSession(Arrays.asList(this._surface, this._reader.getSurface()), new CameraCaptureSession.StateCallback() {
				@Override
				public void onConfigured(CameraCaptureSession session) {Camera.this.preview(session);}

				@Override
				public void onConfigureFailed(CameraCaptureSession session) {Camera.this._listener.failed("the camera refused the preview");}
			}, this._handler);
		} catch (CameraAccessException | IllegalStateException e) {
			this._listener.failed("camera: " + e.getMessage());
		}
	}

	private synchronized void preview(CameraCaptureSession session) {
		if (this._closed) return;
		this._session = session;
		try {
			CaptureRequest.Builder request = this._device.createCaptureRequest(CameraDevice.TEMPLATE_PREVIEW);

			request.addTarget(this._surface);
			request.set(CaptureRequest.CONTROL_AF_MODE, CaptureRequest.CONTROL_AF_MODE_CONTINUOUS_PICTURE);
			session.setRepeatingRequest(request.build(), null, this._handler);
			this._listener.opened(this._preview);
		} catch (CameraAccessException | IllegalStateException e) {
			this._listener.failed("camera: " + e.getMessage());
		}
	}

	// false: not ready. Else photo() or failed() follows
	synchronized boolean shoot() {
		if (this._closed || this._session == null) return false;
		try {
			CaptureRequest.Builder request = this._device.createCaptureRequest(CameraDevice.TEMPLATE_STILL_CAPTURE);

			request.addTarget(this._reader.getSurface());
			request.set(CaptureRequest.CONTROL_AF_MODE, CaptureRequest.CONTROL_AF_MODE_CONTINUOUS_PICTURE);
			request.set(CaptureRequest.JPEG_ORIENTATION, this._orientation);
			request.set(CaptureRequest.JPEG_QUALITY, (byte) 92);
			this._session.capture(request.build(), new CameraCaptureSession.CaptureCallback() {
				@Override
				public void onCaptureFailed(CameraCaptureSession session, CaptureRequest request, CaptureFailure failure) {
					Camera.this._listener.failed("photo not taken");
				}
			}, this._handler);
			return true;
		} catch (CameraAccessException | IllegalStateException e) {
			this._listener.failed("camera: " + e.getMessage());
			return false;
		}
	}

	private void read(ImageReader reader) {
		try (Image image = reader.acquireNextImage()) {
			if (image == null) return;

			ByteBuffer buffer = image.getPlanes()[0].getBuffer();
			byte[] jpeg = new byte[buffer.remaining()];

			buffer.get(jpeg);
			this._listener.photo(jpeg);
		} catch (IllegalStateException e) {
			this._listener.failed("photo not read: " + e.getMessage());
		}
	}

	synchronized void close() {
		this._closed = true;
		if (this._session != null) this._session.close();
		if (this._device != null) this._device.close();
		if (this._reader != null) this._reader.close();
		if (this._surface != null) this._surface.release();
		this._thread.quitSafely();
	}
}
