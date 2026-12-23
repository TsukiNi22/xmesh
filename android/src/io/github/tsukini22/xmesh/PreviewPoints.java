// What the depth sensor already saw, drawn as points over the picture of the camera
package io.github.tsukini22.xmesh;

import android.opengl.GLES20;
import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.nio.FloatBuffer;

// Drawn on the GL thread, the points being given from another one
final class PreviewPoints {
	static final int MOST = 20000;

	private static final String VERTEX = "uniform mat4 view;\n"
		+ "attribute vec3 position;\n"
		+ "void main() {\n"
		+ "    gl_Position = view * vec4(position, 1.0);\n"
		+ "    gl_PointSize = 5.0;\n"
		+ "}\n";
	// The green of xsuite, the picture still seen through
	private static final String FRAGMENT = "precision mediump float;\n"
		+ "void main() {\n"
		+ "    gl_FragColor = vec4(0.24, 0.86, 0.59, 0.6);\n"
		+ "}\n";

	private final FloatBuffer _buffer = ByteBuffer.allocateDirect(MOST * 3 * Float.BYTES).order(ByteOrder.nativeOrder()).asFloatBuffer();

	private volatile float[] _next = null; // given and not yet taken
	private int _program = 0;
	private int _count = 0;

	// The context is new: the program is made again, the points are still in the buffer
	void create() {
		this._program = GLES20.glCreateProgram();
		GLES20.glAttachShader(this._program, shader(GLES20.GL_VERTEX_SHADER, VERTEX));
		GLES20.glAttachShader(this._program, shader(GLES20.GL_FRAGMENT_SHADER, FRAGMENT));
		GLES20.glLinkProgram(this._program);
	}

	private static int shader(int type, String source) {
		int shader = GLES20.glCreateShader(type);

		GLES20.glShaderSource(shader, source);
		GLES20.glCompileShader(shader);
		return shader;
	}

	// x, y, z of each, at most MOST of them
	void show(float[] points) {this._next = points;}

	void draw(float[] view) {
		float[] next = this._next;

		if (next != null) {
			this._next = null;
			this._buffer.position(0);
			this._buffer.put(next, 0, Math.min(next.length, this._buffer.capacity()));
			this._count = Math.min(next.length / 3, MOST);
		}
		if (this._count == 0) return;
		this._buffer.position(0);

		int position = GLES20.glGetAttribLocation(this._program, "position");

		GLES20.glDisable(GLES20.GL_DEPTH_TEST);
		GLES20.glEnable(GLES20.GL_BLEND);
		GLES20.glBlendFunc(GLES20.GL_SRC_ALPHA, GLES20.GL_ONE_MINUS_SRC_ALPHA);
		GLES20.glUseProgram(this._program);
		GLES20.glUniformMatrix4fv(GLES20.glGetUniformLocation(this._program, "view"), 1, false, view, 0);
		GLES20.glVertexAttribPointer(position, 3, GLES20.GL_FLOAT, false, 0, this._buffer);
		GLES20.glEnableVertexAttribArray(position);
		GLES20.glDrawArrays(GLES20.GL_POINTS, 0, this._count);
		GLES20.glDisableVertexAttribArray(position);
		GLES20.glDisable(GLES20.GL_BLEND);
	}
}
