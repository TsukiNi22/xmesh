/* The page of a compute node: pairing by code, sending captures, fetching the models */
"use strict";

window.xmesh = window.xmesh || {};

(function (x, xmesh) {
    x.i18n.register({
        "view.label": { en: "3D view of the model", fr: "Vue 3D du modèle" },
        "view.fit": { en: "Fit", fr: "Recadrer" },
        "view.none": { en: "This browser has no WebGL 2: no 3D view.", fr: "Ce navigateur n'a pas WebGL 2 : pas de vue 3D." },
        "phone": { en: "This phone", fr: "Ce téléphone" },
        "phone.scan": { en: "Scan", fr: "Scanner" },
        "phone.none": { en: "No capture on this phone yet.", fr: "Aucune capture sur ce téléphone." },
        "send": { en: "Send a capture file", fr: "Envoyer un fichier de capture" },
        "file": { en: "Capture file (.xcap)", fr: "Fichier de capture (.xcap)" },
        "upload": { en: "Send", fr: "Envoyer" },
        "delete": { en: "Delete", fr: "Supprimer" },
        "delete.ask": { en: "{name} is removed from this phone.", fr: "{name} est supprimée de ce téléphone." },
        "saved": { en: "{name} is in the downloads of the phone.", fr: "{name} est dans les téléchargements du téléphone." },
        "upload.none": { en: "Choose a .xcap file first.", fr: "Choisissez d'abord un fichier .xcap." },
        "upload.progress": { en: "Sending {name}: {percent} %", fr: "Envoi de {name} : {percent} %" },
        "upload.done": { en: "{name} is in the queue.", fr: "{name} est dans la file." },
        "jobs": { en: "Models", fr: "Modèles" },
        "jobs.none": { en: "No model yet.", fr: "Aucun modèle pour l'instant." },
        "state.waiting": { en: "waiting", fr: "en attente" },
        "state.running": { en: "being built", fr: "en reconstruction" },
        "state.done": { en: "ready", fr: "prêt" },
        "state.failed": { en: "failed", fr: "échec" },
        "state.cancelled": { en: "cancelled", fr: "annulé" },
        "show": { en: "Show", fr: "Afficher" },
        "save": { en: "Download", fr: "Télécharger" },
        "log": { en: "Log", fr: "Journal" },
        "stop": { en: "Cancel", fr: "Annuler" },
        "stop.ask": { en: "The work done on this model stops.", fr: "Le travail fait sur ce modèle s'arrête." },
        "wait": { en: "Confirm on the PC: answer y in the terminal of xmesh serve.", fr: "Confirmez sur le PC : répondez y dans le terminal de xmesh serve." },
        "connecting": { en: "Connecting…", fr: "Connexion…" },
        "lost": { en: "The connection was closed.", fr: "La connexion a été fermée." },
        "expired": { en: "Type the pairing code again.", fr: "Saisissez à nouveau le code d'appairage." },
        "download.cut": { en: "The file did not arrive whole.", fr: "Le fichier n'est pas arrivé en entier." },
    });

    const $ = id => document.getElementById(id);
    const native = window.xmeshNative || null; // the Android application
    const state = { token: "", jobs: [], polling: null };
    let view = null;

    const failed = error => x.toast(error.message, "danger", 6000);
    const status = text => {
        $("status").textContent = text;
    };

    function system() {
        const agent = navigator.userAgent;

        for (const name of ["Android", "iPhone", "iPad", "Windows", "Mac", "Linux"]) {
            if (agent.includes(name)) return name;
        }
        return "Web";
    }

    function nonce() {
        return Array.from(crypto.getRandomValues(new Uint8Array(32)), byte => byte.toString(16).padStart(2, "0")).join("");
    }

    /* hello, challenge, auth, welcome on the websocket of the node: resolves once the token is given */
    function connect(code) {
        return new Promise((resolve, reject) => {
            const socket = new WebSocket(`wss://${window.location.host}/link`);
            let settled = false;
            const end = error => {
                if (settled) return;
                settled = true;
                socket.close();
                if (error) reject(error);
                else resolve();
            };

            status(x.i18n.t("connecting"));
            socket.onopen = () => socket.send(JSON.stringify({
                t: "hello",
                device: x.store.get("xmesh.device", ""),
                name: native ? native.name() : `${system()} browser`,
                kind: "web",
                os: system(),
                nonce: nonce(),
            }));
            socket.onmessage = event => {
                const message = JSON.parse(event.data);

                if (message.t === "challenge") {
                    $("host").textContent = message.host || "";
                    socket.send(JSON.stringify({ t: "auth", method: "code", code, remember: false }));
                } else if (message.t === "wait") status(x.i18n.t("wait"));
                else if (message.t === "welcome") {
                    state.token = message.token;
                    if (message.device && message.device.id) x.store.set("xmesh.device", message.device.id);
                    end();
                } else if (message.t === "error") end(new Error(message.message));
            };
            socket.onclose = () => end(new Error(x.i18n.t("lost")));
        });
    }

    function pair() {
        state.token = "";
        clearTimeout(state.polling);
        $("work").hidden = true;
        $("pair").replaceChildren(x.pairEntry(async code => {
            try {
                await connect(code);
            } finally {
                status("");
            }
            await enter();
        }));
    }

    /* A request with the token. An expired token brings back to the code */
    async function api(path, options = {}) {
        const headers = Object.assign({ Authorization: `Bearer ${state.token}` }, options.headers);
        const response = await fetch(path, Object.assign({}, options, { headers }));

        if (response.status === 401) {
            pair();
            throw new Error(x.i18n.t("expired"));
        }
        if (!response.ok) {
            const body = await response.json().catch(() => null);

            throw new Error(body && body.error ? body.error : `HTTP ${response.status}`);
        }
        return response;
    }

    const json = async (path, options) => (await api(path, options)).json();

    /* A file of the node comes in pieces: asked until its announced size is there */
    async function fetchFile(path) {
        const pieces = [];
        let offset = 0;
        let size = 0;

        do {
            const response = await api(`${path}?offset=${offset}`);
            const piece = await response.arrayBuffer();

            if (!pieces.length) size = Number(response.headers.get("X-File-Size"));
            if (!piece.byteLength && offset < size) throw new Error(x.i18n.t("download.cut"));
            pieces.push(piece);
            offset += piece.byteLength;
        } while (offset < size);
        return new Blob(pieces);
    }

    async function send(file) {
        const started = await json("/api/upload", { method: "POST", body: JSON.stringify({ name: file.name, size: file.size }) });
        let offset = started.offset;

        while (offset < file.size) {
            status(x.i18n.t("upload.progress", { name: file.name, percent: Math.floor(offset * 100 / file.size) }));

            const answer = await json(`/api/upload/${started.id}?offset=${offset}`, { method: "POST", body: file.slice(offset, offset + started.chunk) });

            offset = answer.offset;
        }
        await json(`/api/finish/${started.id}`, { method: "POST" });
        status(x.i18n.t("upload.done", { name: file.name }));
        await refresh();
    }

    async function upload() {
        const file = $("file").files[0];

        if (!file) {
            x.toast(x.i18n.t("upload.none"), "warn");
            return;
        }
        $("upload").disabled = true;
        try {
            await send(file);
            $("file").value = "";
        } finally {
            $("upload").disabled = false;
        }
    }

    async function show(job) {
        if (!view) view = xmesh.createView($("scene"), $("marks"), () => {});
        if (!view) {
            x.toast(x.i18n.t("view.none"), "danger", 10000);
            return;
        }

        const model = await xmesh.parseGlb(await (await fetchFile(`/api/result/${job.id}`)).arrayBuffer());

        $("model").hidden = false;
        view.load(model);
        $("model").scrollIntoView();
    }

    /* A link cannot carry the token: the file is fetched, then given to the browser */
    async function save(path, name) {
        if (native) {
            native.save(path, name, state.token);
            return;
        }

        const url = URL.createObjectURL(await fetchFile(path));

        x.h("a", { href: url, download: name }).click();
        setTimeout(() => URL.revokeObjectURL(url), 10000);
    }

    async function cancel(job) {
        if (!await x.confirm({ title: x.i18n.t("stop"), text: x.i18n.t("stop.ask"), danger: true })) return;
        await json(`/api/cancel/${job.id}`, { method: "POST" });
        await refresh();
    }

    function row(job) {
        const running = job.state === "waiting" || job.state === "running";
        const percent = job.total ? ` ${Math.floor(job.done * 100 / job.total)} %` : "";
        const facts = [x.i18n.t(`state.${job.state}`), job.state === "running" ? `${job.step}${percent}` : "", job.error];
        const button = (label, action, kind) => x.button(x.i18n.t(label), { kind, onclick: () => action().catch(failed) });

        return x.h("li", {},
            x.h("strong", { text: job.project || job.name }),
            x.h("span", { class: "muted", text: facts.filter(Boolean).join(" · ") }),
            x.h("span", { class: "spacer" }),
            job.state === "done" && button("show", () => show(job), "primary"),
            job.state === "done" && button("save", () => save(`/api/result/${job.id}`, `${job.project || job.id}.glb`)),
            (job.state === "done" || job.state === "failed") && button("log", () => save(`/api/log/${job.id}`, `${job.project || job.id}.log`), "ghost"),
            running && button("stop", () => cancel(job), "danger"));
    }

    function drawJobs() {
        const empty = () => x.h("li", { class: "muted", text: x.i18n.t("jobs.none") });

        $("jobs").replaceChildren(...(state.jobs.length ? state.jobs.map(row) : [empty()]));
    }

    async function refresh() {
        clearTimeout(state.polling);
        state.jobs = (await json("/api/jobs")).jobs;
        drawJobs();
        state.polling = setTimeout(() => refresh().catch(failed), 3000);
    }

    async function removeCapture(name) {
        if (!await x.confirm({ title: x.i18n.t("delete"), text: x.i18n.t("delete.ask", { name }), danger: true })) return;
        native.remove(name);
        drawCaptures();
    }

    /* The captures made by the Android application, sent by it (it keeps them when the page goes away) */
    function drawCaptures() {
        if (!native) return;

        const captures = JSON.parse(native.captures());
        const line = capture => x.h("li", {},
            x.h("strong", { text: capture.name }),
            x.h("span", { class: "muted", text: `${(capture.size / 1048576).toFixed(1)} MB` }),
            x.h("span", { class: "spacer" }),
            x.button(x.i18n.t("upload"), { kind: "primary", onclick: () => native.send(capture.name, state.token) }),
            x.button(x.i18n.t("delete"), { kind: "danger", onclick: () => removeCapture(capture.name).catch(failed) }));

        $("captures").replaceChildren(...(captures.length ? captures.map(line) : [x.h("li", { class: "muted", text: x.i18n.t("phone.none") })]));
    }

    async function enter() {
        $("pair").replaceChildren();
        $("work").hidden = false;
        $("phone").hidden = !native;
        drawCaptures();
        await refresh();
    }

    /* Called by the Android application */
    xmesh.nativeProgress = (name, percent) => status(x.i18n.t("upload.progress", { name, percent }));
    xmesh.nativeSent = name => {
        status(x.i18n.t("upload.done", { name }));
        refresh().catch(failed);
    };
    xmesh.nativeFailed = message => {
        status("");
        failed(new Error(message));
    };
    xmesh.nativeSaved = name => x.toast(x.i18n.t("saved", { name }), "ok");

    function switches() {
        $("switches").replaceChildren(x.languageSwitch(), x.themeSwitch());
    }

    /* The code of a scanned link */
    function scanned(code) {
        connect(code).then(enter).catch(failed).finally(() => status(""));
    }

    function start() {
        x.i18n.apply();
        switches();
        x.i18n.onChange(() => {
            switches();
            drawJobs();
            drawCaptures();
        });
        x.theme.onChange(() => view && view.redraw());
        /* Back from the capture screen of the application */
        document.addEventListener("visibilitychange", () => {
            if (!document.hidden && state.token) drawCaptures();
        });
        $("upload").addEventListener("click", () => upload().catch(failed));
        $("fit").addEventListener("click", () => view && view.fit());
        $("scan").addEventListener("click", () => native && native.capture());
        pair();
        /* Given by the Android application once the page is loaded, never in the URL */
        if (window.xPairingCode) scanned(window.xPairingCode);
        else window.addEventListener("x-pairing-code", event => scanned(event.detail), { once: true });
    }

    document.addEventListener("DOMContentLoaded", start);
})(window.x, window.xmesh);
