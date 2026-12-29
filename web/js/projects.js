/* The list of projects, the shown one and its build, followed until it ends */
"use strict";

(function (x, xmesh) {
    const app = xmesh.app;
    const { state, $, api, query, post, failed, running } = app;

    function sizeText() {
        const size = app.view ? app.view.size() : [0, 0, 0];

        if (!size.some(Boolean)) return "";
        if (Math.max(...size) >= 2) return `${size.map(v => v.toFixed(2)).join(" × ")} m`;
        return `${size.map(v => (v * 100).toFixed(1)).join(" × ")} cm`;
    }

    /* Shown when the projects are too many to be all in sight */
    let filter = null;

    function filterList() {
        const words = filter.value.trim().toLowerCase();

        for (const button of $("projects").querySelectorAll("button"))
            button.hidden = !button.textContent.toLowerCase().includes(words);
    }

    function drawList() {
        const side = $("projects");

        if (!filter) {
            filter = x.h("input", { type: "search", class: "input", oninput: filterList });
            side.append(filter);
        }
        filter.placeholder = x.i18n.t("search");
        filter.setAttribute("aria-label", x.i18n.t("search"));
        filter.hidden = state.projects.length <= 8;
        for (const button of side.querySelectorAll("button")) button.remove();
        side.append(...state.projects.map(project => x.h("button", {
            type: "button",
            text: project.name,
            title: project.error,
            "aria-current": state.current && state.current.name === project.name ? "page" : null,
            disabled: Boolean(project.error),
            onclick: () => {
                window.location.hash = project.name;
            },
        })));
        filterList();
        $("empty").textContent = x.i18n.t(state.projects.length ? "empty" : "empty.none");
    }

    function drawProject() {
        const project = state.current;

        $("empty").hidden = Boolean(project);
        $("project").hidden = !project;
        if (!project) return;

        const scaled = project.scale.source !== "unscaled";
        const facts = [x.i18n.tn("photos", project.photos)];

        if (!project.built) facts.push(x.i18n.t("model.none"));
        else {
            if (project.edited) facts.push(x.i18n.t("edited"));
            facts.push(scaled ? `${x.i18n.t(`scaled.${project.scale.source}`)}` : x.i18n.t("unscaled"));
            if (scaled && project.scale.measures > 1) facts.push(x.i18n.t("gap", { mm: (project.scale.residual * 1000).toFixed(1) }));
            if (scaled && !state.cloud && sizeText()) facts.push(sizeText());
        }
        $("name").textContent = project.name;
        $("facts").textContent = facts.join(" · ");

        const warnings = project.scale.warnings || [];

        $("warnings").hidden = warnings.length === 0;
        $("warnings").replaceChildren(...warnings.map(text => x.h("div", { text: `warning: ${text}` })));

        const mine = running() && state.build.project === project.name;

        $("build").textContent = x.i18n.t(project.built ? "build.again" : "build");
        $("build").disabled = Boolean(running());
        $("cancel").hidden = !mine;
        $("train").hidden = !project.built;
        $("train").disabled = Boolean(running());
        $("cloud").hidden = !project.splats;
        $("cloud").setAttribute("aria-pressed", String(state.cloud));
        for (const option of $("format").options)
            option.disabled = option.value.startsWith("splat") && !project.splats;
        if ($("format").selectedOptions[0].disabled) $("format").value = "glb";
        $("progress").textContent = "";
        if (mine) $("progress").textContent = `${state.build.step || ""} ${state.build.total ? `${state.build.done}/${state.build.total}` : ""}`;
        else if (running()) $("progress").textContent = x.i18n.t("build.other", { name: state.build.project });

        /* Without a model there is nothing to look at, measure or export: what to do next is said instead */
        $("next").hidden = project.built || mine;
        $("next").textContent = x.i18n.t(project.photos > 0 ? "next.build" : "next.photos");
        for (const id of ["viewer", "viewHelp", "measureCard", "exporting", "cleaning"]) $(id).hidden = !project.built;
        $("unscaled").hidden = scaled || !project.built;
        $("download").setAttribute("aria-disabled", String(!project.built));
        $("download").href = query("/api/export", { format: $("format").value, unit: $("exportUnit").value });
        app.drawScale();
        app.drawClean();
        app.drawCompare();
        app.drawPlan();
    }

    async function loadModel(keep) {
        const name = state.current.name;

        if (!app.view) return;
        if (!state.current.built) {
            app.view.load(null);
            return;
        }

        let more = state.cloud ? { splats: 1 } : {};

        if (state.shown) more = Object.assign({ compare: state.comparison.other }, state.shown === "missing" ? { missing: 1 } : {});

        const response = await fetch(query("/api/model", more));

        if (!response.ok) throw new Error(`HTTP ${response.status}`);

        const model = await xmesh.parseGlb(await response.arrayBuffer());

        /* Another project was chosen meanwhile */
        if (state.current && state.current.name === name) app.view.load(model, keep);
    }

    async function open(name) {
        state.current = state.projects.find(project => project.name === name && !project.error) || null;
        app.forget();
        state.cloud = false;
        drawList();
        if (state.current) {
            state.current = await api(query("/api/project"));
            state.markers = state.current.markers;
        }
        drawProject();
        if (!state.current) return;
        await loadModel(false);
        drawProject();
    }

    /* Follows the build of the server, whoever started it from this page */
    async function follow() {
        const before = running();

        clearTimeout(state.polling);
        try {
            state.build = await api("/api/build");
        } catch (error) {
            /* No answer while a build is followed: it goes on in xmesh, asked again more slowly */
            if (!before || !(error instanceof TypeError)) throw error;
            state.delay = Math.min(state.delay ? state.delay * 2 : 1000, 10000);
            $("progress").textContent = x.i18n.t("server.lost");
            state.polling = setTimeout(() => follow().catch(failed), state.delay);
            return;
        }
        state.delay = 0;
        if (running()) state.polling = setTimeout(() => follow().catch(failed), 1000);
        else if (before) {
            const built = state.build.kind === "build";

            if (state.build.state === "done") x.toast(x.i18n.t(`${state.build.kind}.done`), "ok");
            else if (state.build.state === "failed") x.toast(x.i18n.t(built ? "build.failed" : "task.failed", { error: state.build.error }), "danger", 10000);
            else x.toast(x.i18n.t(built ? "build.cancelled" : "task.cancelled"));
            state.projects = await api("/api/projects");
            if (state.current && state.current.name === state.build.project) {
                const other = $("against").value;

                await open(state.current.name);
                if (state.build.kind === "compare" && state.build.state === "done" && other) await app.showComparison(other);
            }
        }
        drawProject();
    }

    async function build() {
        if (state.current.built && !await x.confirm({ title: x.i18n.t("build.again"), text: x.i18n.t("build.confirm"), danger: true })) return;
        state.build = await post("/api/build");
        await follow();
    }

    async function train() {
        state.build = await post("/api/splats");
        await follow();
    }

    /* The centres of the splats in place of the mesh, and back */
    async function toggleCloud() {
        state.cloud = !state.cloud;
        state.shown = null;
        drawProject();
        await loadModel(true);
        drawProject();
    }

    Object.assign(app, { drawList, drawProject, loadModel, open, follow, build, train, toggleCloud });
})(window.x, window.xmesh);
