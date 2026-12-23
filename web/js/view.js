/* The 3D view: WebGL2 for the model, a 2D canvas above it for the picked points */
"use strict";

window.xmesh = window.xmesh || {};

(function (xmesh) {
    const VERTEX = `#version 300 es
        layout(location = 0) in vec3 position;
        layout(location = 1) in vec3 normal;
        layout(location = 2) in vec2 uv;
        layout(location = 3) in vec4 color;
        uniform mat4 projection;
        uniform mat4 camera;
        out vec3 vNormal;
        out vec3 vPosition;
        out vec2 vUv;
        out vec4 vColor;
        void main() {
            vec4 eye = camera * vec4(position, 1.0);
            vNormal = mat3(camera) * normal;
            vPosition = eye.xyz;
            vUv = uv;
            vColor = color;
            gl_PointSize = 2.0;
            gl_Position = projection * eye;
        }`;
    /* Headlight, both sides: an open scan is seen from inside too */
    const FRAGMENT = `#version 300 es
        precision mediump float;
        in vec3 vNormal;
        in vec3 vPosition;
        in vec2 vUv;
        in vec4 vColor;
        uniform sampler2D image;
        uniform bool textured;
        uniform bool lit;
        out vec4 result;
        void main() {
            vec4 base = textured ? texture(image, vUv) : vColor;
            float light = lit ? 0.3 + 0.7 * abs(dot(normalize(vNormal), normalize(vPosition))) : 1.0;
            result = vec4(base.rgb * light, 1.0);
        }`;
    const FOV = Math.PI / 4;

    const sub = (a, b) => [a[0] - b[0], a[1] - b[1], a[2] - b[2]];
    const add = (a, b) => [a[0] + b[0], a[1] + b[1], a[2] + b[2]];
    const scale = (a, s) => [a[0] * s, a[1] * s, a[2] * s];
    const dot = (a, b) => a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
    const cross = (a, b) => [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]];
    const normalized = a => scale(a, 1 / (Math.hypot(...a) || 1));

    function program(gl) {
        const made = gl.createProgram();

        for (const [type, source] of [[gl.VERTEX_SHADER, VERTEX], [gl.FRAGMENT_SHADER, FRAGMENT]]) {
            const shader = gl.createShader(type);

            gl.shaderSource(shader, source);
            gl.compileShader(shader);
            gl.attachShader(made, shader);
        }
        gl.linkProgram(made);
        if (!gl.getProgramParameter(made, gl.LINK_STATUS)) throw new Error(gl.getProgramInfoLog(made) || "shader");
        return made;
    }

    /* canvas: the model. overlay: same place, above, takes no pointer. picked(point): a click on the model */
    function createView(canvas, overlay, picked) {
        const gl = canvas.getContext("webgl2", { antialias: true });

        if (!gl) return null;

        const shader = program(gl);
        const at = name => gl.getUniformLocation(shader, name);
        const uniforms = { projection: at("projection"), camera: at("camera"), textured: at("textured"), lit: at("lit") };
        let parts = [];
        let marks = [];
        let closed = false;
        let low = [0, 0, 0];
        let high = [0, 0, 0];
        const orbit = { target: [0, 0, 0], yaw: 0.6, pitch: 0.4, distance: 1 };
        let queued = false;

        const radius = () => Math.hypot(...sub(high, low)) / 2 || 1;

        /* Eye and axes of the camera from the orbit */
        function frame() {
            const back = [Math.cos(orbit.pitch) * Math.sin(orbit.yaw), Math.sin(orbit.pitch), Math.cos(orbit.pitch) * Math.cos(orbit.yaw)];
            const right = normalized(cross([0, 1, 0], back));

            return { eye: add(orbit.target, scale(back, orbit.distance)), back, right, up: cross(back, right) };
        }

        function matrices() {
            const { eye, back, right, up } = frame();
            const camera = new Float32Array([
                right[0], up[0], back[0], 0,
                right[1], up[1], back[1], 0,
                right[2], up[2], back[2], 0,
                -dot(right, eye), -dot(up, eye), -dot(back, eye), 1,
            ]);
            const near = radius() / 500;
            const far = orbit.distance + radius() * 4;
            const f = 1 / Math.tan(FOV / 2);
            const projection = new Float32Array([
                f / (canvas.width / canvas.height || 1), 0, 0, 0,
                0, f, 0, 0,
                0, 0, (far + near) / (near - far), -1,
                0, 0, (2 * far * near) / (near - far), 0,
            ]);
            return { camera, projection };
        }

        /* A world point in CSS pixels of the canvas, null behind the eye */
        function project(point) {
            const { eye, back, right, up } = frame();
            const local = sub(point, eye);
            const depth = -dot(local, back);

            if (depth <= 0) return null;

            const f = canvas.clientHeight / 2 / Math.tan(FOV / 2);

            return [canvas.clientWidth / 2 + dot(local, right) * f / depth, canvas.clientHeight / 2 - dot(local, up) * f / depth];
        }

        function drawMarks() {
            const context = overlay.getContext("2d");
            const color = getComputedStyle(document.documentElement).getPropertyValue("--accent").trim();
            const ratio = window.devicePixelRatio || 1;

            context.setTransform(ratio, 0, 0, ratio, 0, 0);
            context.clearRect(0, 0, canvas.clientWidth, canvas.clientHeight);
            context.strokeStyle = color;
            context.fillStyle = color;
            context.lineWidth = 2;
            for (const line of marks) {
                const shown = line.points.map(project);

                context.beginPath();
                shown.forEach((p, i) => p && (i === 0 ? context.moveTo(...p) : context.lineTo(...p)));
                if (closed && shown.length === 4 && shown.every(Boolean)) context.closePath();
                context.stroke();
                for (const p of shown) {
                    if (!p) continue;
                    context.beginPath();
                    context.arc(p[0], p[1], 4, 0, 2 * Math.PI);
                    context.fill();
                }
                if (line.label && shown.length === 2 && shown.every(Boolean))
                    context.fillText(line.label, (shown[0][0] + shown[1][0]) / 2 + 6, (shown[0][1] + shown[1][1]) / 2 - 6);
            }
        }

        function draw() {
            queued = false;

            const ratio = window.devicePixelRatio || 1;

            for (const layer of [canvas, overlay]) {
                const width = Math.round(canvas.clientWidth * ratio);
                const height = Math.round(canvas.clientHeight * ratio);

                if (layer.width !== width || layer.height !== height) {
                    layer.width = width;
                    layer.height = height;
                }
            }
            gl.viewport(0, 0, canvas.width, canvas.height);
            gl.clearColor(0, 0, 0, 0);
            gl.clear(gl.COLOR_BUFFER_BIT | gl.DEPTH_BUFFER_BIT);
            gl.enable(gl.DEPTH_TEST);
            gl.useProgram(shader);

            const { camera, projection } = matrices();

            gl.uniformMatrix4fv(uniforms.camera, false, camera);
            gl.uniformMatrix4fv(uniforms.projection, false, projection);
            for (const part of parts) {
                gl.bindVertexArray(part.array);
                gl.uniform1i(uniforms.textured, part.texture ? 1 : 0);
                gl.uniform1i(uniforms.lit, part.lit ? 1 : 0);
                if (part.texture) gl.bindTexture(gl.TEXTURE_2D, part.texture);
                if (part.indices) gl.drawElements(gl.TRIANGLES, part.count, gl.UNSIGNED_INT, 0);
                else gl.drawArrays(part.points ? gl.POINTS : gl.TRIANGLES, 0, part.count);
            }
            gl.bindVertexArray(null);
            drawMarks();
        }

        /* One drawing per frame whatever the number of moves */
        function redraw() {
            if (queued) return;
            queued = true;
            requestAnimationFrame(draw);
        }

        function upload(source) {
            const part = { source, array: gl.createVertexArray(), buffers: [], texture: null, lit: Boolean(source.normals) };

            gl.bindVertexArray(part.array);

            const attribute = (index, data, size, type, normalize) => {
                if (!data) return;

                const buffer = gl.createBuffer();

                part.buffers.push(buffer);
                gl.bindBuffer(gl.ARRAY_BUFFER, buffer);
                gl.bufferData(gl.ARRAY_BUFFER, data, gl.STATIC_DRAW);
                gl.enableVertexAttribArray(index);
                gl.vertexAttribPointer(index, size, type, normalize, 0, 0);
            };
            attribute(0, source.positions, 3, gl.FLOAT, false);
            attribute(1, source.normals, 3, gl.FLOAT, false);
            attribute(2, source.uvs, 2, gl.FLOAT, false);
            attribute(3, source.colors, 4, gl.UNSIGNED_BYTE, true);
            /* Without color: a neutral grey */
            if (!source.colors) gl.vertexAttrib4f(3, 0.72, 0.72, 0.72, 1);
            part.indices = source.indices;
            part.points = source.points;
            part.count = source.indices ? source.indices.length : source.positions.length / 3;
            if (source.indices) {
                const buffer = gl.createBuffer();

                part.buffers.push(buffer);
                gl.bindBuffer(gl.ELEMENT_ARRAY_BUFFER, buffer);
                gl.bufferData(gl.ELEMENT_ARRAY_BUFFER, source.indices, gl.STATIC_DRAW);
            }
            gl.bindVertexArray(null);
            if (source.image) {
                part.texture = gl.createTexture();
                gl.bindTexture(gl.TEXTURE_2D, part.texture);
                gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA, gl.RGBA, gl.UNSIGNED_BYTE, source.image);
                gl.generateMipmap(gl.TEXTURE_2D);
            }
            return part;
        }

        function release() {
            for (const part of parts) {
                for (const buffer of part.buffers) gl.deleteBuffer(buffer);
                gl.deleteVertexArray(part.array);
                if (part.texture) gl.deleteTexture(part.texture);
            }
            parts = [];
        }

        function fit() {
            orbit.target = scale(add(low, high), 0.5);
            orbit.distance = radius() / Math.sin(FOV / 2);
            redraw();
        }

        /* model: of parseGlb. keep: the camera stays where it is */
        function load(model, keep) {
            release();
            low = [Infinity, Infinity, Infinity];
            high = [-Infinity, -Infinity, -Infinity];
            for (const source of model ? model.primitives : []) {
                for (let i = 0; i < source.positions.length; ++i) {
                    low[i % 3] = Math.min(low[i % 3], source.positions[i]);
                    high[i % 3] = Math.max(high[i % 3], source.positions[i]);
                }
                parts.push(upload(source));
            }
            if (!parts.length) {
                low = [0, 0, 0];
                high = [0, 0, 0];
            }
            if (keep) redraw();
            else fit();
        }

        /* The first triangle under the pixel; of a point cloud, the point closest to the ray */
        function pick(px, py) {
            const { eye, back, right, up } = frame();
            const f = canvas.clientHeight / 2 / Math.tan(FOV / 2);
            const ray = normalized(add(add(scale(right, (px - canvas.clientWidth / 2) / f), scale(up, (canvas.clientHeight / 2 - py) / f)), scale(back, -1)));
            let best = Infinity;
            let found = null;
            let aside = 0.02;

            for (const part of parts) {
                const p = part.source.positions;
                const vertex = i => [p[i * 3], p[i * 3 + 1], p[i * 3 + 2]];

                if (part.points) {
                    for (let i = 0; i < part.count; ++i) {
                        const to = sub(vertex(i), eye);
                        const along = dot(to, ray);

                        if (along <= 0) continue;

                        const gap = Math.hypot(...sub(to, scale(ray, along))) / along;

                        if (gap < aside) {
                            aside = gap;
                            found = vertex(i);
                        }
                    }
                    continue;
                }
                for (let t = 0; t + 2 < part.count; t += 3) {
                    const [a, b, c] = [0, 1, 2].map(k => vertex(part.indices ? part.indices[t + k] : t + k));
                    const first = sub(b, a);
                    const second = sub(c, a);
                    const h = cross(ray, second);
                    const det = dot(first, h);

                    if (det === 0) continue;

                    const s = sub(eye, a);
                    const u = dot(s, h) / det;

                    if (u < 0 || u > 1) continue;

                    const q = cross(s, first);
                    const v = dot(ray, q) / det;

                    if (v < 0 || u + v > 1) continue;

                    const distance = dot(second, q) / det;

                    if (distance > 0 && distance < best) {
                        best = distance;
                        found = add(eye, scale(ray, distance));
                    }
                }
            }
            return found;
        }

        function turn(dx, dy) {
            orbit.yaw -= dx * 0.008;
            orbit.pitch = Math.max(-1.55, Math.min(1.55, orbit.pitch + dy * 0.008));
            redraw();
        }

        function pan(dx, dy) {
            const { right, up } = frame();
            const unit = 2 * orbit.distance * Math.tan(FOV / 2) / (canvas.clientHeight || 1);

            orbit.target = add(orbit.target, add(scale(right, -dx * unit), scale(up, dy * unit)));
            redraw();
        }

        function zoom(factor) {
            orbit.distance = Math.max(radius() / 100, Math.min(radius() * 20, orbit.distance * factor));
            redraw();
        }

        /* One pointer turns (shift or another button: moves), two zoom and move. A still press picks */
        const pointers = new Map();
        let moved = 0;

        const centre = () => {
            const all = [...pointers.values()];
            const x = all.reduce((sum, p) => sum + p.x, 0) / all.length;
            const y = all.reduce((sum, p) => sum + p.y, 0) / all.length;

            return { x, y, spread: all.length > 1 ? Math.hypot(all[0].x - all[1].x, all[0].y - all[1].y) : 0 };
        };

        canvas.addEventListener("pointerdown", event => {
            canvas.setPointerCapture(event.pointerId);
            if (!pointers.size) moved = 0;
            else moved = Infinity;
            pointers.set(event.pointerId, { x: event.clientX, y: event.clientY });
        });
        canvas.addEventListener("pointermove", event => {
            if (!pointers.has(event.pointerId)) return;

            const before = centre();

            pointers.set(event.pointerId, { x: event.clientX, y: event.clientY });

            const now = centre();

            moved += Math.abs(now.x - before.x) + Math.abs(now.y - before.y);
            if (pointers.size > 1) {
                if (now.spread > 0) zoom(before.spread / now.spread);
                pan(now.x - before.x, now.y - before.y);
            } else if (event.shiftKey || event.buttons & 6) {
                pan(now.x - before.x, now.y - before.y);
            } else {
                turn(now.x - before.x, now.y - before.y);
            }
        });
        const lift = event => {
            if (!pointers.delete(event.pointerId) || pointers.size || moved > 5 || event.type !== "pointerup" || event.button !== 0) return;

            const box = canvas.getBoundingClientRect();
            const point = pick(event.clientX - box.left, event.clientY - box.top);

            if (point) picked(point);
        };

        canvas.addEventListener("pointerup", lift);
        canvas.addEventListener("pointercancel", lift);
        canvas.addEventListener("contextmenu", event => event.preventDefault());
        canvas.addEventListener("wheel", event => {
            event.preventDefault();
            zoom(Math.exp(event.deltaY * 0.001));
        }, { passive: false });
        canvas.addEventListener("keydown", event => {
            const moves = { ArrowLeft: [-20, 0], ArrowRight: [20, 0], ArrowUp: [0, -20], ArrowDown: [0, 20] };

            if (event.key in moves) (event.shiftKey ? pan : turn)(...moves[event.key]);
            else if (event.key === "+" || event.key === "=") zoom(0.85);
            else if (event.key === "-") zoom(1.18);
            else if (event.key === "f") fit();
            else return;
            event.preventDefault();
        });
        new ResizeObserver(redraw).observe(canvas);

        return {
            load,
            fit,
            redraw,
            /* lines: [{points: [[x, y, z]], label}] */
            setMarks(lines, loop) {
                marks = lines;
                closed = Boolean(loop);
                redraw();
            },
            size: () => sub(high, low),
        };
    }

    xmesh.createView = createView;
})(window.xmesh);
