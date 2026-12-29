/* Points picked on the model: measures and scale */
"use strict";

(function (x, xmesh) {
    const app = xmesh.app;
    const { state, $, api, query, post, failed, running } = app;

    const UNITS = { mm: 0.001, cm: 0.01, m: 1 };

    function drawMarks() {
        if (!app.view) return;

        const lines = state.segments.map(segment => ({ points: [segment.a, segment.b], label: `${segment.shown}` }));

        /* A measured area is shown closed */
        lines.push({ points: state.measuring && state.points.length >= 3 ? [...state.points, state.points[0]] : state.points });
        if (state.height) lines.push({ points: [state.height] });
        app.view.setMarks(lines, !state.measuring && state.method === "reference");
    }

    function drawScale() {
        /* Before a model only the side of the printed markers can be told: the other ways pick points on it */
        const built = state.current.built;
        const chosen = built ? state.method : "marker";

        for (const method of ["distance", "reference", "marker"]) $(method).hidden = chosen !== method;
        for (const id of ["methods", "clear"]) $(id).hidden = !built;
        $("hint").textContent = x.i18n.t(`hint.${chosen}`);
        $("segments").replaceChildren(...(chosen === "distance" ? state.segments : []).map(segment => x.h("li", { text: segment.shown })));

        const ready = { distance: state.segments.length > 0, reference: state.points.length === 4, marker: Number($("side").value) > 0 };

        $("apply").disabled = !ready[chosen] || running();

        // A server built without OpenCV reads no marker: the method is greyed, with the reason
        const marker = $("methods").querySelector('[data-choice="marker"]');
        const missing = state.markers === false;

        marker.disabled = missing;
        marker.title = missing ? x.i18n.t("marker.missing") : "";
        $("markerMissing").hidden = !missing;
        $("scaling").hidden = !built && Boolean(missing);
        drawMarks();
    }

    function showFigures(lines, scaled, note) {
        const items = lines.flatMap(([name, value]) => [x.h("dt", { text: x.i18n.t(`figure.${name}`) }), x.h("dd", { text: value })]);

        if (note) items.push(x.h("dd", { text: note }));
        $("measured").replaceChildren(...items);
        $("measureUnscaled").hidden = scaled || lines.length === 0;
    }

    /* The measure of the picked points, asked to the server */
    async function measure() {
        if (!state.current || state.points.length < 2) {
            showFigures([], true);
            return;
        }

        const answer = await post("/api/measure", { points: state.points, height: state.points.length >= 3 ? state.height : null });

        showFigures(answer.lines, answer.scaled);
    }

    async function whole() {
        const answer = await api(query("/api/measure"));

        showFigures(answer.lines, answer.scaled, answer.open ? x.i18n.t("measure.open") : "");
    }

    function measuring(on) {
        state.measuring = on;
        state.heightNext = false;
        $("measuring").setAttribute("aria-pressed", String(on));
        $("heightNext").setAttribute("aria-pressed", "false");
        clearPoints();
    }

    async function undo() {
        if (!state.measuring) return;
        if (state.height) state.height = null;
        else state.points.pop();
        drawScale();
        await measure();
    }

    /* The picked points and what was computed from them: the model is about to change */
    function forget() {
        state.points = [];
        state.segments = [];
        state.height = null;
        /* A comparison is of the model as it was */
        state.comparison = null;
        state.shown = null;
        showFigures([], true);
    }

    function clearPoints() {
        forget();
        if (state.current) drawScale();
    }

    function addSegment() {
        const length = Number($("length").value);

        if (state.points.length !== 2 || !(length > 0)) {
            x.toast(x.i18n.t("segment.need"), "warn");
            return;
        }
        state.segments.push({ a: state.points[0], b: state.points[1], length: length * UNITS[$("lengthUnit").value], shown: `${length} ${$("lengthUnit").value}` });
        state.points = [];
        $("length").value = "";
        drawScale();
    }

    async function applyScale() {
        const body = {
            distance: () => ({ segments: state.segments.map(({ a, b, length }) => ({ a, b, length })) }),
            reference: () => ({ reference: $("object").value, corners: state.points }),
            marker: () => ({ marker: Number($("side").value) }),
        }[state.method]();

        const answer = await post("/api/scale", body);

        forget();
        // Markers on a built model are read by a task: followed like the others
        if (answer.kind) {
            state.build = answer;
            await app.follow();
            return;
        }
        state.current = answer;
        x.toast(x.i18n.t("scale.done"), "ok");
        app.drawProject();
        await app.loadModel(false);
        app.drawProject();
    }

    function picked(point) {
        if (!state.current) return;
        if (state.measuring) {
            if (state.heightNext && state.points.length >= 3) state.height = point;
            else state.points.push(point);
            state.heightNext = false;
            $("heightNext").setAttribute("aria-pressed", "false");
            drawScale();
            measure().catch(failed);
            return;
        }
        if (state.method === "marker") return;

        const most = state.method === "reference" ? 4 : 2;

        if (state.points.length >= most) state.points = [];
        state.points.push(point);
        drawScale();
    }

    function methods() {
        const choices = ["distance", "reference", "marker"].map(id => ({ id, label: x.i18n.t(`method.${id}`) }));

        $("methods").replaceChildren(x.segmented(choices, state.method, method => {
            state.method = method;
            measuring(false);
        }, x.i18n.t("scale")));
    }

    Object.assign(app, { drawScale, measure, whole, measuring, undo, forget, clearPoints, addSegment, applyScale, picked, methods });
})(window.x, window.xmesh);
