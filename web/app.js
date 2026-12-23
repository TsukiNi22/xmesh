/* The page of the viewer: projects, model, scale, export and build */
"use strict";

(function (x, xmesh) {
    x.i18n.register({
        "projects": { en: "Projects", fr: "Projets" },
        "empty": { en: "Choose a project.", fr: "Choisissez un projet." },
        "empty.none": { en: "No project yet: create one with « xmesh new <name> ».", fr: "Aucun projet : créez-en un avec « xmesh new <nom> »." },
        "photos.one": { en: "{n} photo", fr: "{n} photo" },
        "photos.other": { en: "{n} photos", fr: "{n} photos" },
        "model.none": { en: "not built", fr: "pas reconstruit" },
        "unscaled": { en: "unscaled", fr: "sans échelle" },
        "unscaled.warn": { en: "Unscaled: the sizes of this file mean nothing.", fr: "Sans échelle : les tailles de ce fichier ne veulent rien dire." },
        "scaled.distance": { en: "scaled by measured distances", fr: "à l'échelle par distances mesurées" },
        "scaled.reference": { en: "scaled by a reference object", fr: "à l'échelle par un objet de référence" },
        "scaled.marker": { en: "scaled by printed markers", fr: "à l'échelle par marqueurs imprimés" },
        "scaled.poses": { en: "scaled by the positions of the phone", fr: "à l'échelle par les positions du téléphone" },
        "gap": { en: "worst gap {mm} mm", fr: "écart maximal {mm} mm" },
        "view.label": { en: "3D view of the model", fr: "Vue 3D du modèle" },
        "view.fit": { en: "Fit", fr: "Recadrer" },
        "view.help": { en: "Drag turns, shift + drag moves, wheel zooms; keys: arrows, + -, f. A click picks a point.", fr: "Glisser tourne, maj + glisser déplace, la molette zoome ; touches : flèches, + -, f. Un clic choisit un point." },
        "view.none": { en: "This browser has no WebGL 2: no 3D view.", fr: "Ce navigateur n'a pas WebGL 2 : pas de vue 3D." },
        "build": { en: "Build the model", fr: "Reconstruire le modèle" },
        "build.again": { en: "Build again", fr: "Reconstruire à nouveau" },
        "build.cancel": { en: "Cancel", fr: "Annuler" },
        "build.confirm": { en: "The current model is replaced.", fr: "Le modèle actuel est remplacé." },
        "build.other": { en: "Another project is being built: {name}", fr: "Un autre projet est en reconstruction : {name}" },
        "build.done": { en: "Model built", fr: "Modèle reconstruit" },
        "build.failed": { en: "Build failed: {error}", fr: "Échec de la reconstruction : {error}" },
        "build.cancelled": { en: "Build cancelled: the next one goes on from the last finished step.", fr: "Reconstruction annulée : la suivante reprend à la dernière étape finie." },
        "splats.train": { en: "Train splats", fr: "Entraîner les splats" },
        "splats.show": { en: "Show splat points", fr: "Voir les points des splats" },
        "splats.done": { en: "Splats trained", fr: "Splats entraînés" },
        "format.splat": { en: "Splats (.splat)", fr: "Splats (.splat)" },
        "format.splat.ply": { en: "Splats (.ply)", fr: "Splats (.ply)" },
        "scale": { en: "Scale", fr: "Échelle" },
        "method.distance": { en: "Distance", fr: "Distance" },
        "method.reference": { en: "Object", fr: "Objet" },
        "method.marker": { en: "Marker", fr: "Marqueur" },
        "hint.distance": { en: "Click two points, type the real length, add the measure. Several measures check each other.", fr: "Cliquez deux points, saisissez la longueur réelle, ajoutez la mesure. Plusieurs mesures se vérifient." },
        "hint.reference": { en: "Click the 4 corners of the object, in order around it.", fr: "Cliquez les 4 coins de l'objet, en en faisant le tour." },
        "hint.marker": { en: "For the printed markers seen on the photos.", fr: "Pour les marqueurs imprimés visibles sur les photos." },
        "length": { en: "Length", fr: "Longueur" },
        "unit": { en: "Unit", fr: "Unité" },
        "unit.default": { en: "Of the format", fr: "Celle du format" },
        "segment.add": { en: "Add the measure", fr: "Ajouter la mesure" },
        "segment.need": { en: "Two points and a length above 0 are needed.", fr: "Il faut deux points et une longueur supérieure à 0." },
        "object": { en: "Object", fr: "Objet" },
        "object.card": { en: "Bank card", fr: "Carte bancaire" },
        "marker.side": { en: "Side of the marker (mm)", fr: "Côté du marqueur (mm)" },
        "scale.apply": { en: "Apply the scale", fr: "Appliquer l'échelle" },
        "scale.clear": { en: "Clear the points", fr: "Effacer les points" },
        "scale.done": { en: "Scale applied", fr: "Échelle appliquée" },
        "measure": { en: "Measure", fr: "Mesurer" },
        "measure.hint": { en: "Click points of the model, in order around the surface: length, perimeter and area. One more point above it gives a height and a volume. Not a surveying tool: check what matters with a tape.", fr: "Cliquez des points du modèle, en faisant le tour de la surface : longueur, périmètre et aire. Un point de plus au-dessus donne une hauteur et un volume. Ce n'est pas un instrument de métrologie : vérifiez au mètre ce qui compte." },
        "measure.start": { en: "Measure points", fr: "Mesurer des points" },
        "measure.height.pick": { en: "Next point is the height", fr: "Le prochain point est la hauteur" },
        "measure.undo": { en: "Remove the last point", fr: "Retirer le dernier point" },
        "measure.whole": { en: "Whole model", fr: "Modèle entier" },
        "measure.open": { en: "Open model: no volume (\"Solid for printing\" closes it)", fr: "Modèle ouvert : pas de volume (« Solide imprimable » le ferme)" },
        "figure.length": { en: "Length", fr: "Longueur" },
        "figure.perimeter": { en: "Perimeter", fr: "Périmètre" },
        "figure.area": { en: "Area", fr: "Aire" },
        "figure.height": { en: "Height", fr: "Hauteur" },
        "figure.volume": { en: "Volume", fr: "Volume" },
        "figure.surface": { en: "Surface of the model", fr: "Surface du modèle" },
        "export": { en: "Export", fr: "Exporter" },
        "format": { en: "Format", fr: "Format" },
        "download": { en: "Download", fr: "Télécharger" },
        "clean": { en: "Clean up", fr: "Nettoyage" },
        "clean.crop": { en: "Keep the box around the picked points", fr: "Garder la boîte autour des points choisis" },
        "clean.floor": { en: "Remove the floor", fr: "Retirer le sol" },
        "clean.pieces": { en: "Remove small loose pieces", fr: "Retirer les petits morceaux isolés" },
        "clean.holes": { en: "Close the holes", fr: "Boucher les trous" },
        "clean.smooth": { en: "Smooth", fr: "Lisser" },
        "clean.solid": { en: "Solid for printing (no texture)", fr: "Solide imprimable (sans texture)" },
        "clean.faces": { en: "Most triangles (0 = all)", fr: "Triangles au plus (0 = tous)" },
        "clean.apply": { en: "Clean up", fr: "Nettoyer" },
        "clean.revert": { en: "Back to the built model", fr: "Revenir au modèle reconstruit" },
        "clean.need": { en: "Choose a step (the box needs 2 points).", fr: "Choisissez une étape (la boîte demande 2 points)." },
        "clean.done": { en: "Model cleaned", fr: "Modèle nettoyé" },
        "merge.other": { en: "Second pass", fr: "Deuxième passe" },
        "merge.apply": { en: "Merge it", fr: "Fusionner" },
        "merge.done": { en: "Passes merged", fr: "Passes fusionnées" },
        "compare": { en: "Compare two scans", fr: "Comparer deux scans" },
        "compare.hint": { en: "Green: unchanged within the tolerance. Red: differs. What only one scan saw counts as a difference.", fr: "Vert : inchangé à la tolérance près. Rouge : différent. Ce qu'un seul scan a vu compte comme une différence." },
        "compare.other": { en: "Second scan", fr: "Second scan" },
        "compare.tolerance": { en: "Tolerance (mm, empty: automatic)", fr: "Tolérance (mm, vide : automatique)" },
        "compare.apply": { en: "Compare", fr: "Comparer" },
        "compare.changed": { en: "Show what is new", fr: "Voir ce qui est nouveau" },
        "compare.missing": { en: "Show what is gone", fr: "Voir ce qui manque" },
        "compare.done": { en: "Scans compared", fr: "Scans comparés" },
        "compare.alignment": { en: "Alignment", fr: "Alignement" },
        "compare.alignment.value": { en: "gap {gap}, {share} % seen by both", fr: "écart {gap}, {share} % vus par les deux" },
        "compare.limit": { en: "Tolerance", fr: "Tolérance" },
        "compare.new": { en: "New or moved", fr: "Nouveau ou déplacé" },
        "compare.gone": { en: "Gone or unseen", fr: "Disparu ou non vu" },
        "compare.value": { en: "{within} % within tolerance, median {median}, 95 % under {high}, largest {largest}", fr: "{within} % dans la tolérance, médiane {median}, 95 % sous {high}, au plus {largest}" },
        "plan": { en: "Floor plan", fr: "Plan" },
        "plan.cut": { en: "Height of the cut above the floor (m, empty: automatic)", fr: "Hauteur de coupe au-dessus du sol (m, vide : automatique)" },
        "task.failed": { en: "Failed: {error}", fr: "Échec : {error}" },
        "task.cancelled": { en: "Cancelled, the model is unchanged.", fr: "Annulé, le modèle est inchangé." },
        "edited": { en: "edited", fr: "modifié" },
    });

    const UNITS = { mm: 0.001, cm: 0.01, m: 1 };
    const $ = id => document.getElementById(id);
    const state = { projects: [], current: null, method: "distance", points: [], segments: [], steps: {}, build: null, polling: null,
        measuring: false, heightNext: false, height: null, cloud: false,
        comparison: null, shown: null };
    let view = null;

    /* JSON of the server; an error answer is thrown with its text */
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

    function sizeText() {
        const size = view ? view.size() : [0, 0, 0];

        if (!size.some(Boolean)) return "";
        if (Math.max(...size) >= 2) return `${size.map(v => v.toFixed(2)).join(" × ")} m`;
        return `${size.map(v => (v * 100).toFixed(1)).join(" × ")} cm`;
    }

    function drawList() {
        const side = $("projects");

        side.replaceChildren(...state.projects.map(project => x.h("button", {
            type: "button",
            text: project.name,
            title: project.error,
            "aria-current": state.current && state.current.name === project.name ? "page" : null,
            disabled: Boolean(project.error),
            onclick: () => {
                window.location.hash = project.name;
            },
        })));
        $("empty").textContent = x.i18n.t(state.projects.length ? "empty" : "empty.none");
    }

    function drawMarks() {
        if (!view) return;

        const lines = state.segments.map(segment => ({ points: [segment.a, segment.b], label: `${segment.shown}` }));

        /* A measured area is shown closed */
        lines.push({ points: state.measuring && state.points.length >= 3 ? [...state.points, state.points[0]] : state.points });
        if (state.height) lines.push({ points: [state.height] });
        view.setMarks(lines, !state.measuring && state.method === "reference");
    }

    function drawScale() {
        for (const method of ["distance", "reference", "marker"]) $(method).hidden = state.method !== method;
        $("hint").textContent = x.i18n.t(`hint.${state.method}`);
        $("segments").replaceChildren(...(state.method === "distance" ? state.segments : []).map(segment => x.h("li", { text: segment.shown })));

        const ready = { distance: state.segments.length > 0, reference: state.points.length === 4, marker: Number($("side").value) > 0 };

        $("apply").disabled = !ready[state.method] || running() || (state.method !== "marker" && !state.current.built);
        drawMarks();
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

        $("unscaled").hidden = scaled || !project.built;
        $("download").setAttribute("aria-disabled", String(!project.built));
        $("download").href = query("/api/export", { format: $("format").value, unit: $("exportUnit").value });
        drawScale();
        drawClean();
        drawCompare();
        drawPlan();
    }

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
        await follow();
    }

    /* The figures and the coloured copies of the comparison that just ended */
    async function showComparison(other) {
        state.comparison = await api(query("/api/comparison", { other }));
        state.shown = "changed";
        drawProject();
        await loadModel(false);
        drawProject();
    }

    async function toggleDifferences(side) {
        state.shown = state.shown === side ? null : side;
        state.cloud = false;
        drawProject();
        await loadModel(true);
        drawProject();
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
        forget();
        await follow();
    }

    async function merge() {
        state.build = await api(query("/api/merge", { other: $("other").value }), { method: "POST", body: "" });
        await follow();
    }

    async function revert() {
        state.current = await post("/api/revert");
        forget();
        drawProject();
        await loadModel(false);
        drawProject();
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

    async function loadModel(keep) {
        const name = state.current.name;

        if (!view) return;
        if (!state.current.built) {
            view.load(null);
            return;
        }

        let more = state.cloud ? { splats: 1 } : {};

        if (state.shown) more = Object.assign({ compare: state.comparison.other }, state.shown === "missing" ? { missing: 1 } : {});

        const response = await fetch(query("/api/model", more));

        if (!response.ok) throw new Error(`HTTP ${response.status}`);

        const model = await xmesh.parseGlb(await response.arrayBuffer());

        /* Another project was chosen meanwhile */
        if (state.current && state.current.name === name) view.load(model, keep);
    }

    async function open(name) {
        state.current = state.projects.find(project => project.name === name && !project.error) || null;
        forget();
        state.cloud = false;
        drawList();
        if (state.current) state.current = await api(query("/api/project"));
        drawProject();
        if (!state.current) return;
        await loadModel(false);
        drawProject();
    }

    /* Follows the build of the server, whoever started it from this page */
    async function follow() {
        const before = running();

        clearTimeout(state.polling);
        state.build = await api("/api/build");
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
                if (state.build.kind === "compare" && state.build.state === "done" && other) await showComparison(other);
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

        state.current = await post("/api/scale", body);
        forget();
        x.toast(x.i18n.t("scale.done"), "ok");
        drawProject();
        await loadModel(false);
        drawProject();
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

    function switches() {
        $("switches").replaceChildren(x.languageSwitch(), x.themeSwitch());
    }

    async function start() {
        view = xmesh.createView($("scene"), $("marks"), picked);
        if (!view) x.toast(x.i18n.t("view.none"), "danger", 10000);

        x.i18n.apply();
        switches();
        methods();
        steps();
        x.i18n.onChange(() => {
            switches();
            methods();
            steps();
            drawList();
            drawProject();
        });
        x.theme.onChange(() => view && view.redraw());

        $("build").addEventListener("click", () => build().catch(failed));
        $("cancel").addEventListener("click", () => api("/api/cancel?name=", { method: "POST" }).catch(failed));
        $("train").addEventListener("click", () => train().catch(failed));
        $("cloud").addEventListener("click", () => toggleCloud().catch(failed));
        $("fit").addEventListener("click", () => view && view.fit());
        $("keep").addEventListener("click", addSegment);
        $("apply").addEventListener("click", () => applyScale().catch(failed));
        $("clear").addEventListener("click", clearPoints);
        $("measuring").addEventListener("click", () => measuring(!state.measuring));
        $("heightNext").addEventListener("click", () => {
            if (!state.measuring) return;
            state.heightNext = !state.heightNext;
            $("heightNext").setAttribute("aria-pressed", String(state.heightNext));
        });
        $("undo").addEventListener("click", () => undo().catch(failed));
        $("whole").addEventListener("click", () => whole().catch(failed));
        $("clean").addEventListener("click", () => clean().catch(failed));
        $("merge").addEventListener("click", () => merge().catch(failed));
        $("compare").addEventListener("click", () => compare().catch(failed));
        $("showChanged").addEventListener("click", () => toggleDifferences("changed").catch(failed));
        $("showMissing").addEventListener("click", () => toggleDifferences("missing").catch(failed));
        $("cut").addEventListener("input", () => state.current && drawPlan());
        $("revert").addEventListener("click", () => revert().catch(failed));
        $("side").addEventListener("input", () => state.current && drawScale());
        for (const id of ["format", "exportUnit"]) $(id).addEventListener("change", () => state.current && drawProject());
        window.addEventListener("hashchange", () => open(decodeURIComponent(window.location.hash.slice(1))).catch(failed));

        state.projects = await api("/api/projects");
        await follow();
        await open(decodeURIComponent(window.location.hash.slice(1)));
    }

    document.addEventListener("DOMContentLoaded", () => start().catch(failed));
})(window.x, window.xmesh);
