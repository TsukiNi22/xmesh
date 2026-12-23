// The picture of the camera behind the screen of a walk, as ARCore gives it: an external texture
package io.github.tsukini22.xmesh;

import android.opengl.GLES11Ext;
import android.opengl.GLES20;
import com.google.ar.core.Coordinates2d;
import com.google.ar.core.Frame;
import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.nio.FloatBuffer;

// Every method runs on the GL thread
final class PlaceBackground {
	private static final String VERTEX = "attribute vec2 position;\n"
		+ "attribute vec2 coordinates;\n"
		+ "varying vec2 at;\n"
		+ "void main() {\n"
		+ "    gl_Position = vec4(position, 0.0, 1.0);\n"
		+ "    at = coordinates;\n"
		+ "}\n";
	private static final String FRAGMENT = "#extension GL_OES_EGL_image_external : require\n"
		+ "precision mediump float;\n"
		+ "uniform samplerExternalOES picture;\n"
		+ "varying vec2 at;\n"
		+ "void main() {\n"
		+ "    gl_FragColor = texture2D(picture, at);\n"
		+ "}\n";

	private final FloatBuffer _corners = buffer(); // of the screen
	private final FloatBuffer _coordinates = buffer(); // of the picture, for those corners

	private int _texture = 0;
	private int _program = 0;
	private boolean _placed = false; // the coordinates are known

	private static FloatBuffer buffer() {
		return ByteBuffer.allocateDirect(8 * Float.BYTES).order(ByteOrder.nativeOrder()).asFloatBuffer();
	}

	private static int shader(int type, String source) {
		int shader = GLES20.glCreateShader(type);

		GLES20.glShaderSource(shader, source);
		GLES20.glCompileShader(shader);
		return shader;
	}

	// The context is new: the texture and the program are made again
	void create() {
		int[] names = new int[1];

		GLES20.glGenTextures(1, names, 0);
		this._texture = names[0];
		GLES20.glBindTexture(GLES11Ext.GL_TEXTURE_EXTERNAL_OES, this._texture);
		GLES20.glTexParameteri(GLES11Ext.GL_TEXTURE_EXTERNAL_OES, GLES20.GL_TEXTURE_WRAP_S, GLES20.GL_CLAMP_TO_EDGE);
		GLES20.glTexParameteri(GLES11Ext.GL_TEXTURE_EXTERNAL_OES, GLES20.GL_TEXTURE_WRAP_T, GLES20.GL_CLAMP_TO_EDGE);
		GLES20.glTexParameteri(GLES11Ext.GL_TEXTURE_EXTERNAL_OES, GLES20.GL_TEXTURE_MIN_FILTER, GLES20.GL_LINEAR);
		GLES20.glTexParameteri(GLES11Ext.GL_TEXTURE_EXTERNAL_OES, GLES20.GL_TEXTURE_MAG_FILTER, GLES20.GL_LINEAR);

		this._program = GLES20.glCreateProgram();
		GLES20.glAttachShader(this._program, shader(GLES20.GL_VERTEX_SHADER, VERTEX));
		GLES20.glAttachShader(this._program, shader(GLES20.GL_FRAGMENT_SHADER, FRAGMENT));
		GLES20.glLinkProgram(this._program);

		this._corners.position(0);
		this._corners.put(new float[]{-1, -1, 1, -1, -1, 1, 1, 1});
		this._placed = false;
	}

	int texture() {return this._texture;}

	void draw(Frame frame) {
		if (frame.getTimestamp() == 0) return; // the camera gave nothing yet
		if (!this._placed || frame.hasDisplayGeometryChanged()) {
			this._corners.position(0);
			this._coordinates.position(0);
			frame.transformCoordinates2d(Coordinates2d.OPENGL_NORMALIZED_DEVICE_COORDINATES, this._corners,
				Coordinates2d.TEXTURE_NORMALIZED, this._coordinates);
			this._placed = true;
		}
		this._corners.position(0);
		this._coordinates.position(0);

		int position = GLES20.glGetAttribLocation(this._program, "position");
		int coordinates = GLES20.glGetAttribLocation(this._program, "coordinates");

		GLES20.glDisable(GLES20.GL_DEPTH_TEST);
		GLES20.glUseProgram(this._program);
		GLES20.glActiveTexture(GLES20.GL_TEXTURE0);
		GLES20.glBindTexture(GLES11Ext.GL_TEXTURE_EXTERNAL_OES, this._texture);
		GLES20.glVertexAttribPointer(position, 2, GLES20.GL_FLOAT, false, 0, this._corners);
		GLES20.glVertexAttribPointer(coordinates, 2, GLES20.GL_FLOAT, false, 0, this._coordinates);
		GLES20.glEnableVertexAttribArray(position);
		GLES20.glEnableVertexAttribArray(coordinates);
		GLES20.glDrawArrays(GLES20.GL_TRIANGLE_STRIP, 0, 4);
		GLES20.glDisableVertexAttribArray(position);
		GLES20.glDisableVertexAttribArray(coordinates);
	}
}
