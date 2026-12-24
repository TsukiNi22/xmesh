/* Cleanup of the model: steps, second pass, back to the built one */
"use strict";

(function (x, xmesh) {
    const app = xmesh.app;
    const { state, $, api, query, post, running } = app;

    function drawClean() {
        const project = state.current;
        const others = state.projects.filter(other => other.built && other.name !== project.name);
        const chosen = $("other").value;

        $("clean").disabled = !project.built || Boolean(running());
        $("revert").hidden = !project.edited;
        $("revert").disabled = Boolean(running());
        $("passes").hidden = !project.built || others.length === 0;
        $("other").replaceChildren(...others.map(other => x.h("option", { value: other.name, text: other.name })));
        if (others.some(other => other.name === chosen)) $("other").value = chosen;
        $("merge").disabled = Boolean(running());
    }

    /* The check boxes of the cleanup, rebuilt when the language changes */
    function steps() {
        const fields = ["crop", "floor", "pieces", "holes", "smooth", "solid"].map(key => ({ key, type: "check", label: x.i18n.t(`clean.${key}`), value: state.steps[key] }));

        fields.push({ key: "faces", type: "number", min: 0, label: x.i18n.t("clean.faces"), value: state.steps.faces || 0 });
        $("steps").replaceChildren(x.form(fields, (key, value) => {
            state.steps[key] = value;
        }));
    }

    /* The box of the picked points, in the coordinates of the shown model */
    function box() {
        const axes = [0, 1, 2];

        return {
            low: axes.map(axis => Math.min(...state.points.map(point => point[axis]))),
            high: axes.map(axis => Math.max(...state.points.map(point => point[axis]))),
        };
    }

    async function clean() {
        const body = {};

        for (const [key, value] of Object.entries(state.steps)) {
            if (value && key !== "crop") body[key] = value;
        }
        if (state.steps.crop && state.points.length >= 2) body.crop = box();
        if (Object.keys(body).length === 0 || (state.steps.crop && !body.crop)) {
            x.toast(x.i18n.t("clean.need"), "warn");
            return;
        }
        state.build = await post("/api/clean", body);
        app.forget();
        await app.follow();
    }

    async function merge() {
        state.build = await api(query("/api/merge", { other: $("other").value }), { method: "POST", body: "" });
        await app.follow();
    }

    async function revert() {
        state.current = await post("/api/revert");
        app.forget();
        app.drawProject();
        await app.loadModel(false);
        app.drawProject();
    }

    Object.assign(app, { drawClean, steps, clean, merge, revert });
})(window.x, window.xmesh);
