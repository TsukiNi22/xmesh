/* Two scans compared, and the floor plan of one */
"use strict";

(function (x, xmesh) {
    const app = xmesh.app;
    const { state, $, api, query, running } = app;

    const lengthText = (value, scaled) => {
        if (!scaled) return value.toFixed(3);
        return value >= 1 ? `${value.toFixed(2)} m` : `${(value * 100).toFixed(1)} cm`;
    };

    function drawCompare() {
        const project = state.current;
        const others = state.projects.filter(other => other.built && other.name !== project.name);
        const chosen = $("against").value;
        const found = state.comparison;
        const items = [];

        $("comparing").hidden = !project.built || others.length === 0;
        $("against").replaceChildren(...others.map(other => x.h("option", { value: other.name, text: other.name })));
        if (others.some(other => other.name === chosen)) $("against").value = chosen;
        $("compare").disabled = Boolean(running());
        for (const [id, side] of [["showChanged", "changed"], ["showMissing", "missing"]]) {
            $(id).hidden = !found;
            $(id).setAttribute("aria-pressed", String(state.shown === side));
        }
        if (found) {
            const figures = side => {
                const values = Object.fromEntries(["median", "high", "largest"].map(key => [key, lengthText(side[key], found.scaled)]));

                return x.i18n.t("compare.value", Object.assign({ within: Math.round(side.within * 100) }, values));
            };
            const rows = [
                ["compare.alignment", x.i18n.t("compare.alignment.value", { gap: lengthText(found.rms, found.scaled), share: Math.round(found.overlap * 100) })],
                ["compare.limit", lengthText(found.tolerance, found.scaled)],
                ["compare.new", figures(found.changed)],
                ["compare.gone", figures(found.missing)],
            ];

            if (found.sizeText) rows.push(["compare.size", found.sizeText]);

            for (const [name, value] of rows) items.push(x.h("dt", { text: x.i18n.t(name) }), x.h("dd", { text: value }));
        }
        $("differences").replaceChildren(...items);
    }

    function drawPlan() {
        const cut = Number($("cut").value);

        $("planning").hidden = !state.current.built;
        for (const [id, format] of [["planSvg", "svg"], ["planPdf", "pdf"]])
            $(id).href = query("/api/plan", cut > 0 ? { format, cut } : { format });
    }

    async function compare() {
        const tolerance = Number($("tolerance").value);
        const more = { other: $("against").value };

        if (tolerance > 0) more.tolerance = tolerance / 1000;
        state.build = await api(query("/api/compare", more), { method: "POST", body: "" });
        await app.follow();
    }

    /* The figures and the coloured copies of the comparison that just ended */
    async function showComparison(other) {
        state.comparison = await api(query("/api/comparison", { other }));
        state.shown = "changed";
        app.drawProject();
        await app.loadModel(false);
        app.drawProject();
    }

    async function toggleDifferences(side) {
        state.shown = state.shown === side ? null : side;
        state.cloud = false;
        app.drawProject();
        await app.loadModel(true);
        app.drawProject();
    }

    Object.assign(app, { drawCompare, drawPlan, compare, showComparison, toggleDifferences });
})(window.x, window.xmesh);
