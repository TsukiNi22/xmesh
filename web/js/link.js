/* The page of a compute node: pairing by code, sending captures, fetching the models */
"use strict";

window.xmesh = window.xmesh || {};

(function (x, xmesh) {
    x.i18n.register({
        "view.label": { en: "3D view of the model", fr: "Vue 3D du modèle" },
        "view.fit": { en: "Fit", fr: "Recadrer" },
        "view.none": { en: "This browser has no WebGL 2: no 3D view.", fr: "Ce navigateur n'a pas WebGL 2 : pas de vue 3D." },
        "phone": { en: "This phone", fr: "Ce téléphone" },
        "phone.scan": { en: "New capture", fr: "Nouvelle capture" },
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
        "download.progress": { en: "Fetching the file: {percent} %", fr: "Récupération du fichier : {percent} %" },
        "download.again": { en: "Already being fetched.", fr: "Récupération déjà en cours." },
        "upload.failed": { en: "{name} was not sent: {reason}", fr: "{name} n'a pas été envoyé : {reason}" },
        "download.failed": { en: "{name} was not saved: {reason}", fr: "{name} n'a pas été enregistré : {reason}" },
        "upload.busy": { en: "A file is already being sent.", fr: "Un fichier est déjà en cours d'envoi." },
        "retry": { en: "Connection lost. Trying again in {seconds} s…", fr: "Connexion perdue. Nouvel essai dans {seconds} s…" },
        "offline": { en: "The computer does not answer. Trying again…", fr: "L'ordinateur ne répond pas. Nouvel essai…" },
        "jobs.loading": { en: "Loading…", fr: "Chargement…" },
    });

    const $ = id => document.getElementById(id);
    const native = window.xmeshNative || null; // the Android application
    const state = {
        token: "", jobs: [], loaded: false, polling: null, delay: 0, drawn: "",
        uploads: new Map(), sending: false, resume: false, fetching: new Set(), phone: new Set(),
    };
    const PATIENCE = 600000; // ms without one answer, then given up
    let view = null;

    const failed = error => x.toast(error.message, "danger", 6000);
    const status = (text, percent) => {
        $("status").textContent = text;
        $("progress").hidden = percent === undefined;
        if (percent !== undefined) $("progress").value = percent;
    };
    const retrying = seconds => {
        $("status").textContent = x.i18n.t("retry", { seconds });
    };

    /* A wait cut short when the network or the page comes back */
    function pause(delay) {
        return new Promise(resolve => {
            const end = () => {
                clearTimeout(timer);
                window.removeEventListener("online", end);
                document.removeEventListener("visibilitychange", seen);
                resolve();
            };
            const seen = () => {
                if (!document.hidden) end();
            };
            const timer = setTimeout(end, delay);

            window.addEventListener("online", end);
            document.addEventListener("visibilitychange", seen);
        });
    }

    /* The network or the computer, not a refusal: worth another try */
    const passing = error => error instanceof TypeError || error.name === "TimeoutError" || error.name === "AbortError"
        || [408, 429, 500, 502, 503, 504].includes(error.status);

    async function patient(action) {
        const end = Date.now() + PATIENCE;
        let delay = 1000;

        for (;;) {
            try {
                return await action();
            } catch (error) {
                if (!passing(error) || Date.now() > end) throw error;
                retrying(Math.round(delay / 1000));
                await pause(delay);
                delay = Math.min(delay * 2, 30000);
            }
        }
    }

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
            let timer = null;
            const end = error => {
                if (settled) return;
                settled = true;
                clearTimeout(timer);
                socket.close();
                if (error) reject(error);
                else resolve();
            };

            status(x.i18n.t("connecting"));
            /* 60 s for the yes on the computer, and the way there */
            timer = setTimeout(() => end(new Error(x.i18n.t("offline"))), 75000);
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
        /* Asked already: what is being typed stays */
        if ($("work").hidden && $("pair").firstChild) return;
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
    async function api(path, options = {}, limit = 20000) {
        const headers = Object.assign({ Authorization: `Bearer ${state.token}` }, options.headers);
        const signal = AbortSignal.timeout ? AbortSignal.timeout(limit) : undefined;
        const response = await fetch(path, Object.assign({ signal }, options, { headers }));

        if (response.ok) return response;

        const body = await response.json().catch(() => null);
        const expired = response.status === 401;

        if (expired) pair();

        const error = new Error(expired ? x.i18n.t("expired") : body && body.error ? body.error : `HTTP ${response.status}`);

        error.status = response.status;
        error.body = body;
        throw error;
    }

    const json = async (path, options, limit) => (await api(path, options, limit)).json();

    /* A file of the node comes in pieces: asked until its announced size is there */
    async function fetchFile(path) {
        const pieces = [];
        let offset = 0;
        let size = 0;

        do {
            const piece = await patient(async () => {
                const response = await api(`${path}?offset=${offset}`, {}, 120000);

                return { size: response.headers.get("X-File-Size"), data: await response.arrayBuffer() };
            });

            if (piece.size === null) throw new Error(x.i18n.t("download.cut"));
            if (!pieces.length) size = Number(piece.size);
            if (!piece.data.byteLength && offset < size) throw new Error(x.i18n.t("download.cut"));
            pieces.push(piece.data);
            offset += piece.data.byteLength;
            if (offset < size) status(x.i18n.t("download.progress", { percent: Math.floor(offset * 100 / size) }), offset * 100 / size);
        } while (offset < size);
        status("");
        return new Blob(pieces);
    }

    /* One fetch per file at once, its button greyed meanwhile */
    async function once(key, action) {
        if (state.fetching.has(key)) {
            x.toast(x.i18n.t("download.again"), "warn");
            return;
        }
        state.fetching.add(key);
        drawJobs();
        try {
            await action();
        } catch (error) {
            status("");
            throw error;
        } finally {
            state.fetching.delete(key);
            drawJobs();
        }
    }

    /* Goes on where it stopped: after a cut, a new code, or a second press on Send */
    async function send(file) {
        const key = [file.name, file.size, file.lastModified].join("\n");
        let restarted = false;

        for (;;) {
            try {
                let upload = state.uploads.get(key);

                if (!upload) {
                    upload = await patient(() => json("/api/upload", { method: "POST", body: JSON.stringify({ name: file.name, size: file.size }) }));
                    state.uploads.set(key, upload);
                }
                while (upload.offset < file.size) {
                    const percent = Math.floor(upload.offset * 100 / file.size);

                    status(x.i18n.t("upload.progress", { name: file.name, percent }), percent);
                    upload.offset = await patient(async () => {
                        try {
                            const piece = file.slice(upload.offset, upload.offset + upload.chunk);

                            return (await json(`/api/upload/${upload.id}?offset=${upload.offset}`, { method: "POST", body: piece }, 120000)).offset;
                        } catch (error) {
                            /* Arrived already, its answer lost */
                            if (error.status === 409 && error.body) return error.body.offset;
                            throw error;
                        }
                    });
                }
                status(x.i18n.t("upload.progress", { name: file.name, percent: 100 }), 100);
                await patient(() => json(`/api/finish/${upload.id}`, { method: "POST" }, 120000));
                state.uploads.delete(key);
                return;
            } catch (error) {
                /* The computer restarted or dropped it: once again from the start */
                if (error.message !== "unknown upload" || restarted) throw error;
                restarted = true;
                state.uploads.delete(key);
            }
        }
    }

    async function upload() {
        const file = $("file").files[0];

        if (state.sending) return;
        if (!file) {
            x.toast(x.i18n.t("upload.none"), "warn");
            return;
        }
        state.sending = true;
        $("upload").disabled = true;
        try {
            await send(file);
            $("file").value = "";
            status(x.i18n.t("upload.done", { name: file.name }));
            refresh().catch(failed);
        } catch (error) {
            /* The file stays chosen: Send again goes on where it stopped */
            state.resume = error.status === 401;
            status(x.i18n.t("upload.failed", { name: file.name, reason: error.message }));
            throw error;
        } finally {
            state.sending = false;
            $("upload").disabled = false;
        }
    }

    async function show(job) {
        if (!view) view = xmesh.createView($("scene"), $("marks"), () => {});
        if (!view) {
            x.toast(x.i18n.t("view.none"), "danger", 10000);
            return;
        }

        await once(`show ${job.id}`, async () => {
            const model = await xmesh.parseGlb(await (await fetchFile(`/api/result/${job.id}`)).arrayBuffer());

            $("model").hidden = false;
            view.load(model);
            $("model").scrollIntoView();
        });
    }

    /* A link cannot carry the token: the file is fetched, then given to the browser */
    async function save(path, name) {
        if (native) {
            native.save(path, name, state.token);
            return;
        }

        await once(path, async () => {
            const url = URL.createObjectURL(await fetchFile(path));

            x.h("a", { href: url, download: name }).click();
            setTimeout(() => URL.revokeObjectURL(url), 10000);
        });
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
        const button = (label, action, kind, key) => x.button(x.i18n.t(label),
            { kind, disabled: state.fetching.has(key), onclick: () => action().catch(failed) });

        return x.h("li", {},
            x.h("strong", { text: job.project || job.name }),
            x.h("span", { class: "muted", text: facts.filter(Boolean).join(" · ") }),
            x.h("span", { class: "spacer" }),
            job.state === "done" && button("show", () => show(job), "primary", `show ${job.id}`),
            job.state === "done" && button("save", () => save(`/api/result/${job.id}`, `${job.project || job.id}.glb`), "", `/api/result/${job.id}`),
            (job.state === "done" || job.state === "failed") && button("log", () => save(`/api/log/${job.id}`, `${job.project || job.id}.log`), "ghost", `/api/log/${job.id}`),
            running && button("stop", () => cancel(job), "danger"));
    }

    function drawJobs() {
        /* Drawn again only when it changes: a redraw takes the focus of the keyboard away */
        const key = JSON.stringify([state.loaded, state.jobs, [...state.fetching], x.i18n.lang()]);
        const empty = () => x.h("li", { class: "muted", text: x.i18n.t(state.loaded ? "jobs.none" : "jobs.loading") });

        if (key === state.drawn) return;
        state.drawn = key;
        $("jobs").replaceChildren(...(state.jobs.length ? state.jobs.map(row) : [empty()]));
    }

    /* Asked again and again, more slowly while the computer does not answer */
    async function refresh() {
        clearTimeout(state.polling);
        if (!state.token) return;
        try {
            state.jobs = (await json("/api/jobs")).jobs;
            state.loaded = true;
            state.delay = 0;
            drawJobs();
        } catch (error) {
            if (error.status === 401) throw error;
            state.delay = Math.min(state.delay ? state.delay * 2 : 1000, 30000);
            if (!passing(error)) failed(error);
        }
        $("offline").hidden = !state.delay;
        clearTimeout(state.polling);
        state.polling = setTimeout(() => refresh().catch(failed), state.delay || 3000);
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
            x.button(x.i18n.t("upload"), { kind: "primary", disabled: state.phone.has(capture.name), onclick: () => sendCapture(capture.name) }),
            x.button(x.i18n.t("delete"), { kind: "danger", disabled: state.phone.has(capture.name), onclick: () => removeCapture(capture.name).catch(failed) }));

        $("captures").replaceChildren(...(captures.length ? captures.map(line) : [x.h("li", { class: "muted", text: x.i18n.t("phone.none") })]));
    }

    /* Sent by the application, which keeps on when the page is left */
    function sendCapture(name) {
        if (state.phone.has(name)) return;
        state.phone.add(name);
        drawCaptures();
        native.send(name, state.token);
    }

    async function enter() {
        $("pair").replaceChildren();
        $("work").hidden = false;
        $("phone").hidden = !native;
        drawCaptures();
        state.drawn = "";
        drawJobs();
        await refresh();
        if (state.resume) {
            state.resume = false;
            upload().catch(failed);
        }
    }

    /* Called by the Android application */
    const settled = name => {
        state.phone.delete(name);
        drawCaptures();
    };

    xmesh.nativeProgress = (name, percent) => {
        state.phone.add(name);
        status(x.i18n.t("upload.progress", { name, percent }), percent);
    };
    xmesh.nativeWaiting = (name, seconds) => retrying(seconds);
    xmesh.nativeSent = name => {
        settled(name);
        status(x.i18n.t("upload.done", { name }));
        refresh().catch(failed);
    };
    xmesh.nativeFailed = (name, reason) => {
        settled(name);
        status(x.i18n.t("upload.failed", { name, reason }));
        failed(new Error(reason));
        refresh().catch(failed); /* a pairing which is over asks for a new one */
    };
    xmesh.nativeDownloading = percent => status(x.i18n.t("download.progress", { percent }), percent);
    xmesh.nativeSaved = name => {
        status("");
        x.toast(x.i18n.t("saved", { name }), "ok");
    };
    xmesh.nativeNotSaved = (name, reason) => {
        status(x.i18n.t("download.failed", { name, reason }));
        refresh().catch(failed);
    };
    xmesh.nativeError = reason => failed(new Error(reason));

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
        /* Back from the capture screen of the application, or from sleep */
        document.addEventListener("visibilitychange", () => {
            if (document.hidden || !state.token) return;
            drawCaptures();
            refresh().catch(failed);
        });
        window.addEventListener("online", () => refresh().catch(failed));
        /* A file under way would be lost with the page */
        window.addEventListener("beforeunload", event => {
            if (state.sending) event.preventDefault();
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
