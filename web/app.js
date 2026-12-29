/* The page of the viewer: its texts and what its buttons do; the parts are in js/ */
"use strict";

(function (x, xmesh) {
    x.i18n.register({
        "projects": { en: "Projects", fr: "Projets" },
        "empty": { en: "Choose a project.", fr: "Choisissez un projet." },
        "empty.none": { en: "No project yet: create one with « xmesh new <name> ».", fr: "Aucun projet : créez-en un avec « xmesh new <nom> »." },
        "photos.one": { en: "{n} photo", fr: "{n} photo" },
        "photos.other": { en: "{n} photos", fr: "{n} photos" },
        "model.none": { en: "not built", fr: "pas reconstruit" },
        "next.photos": { en: "No photo yet. Send them from the phone (page “Send”), or on this computer: xmesh import <project> <folder>", fr: "Pas encore de photo. Envoyez-les depuis le téléphone (page « Envoyer »), ou sur cet ordinateur : xmesh import <projet> <dossier>" },
        "next.build": { en: "Press “Build the model”: the model is then shown here, to be measured and exported.", fr: "Appuyez sur « Reconstruire le modèle » : le modèle s'affiche alors ici, à mesurer et à exporter." },
        "search": { en: "Search", fr: "Rechercher" },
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
        "server.lost": { en: "xmesh does not answer. Trying again…", fr: "xmesh ne répond pas. Nouvel essai…" },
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
        "hint.reference": { en: "Click the 4 corners of the object, in order around it, where the two edges would meet.", fr: "Cliquez les 4 coins de l'objet, en en faisant le tour, là où les deux bords se rejoindraient." },
        "hint.marker": { en: "For the printed markers seen on the photos.", fr: "Pour les marqueurs imprimés visibles sur les photos." },
        "length": { en: "Length", fr: "Longueur" },
        "unit": { en: "Unit", fr: "Unité" },
        "unit.default": { en: "Of the format", fr: "Celle du format" },
        "segment.add": { en: "Add the measure", fr: "Ajouter la mesure" },
        "segment.need": { en: "Two points and a length above 0 are needed.", fr: "Il faut deux points et une longueur supérieure à 0." },
        "object": { en: "Object", fr: "Objet" },
        "object.card": { en: "Bank card", fr: "Carte bancaire" },
        "marker.side": { en: "Side of the marker (mm)", fr: "Côté du marqueur (mm)" },
        "marker.missing": { en: "The server cannot read markers (no OpenCV)", fr: "Le serveur ne lit pas les marqueurs (sans OpenCV)" },
        "scale.apply": { en: "Apply the scale", fr: "Appliquer l'échelle" },
        "scale.clear": { en: "Clear the points", fr: "Effacer les points" },
        "scale.done": { en: "Scale applied", fr: "Échelle appliquée" },
        "marker.done": { en: "Scale applied", fr: "Échelle appliquée" },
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
        "compare.size": { en: "Size", fr: "Taille" },
        "compare.value": { en: "{within} % within tolerance, median {median}, 95 % under {high}, largest {largest}", fr: "{within} % dans la tolérance, médiane {median}, 95 % sous {high}, au plus {largest}" },
        "plan": { en: "Floor plan", fr: "Plan" },
        "plan.cut": { en: "Height of the cut above the floor (m, empty: automatic)", fr: "Hauteur de coupe au-dessus du sol (m, vide : automatique)" },
        "task.failed": { en: "Failed: {error}", fr: "Échec : {error}" },
        "task.cancelled": { en: "Cancelled, the model is unchanged.", fr: "Annulé, le modèle est inchangé." },
        "edited": { en: "edited", fr: "modifié" },
    });

    const app = xmesh.app;
    const { state, $, api, failed } = app;

    function switches() {
        $("switches").replaceChildren(x.languageSwitch(), x.themeSwitch());
    }

    async function start() {
        app.view = xmesh.createView($("scene"), $("marks"), app.picked);
        if (!app.view) x.toast(x.i18n.t("view.none"), "danger", 10000);

        x.i18n.apply();
        switches();
        app.methods();
        app.steps();
        x.i18n.onChange(() => {
            switches();
            app.methods();
            app.steps();
            app.drawList();
            app.drawProject();
        });
        x.theme.onChange(() => app.view && app.view.redraw());

        $("build").addEventListener("click", () => app.build().catch(failed));
        $("cancel").addEventListener("click", () => api("/api/cancel?name=", { method: "POST" }).catch(failed));
        $("train").addEventListener("click", () => app.train().catch(failed));
        $("cloud").addEventListener("click", () => app.toggleCloud().catch(failed));
        $("fit").addEventListener("click", () => app.view && app.view.fit());
        $("keep").addEventListener("click", app.addSegment);
        $("apply").addEventListener("click", () => app.applyScale().catch(failed));
        $("clear").addEventListener("click", app.clearPoints);
        $("measuring").addEventListener("click", () => app.measuring(!state.measuring));
        $("heightNext").addEventListener("click", () => {
            if (!state.measuring) return;
            state.heightNext = !state.heightNext;
            $("heightNext").setAttribute("aria-pressed", String(state.heightNext));
        });
        $("undo").addEventListener("click", () => app.undo().catch(failed));
        $("whole").addEventListener("click", () => app.whole().catch(failed));
        $("clean").addEventListener("click", () => app.clean().catch(failed));
        $("merge").addEventListener("click", () => app.merge().catch(failed));
        $("compare").addEventListener("click", () => app.compare().catch(failed));
        $("showChanged").addEventListener("click", () => app.toggleDifferences("changed").catch(failed));
        $("showMissing").addEventListener("click", () => app.toggleDifferences("missing").catch(failed));
        $("cut").addEventListener("input", () => state.current && app.drawPlan());
        $("revert").addEventListener("click", () => app.revert().catch(failed));
        $("side").addEventListener("input", () => state.current && app.drawScale());
        for (const id of ["format", "exportUnit"]) $(id).addEventListener("change", () => state.current && app.drawProject());
        window.addEventListener("hashchange", () => app.open(decodeURIComponent(window.location.hash.slice(1))).catch(failed));

        state.projects = await api("/api/projects");
        await app.follow();
        await app.open(decodeURIComponent(window.location.hash.slice(1)));
    }

    document.addEventListener("DOMContentLoaded", () => start().catch(failed));
})(window.x, window.xmesh);
