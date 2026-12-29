/* What the parts of the page share: its state, its elements and the server */
"use strict";

window.xmesh = window.xmesh || {};

(function (x, xmesh) {
    const $ = id => document.getElementById(id);
    const state = { projects: [], current: null, method: "distance", points: [], segments: [], steps: {}, build: null, polling: null, delay: 0,
        measuring: false, heightNext: false, height: null, cloud: false,
        comparison: null, shown: null };

    /* The server answers in JSON; an error answer is thrown with its text */
    async function api(path, options) {
        const response = await fetch(path, options);

        if (!response.ok) {
            const body = await response.json().catch(() => null);

            throw new Error(body && body.error ? body.error : `HTTP ${response.status}`);
        }
        return response.json();
    }

    const query = (path, more) => `${path}?${new URLSearchParams(Object.assign({ name: state.current.name }, more))}`;
    const post = (path, body) => api(query(path), { method: "POST", body: body ? JSON.stringify(body) : "" });
    const failed = error => x.toast(error.message, "danger", 6000);
    const running = () => state.build && (state.build.state === "waiting" || state.build.state === "running");

    /* app.view: the 3D view, null before the page is there and without WebGL 2 */
    xmesh.app = { state, $, view: null, api, query, post, failed, running };
})(window.x, window.xmesh);
