// studio.js - "📷 Studio" of the robot page: live video drawn on a canvas, so it can be photographed,
// recorded and played with. The video stream (port 8080) allows other pages to
// read it (Access-Control-Allow-Origin: *), the snapshot port does not: photos
// and videos are taken from the stream. The camera chip settings (size,
// brightness, effect...) are the "📷 Camera" entities, set over REST like the
// page does; the fun filters run in the browser only.
(function () {
  const POST = (path) => fetch(path, { method: "POST", body: "" }).catch(() => {});
  const GET = (path) => fetch(path).then((r) => r.json()).catch(() => null);
  const enc = encodeURIComponent;
  const SIZES = ["160x120 (fast)", "240x176", "320x240 (normal)", "400x296", "480x320", "640x480", "800x600 (sharp, slow)"];
  const EFFECTS = ["None", "Negative", "Black & white", "Red", "Green", "Blue", "Sepia"];
  const WBS = ["Auto", "Sunny", "Cloudy", "Office", "Home"];
  const FILTERS = [["none", "🙂 Normal"], ["pixel", "👾 Pixel"], ["comic", "💥 Comic"], ["thermal", "🌡️ Thermal"],
    ["night", "🌙 Night vision"], ["kaleido", "🔮 Kaleido"], ["mirror", "🪞 Mirror"], ["edges", "✏️ Edges"],
    ["ascii", "🔤 ASCII"], ["ghost", "👻 Ghost"], ["motion", "🏃 Motion"], ["pop", "🎨 Pop art"]];

  const css = `
  #cs-btn{position:fixed;right:16px;bottom:136px;z-index:9998;padding:14px 18px;border:0;border-radius:28px;
    background:#00897b;color:#fff;font:600 16px system-ui;box-shadow:0 4px 14px #0005;cursor:pointer}
  #cs{position:fixed;inset:0;z-index:9999;background:#101418;color:#eee;display:none;overflow:auto;font:14px system-ui}
  #cs.on{display:block}
  #cs-top{display:flex;align-items:center;gap:10px;padding:10px 14px;position:sticky;top:0;background:#101418ee;z-index:2}
  #cs-top b{font-size:18px;flex:1}
  #cs-info{font:12px ui-monospace,monospace;opacity:.8}
  #cs-x{border:0;border-radius:10px;padding:8px 12px;background:#333;color:#eee;font:600 15px system-ui;cursor:pointer}
  #cs-main{display:flex;flex-wrap:wrap;gap:14px;padding:0 14px 14px;justify-content:center}
  #cs-view{position:relative;flex:1 1 480px;max-width:820px}
  #cs-cv{width:100%;background:#000;border-radius:12px;display:block;cursor:crosshair;image-rendering:auto}
  #cs-count{position:absolute;inset:0;display:flex;align-items:center;justify-content:center;font:800 120px system-ui;
    color:#fff;text-shadow:0 0 20px #000;pointer-events:none}
  #cs-rec{position:absolute;left:12px;top:10px;background:#c62828;color:#fff;border-radius:14px;padding:3px 10px;font:700 13px system-ui;display:none}
  #cs-msg{min-height:1.4em;margin:6px 2px;opacity:.9}
  #cs-side{flex:1 1 300px;max-width:420px;display:flex;flex-direction:column;gap:10px}
  .cs-card{background:#1c232b;border-radius:12px;padding:10px 12px}
  .cs-card h4{margin:0 0 8px;font-size:14px;opacity:.85}
  .cs-row{display:flex;flex-wrap:wrap;gap:6px;align-items:center}
  .cs-b{border:0;border-radius:18px;padding:8px 12px;background:#2d3943;color:#eee;font:600 13px system-ui;cursor:pointer}
  .cs-b:hover{background:#3a4955}
  .cs-b.on{background:#00897b}
  .cs-b.red{background:#c62828}
  .cs-b.big{font-size:15px;padding:10px 14px}
  .cs-l{display:grid;grid-template-columns:96px 1fr 30px;align-items:center;gap:6px;margin:3px 0}
  .cs-l input[type=range]{width:100%}
  .cs-l select,.cs-sel{background:#2d3943;color:#eee;border:0;border-radius:8px;padding:5px}
  #cs-gal{display:flex;gap:8px;flex-wrap:wrap}
  #cs-gal a{position:relative;display:block;width:96px;border-radius:8px;overflow:hidden;background:#000;color:#fff;
    text-decoration:none;font:600 11px system-ui}
  #cs-gal img,#cs-gal video{width:96px;height:72px;object-fit:cover;display:block}
  #cs-gal span{position:absolute;left:4px;bottom:3px;text-shadow:0 0 3px #000}
  #cs-sw{width:34px;height:34px;border-radius:8px;border:2px solid #fff;display:inline-block}
  #cs-tip{opacity:.7;font-size:12px;margin-top:4px}
  @media (max-width:640px){#cs-top{padding:8px 10px;flex-wrap:wrap}#cs-main{padding:0 8px 80px;gap:10px}
    #cs-count{font-size:80px}.cs-b{min-height:40px;padding:8px 12px}.cs-b.big{min-height:46px}
    .cs-l{grid-template-columns:86px 1fr 30px}.cs-l select,.cs-sel{min-height:38px;font-size:16px}
    #cs-x{min-height:40px}#cs-gal a,#cs-gal img,#cs-gal video{width:30vw}#cs-gal img,#cs-gal video{height:22.5vw}}`;

  function el(tag, attrs, parent, text) {
    const e = document.createElement(tag);
    for (const k in attrs || {}) e.setAttribute(k, attrs[k]);
    if (text != null) e.textContent = text;
    if (parent) parent.appendChild(e);
    return e;
  }
  function btn(parent, label, fn, cls) {
    const b = el("button", { class: "cs-b " + (cls || ""), type: "button" }, parent, label);
    b.addEventListener("click", fn);
    return b;
  }

  function build() {
    const st = document.createElement("style");
    st.textContent = css;
    document.head.appendChild(st);
    const open = el("button", { id: "cs-btn", type: "button" }, document.body, "📷 Studio");
    const root = el("div", { id: "cs" }, document.body);
    const top = el("div", { id: "cs-top" }, root);
    el("b", {}, top, "📷 Camera studio");
    const info = el("span", { id: "cs-info" }, top, "");
    const closeB = el("button", { id: "cs-x", type: "button" }, top, "✕ Close");
    const main = el("div", { id: "cs-main" }, root);
    const view = el("div", { id: "cs-view" }, main);
    const cv = el("canvas", { id: "cs-cv", width: 320, height: 240 }, view);
    const ctx = cv.getContext("2d", { willReadFrequently: true });
    const countEl = el("div", { id: "cs-count" }, view, "");
    const recEl = el("div", { id: "cs-rec" }, view, "⏺ 0:00");
    const msg = el("div", { id: "cs-msg" }, view, "Tap the picture to pick a colour 🎯");
    const side = el("div", { id: "cs-side" }, main);
    const img = new Image();
    img.crossOrigin = "anonymous";              // the stream allows it: the canvas stays readable

    // ---------- state
    let on = false, filter = "none", zoom = 1, hist = false, onion = false;
    let prev = null, ghost = null, lastSig = -1, frames = 0, fps = 0, fpsT = performance.now(), changed = false, dirty = false;
    const sgc = document.createElement("canvas"); sgc.width = 16; sgc.height = 12;
    const sg = sgc.getContext("2d", { willReadFrequently: true });
    let recorder = null, recStart = 0;
    const stop = [];                            // stop-motion / time-lapse frames (canvases)
    let play = null, lapse = null;
    const say = (t) => { msg.textContent = t; };

    // ---------- 1. capture
    const cap = el("div", { class: "cs-card" }, side);
    el("h4", {}, cap, "📸 Capture");
    const r1 = el("div", { class: "cs-row" }, cap);
    btn(r1, "📸 Photo", () => photo(false), "big");
    btn(r1, "🤳 3-2-1 + flash", () => photo(true), "big");
    const recB = btn(r1, "⏺ Video", () => (recorder ? stopRec() : startRec()), "big");
    const r1b = el("div", { class: "cs-row" }, cap);
    btn(r1b, "🎲 Surprise me", surprise);
    btn(r1b, "↺ Reset all", resetAll);
    // ---------- 2. stop-motion and time-lapse
    const sm = el("div", { class: "cs-card" }, side);
    el("h4", {}, sm, "🎞 Stop-motion & time-lapse");
    const r2 = el("div", { class: "cs-row" }, sm);
    btn(r2, "➕ Frame", () => addFrame(true));
    const onionB = btn(r2, "🧅 Onion skin", () => { onion = !onion; dirty = true; onionB.classList.toggle("on", onion); });
    const playB = btn(r2, "▶ Play", () => (play ? stopPlay() : startPlay()));
    btn(r2, "💾 Save video", saveFrames);
    btn(r2, "🗑", () => { stop.length = 0; stopPlay(); say("Frames cleared."); }, "red");
    const r2b = el("div", { class: "cs-row" }, sm);
    const lapseSel = el("select", { class: "cs-sel" }, r2b);
    [1, 2, 5, 10, 30].forEach((s) => el("option", { value: s }, lapseSel, "every " + s + " s"));
    lapseSel.value = "2";
    const lapseB = btn(r2b, "⏱ Time-lapse", () => (lapse ? stopLapse() : startLapse()));
    const fpsSel = el("select", { class: "cs-sel" }, r2b);
    [2, 4, 6, 8, 12].forEach((f) => el("option", { value: f }, fpsSel, f + " frames/s"));
    fpsSel.value = "6";
    const smInfo = el("div", { id: "cs-tip" }, sm, "Move a toy a little, ➕ Frame, again and again, then ▶ Play: it's alive!");
    // ---------- 3. browser filters
    const fc = el("div", { class: "cs-card" }, side);
    el("h4", {}, fc, "✨ Fun filters (in your browser)");
    const r3 = el("div", { class: "cs-row" }, fc);
    const fBtns = {};
    FILTERS.forEach(([k, n]) => { fBtns[k] = btn(r3, n, () => setFilter(k)); });
    const r3b = el("div", { class: "cs-row", style: "margin-top:6px" }, fc);
    const zoomB = btn(r3b, "🔍 Zoom 1×", () => { zoom = zoom === 1 ? 2 : zoom === 2 ? 3 : 1; dirty = true; zoomB.textContent = `🔍 Zoom ${zoom}×`; });
    const histB = btn(r3b, "📊 Histogram", () => { hist = !hist; dirty = true; histB.classList.toggle("on", hist); });
    // ---------- 4. colour picker -> the robot's LEDs
    const pk = el("div", { class: "cs-card" }, side);
    el("h4", {}, pk, "🎯 Colour picker");
    const r4 = el("div", { class: "cs-row" }, pk);
    const sw = el("span", { id: "cs-sw", style: "background:#000" }, r4);
    const swT = el("span", { class: "cs-mono" }, r4, "tap the picture");
    btn(r4, "💡 Robot LEDs", () => {
      if (!picked) return say("Tap the picture first.");
      const [r, g, b] = picked;
      POST(`/light/Colour/turn_on?r=${r}&g=${g}&b=${b}&brightness=255`);      // "Lights" goes to Colour by itself
      say(`The robot's lights are now rgb(${r}, ${g}, ${b}) 🌈`);
    });
    let picked = null;
    // ---------- 5. the camera chip on the robot
    const cc = el("div", { class: "cs-card" }, side);
    el("h4", {}, cc, "⚙️ Camera on the robot (everyone sees it)");
    const selRow = (label, ent, opts) => {
      const l = el("label", { class: "cs-l" }, cc);
      el("span", {}, l, label);
      const s = el("select", {}, l);
      opts.forEach((o) => el("option", { value: o }, s, o));
      el("span", {}, l, "");
      s.addEventListener("change", () => POST(`/select/${enc(ent)}/set?option=${enc(s.value)}`));
      return s;
    };
    const numRow = (label, ent, min, max) => {
      const l = el("label", { class: "cs-l" }, cc);
      el("span", {}, l, label);
      const s = el("input", { type: "range", min, max, step: 1, value: 0 }, l);
      const o = el("span", {}, l, "0");
      s.addEventListener("input", () => { o.textContent = s.value; });
      s.addEventListener("change", () => POST(`/number/${enc(ent)}/set?value=${s.value}`));
      return { s, o };
    };
    const C = {
      size: selRow("📐 Video size", "Video size", SIZES),
      bright: numRow("☀️ Brightness", "Camera brightness", -2, 2),
      contrast: numRow("◐ Contrast", "Camera contrast", -2, 2),
      sat: numRow("🎨 Saturation", "Camera saturation", -2, 2),
      exp: numRow("📷 Exposure", "Camera exposure", -2, 2),
      quality: numRow("🗜 JPEG quality", "Camera JPEG quality", 10, 40),
      effect: selRow("🪄 Effect", "Camera effect", EFFECTS),
      wb: selRow("🌤 White bal.", "Camera white balance", WBS),
    };
    C.size.value = SIZES[2];                    // until the board says otherwise
    C.quality.s.value = 12; C.quality.o.textContent = "12";
    const r5 = el("div", { class: "cs-row", style: "margin-top:6px" }, cc);
    const swB = {};
    const swBtn = (label, ent) => {
      const b = btn(r5, label, () => { const v = !b.classList.contains("on"); b.classList.toggle("on", v); POST(`/switch/${enc(ent)}/${v ? "turn_on" : "turn_off"}`); });
      swB[ent] = b;
    };
    swBtn("💡 Flash", "Headlights");
    swBtn("🌙 Night boost", "Camera night boost");
    swBtn("📺 Test bars", "Camera test pattern");
    swBtn("↕ Flip", "Camera upside down");
    swBtn("↔ Mirror", "Camera mirror");
    el("div", { id: "cs-tip" }, cc, "These change the robot's camera itself: the demos, the eyes and the Drive pad see it too. JPEG quality: watch the fps!");
    async function readSettings() {
      const sel = async (s, ent) => { const j = await GET(`/select/${enc(ent)}`); if (j && j.value != null) s.value = j.value; };
      const num = async (n, ent) => { const j = await GET(`/number/${enc(ent)}`); if (j && j.value != null && !isNaN(+j.value)) { n.s.value = +j.value; n.o.textContent = Math.round(+j.value); } };
      await Promise.all([sel(C.size, "Video size"), sel(C.effect, "Camera effect"), sel(C.wb, "Camera white balance"),
        num(C.bright, "Camera brightness"), num(C.contrast, "Camera contrast"), num(C.sat, "Camera saturation"),
        num(C.exp, "Camera exposure"), num(C.quality, "Camera JPEG quality")]);
      for (const ent in swB) { const j = await GET(`/switch/${enc(ent)}`); if (j) swB[ent].classList.toggle("on", j.value === true || j.state === "ON"); }
    }
    // ---------- 6. gallery
    const gc = el("div", { class: "cs-card" }, side);
    el("h4", {}, gc, "🖼 Gallery (tap to save)");
    const gal = el("div", { id: "cs-gal" }, gc);
    const stamp = () => new Date().toISOString().slice(0, 19).replace(/[-:T]/g, "");
    function addToGallery(blob, kind) {
      const url = URL.createObjectURL(blob);
      const a = el("a", { href: url, download: `robot-${stamp()}.${kind === "video" ? "webm" : "jpg"}`, title: "Save" });
      if (kind === "video") { const v = el("video", { src: url, muted: "", loop: "", autoplay: "", playsinline: "" }, a); v.muted = true; }
      else el("img", { src: url }, a);
      el("span", {}, a, kind === "video" ? "🎬 video" : "📷 photo");
      gal.prepend(a);
    }

    // ---------- the drawing loop
    function setFilter(k) {
      filter = k;
      for (const f in fBtns) fBtns[f].classList.toggle("on", f === k);
      ghost = null; prev = null; dirty = true;
    }
    setFilter("none");
    const lum = (d, i) => (d[i] * 77 + d[i + 1] * 150 + d[i + 2] * 29) >> 8;
    function thermal(v) {            // black > blue > magenta > red > yellow > white
      const stops = [[0, 0, 0], [20, 0, 140], [170, 0, 160], [240, 30, 30], [255, 200, 0], [255, 255, 255]];
      const x = v / 255 * (stops.length - 1), i = Math.min(stops.length - 2, Math.floor(x)), f = x - i;
      return stops[i].map((c, k) => c + (stops[i + 1][k] - c) * f);
    }
    function applyFilter(w, h) {
      if (filter === "none") return;
      const im = ctx.getImageData(0, 0, w, h), d = im.data;
      if (filter === "pixel") {
        const b = Math.max(6, Math.round(w / 40));
        for (let y = 0; y < h; y += b) for (let x = 0; x < w; x += b) {
          const i = (Math.min(h - 1, y + (b >> 1)) * w + Math.min(w - 1, x + (b >> 1))) * 4;
          ctx.fillStyle = `rgb(${d[i]},${d[i + 1]},${d[i + 2]})`;
          ctx.fillRect(x, y, b, b);
        }
        return;
      }
      if (filter === "ascii") {
        const cw = Math.max(6, Math.round(w / 64)), chars = " .:-=+*#%@";
        ctx.fillStyle = "#000"; ctx.fillRect(0, 0, w, h);
        ctx.fillStyle = "#7CFC9A"; ctx.font = `${Math.round(cw * 1.25)}px monospace`;
        for (let y = 0; y < h; y += cw) for (let x = 0; x < w; x += cw) {
          const v = lum(d, (Math.min(h - 1, y) * w + x) * 4);
          ctx.fillText(chars[Math.min(9, (v * 10) >> 8)], x, y + cw);
        }
        return;
      }
      const src = filter === "edges" || filter === "comic" || filter === "motion" ? new Uint8ClampedArray(d) : null;
      const out = d;
      const sobel = (x, y) => {
        const L = (xx, yy) => lum(src, (Math.max(0, Math.min(h - 1, yy)) * w + Math.max(0, Math.min(w - 1, xx))) * 4);
        const gx = -L(x - 1, y - 1) - 2 * L(x - 1, y) - L(x - 1, y + 1) + L(x + 1, y - 1) + 2 * L(x + 1, y) + L(x + 1, y + 1);
        const gy = -L(x - 1, y - 1) - 2 * L(x, y - 1) - L(x + 1, y - 1) + L(x - 1, y + 1) + 2 * L(x, y + 1) + L(x + 1, y + 1);
        return Math.min(255, Math.abs(gx) + Math.abs(gy));
      };
      for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) {
        const i = (y * w + x) * 4;
        if (filter === "thermal") { const c = thermal(lum(d, i)); out[i] = c[0]; out[i + 1] = c[1]; out[i + 2] = c[2]; }
        else if (filter === "night") {
          const v = Math.min(255, lum(d, i) * 1.8 + (Math.random() * 40 - 20));
          const dx = x / w - 0.5, dy = y / h - 0.5, vig = Math.max(0, 1 - (dx * dx + dy * dy) * 2.2);
          out[i] = v * 0.15 * vig; out[i + 1] = v * vig; out[i + 2] = v * 0.2 * vig;
        } else if (filter === "edges") { const e = sobel(x, y); out[i] = out[i + 1] = out[i + 2] = e; }
        else if (filter === "comic") {
          const e = sobel(x, y);
          for (let k = 0; k < 3; k++) out[i + k] = e > 90 ? 0 : (src[i + k] >> 6) * 85;
        } else if (filter === "pop") {
          const q = x < w / 2 ? (y < h / 2 ? [255, 60, 120] : [60, 200, 255]) : (y < h / 2 ? [255, 220, 0] : [120, 255, 90]);
          const v = lum(d, i) > 110;
          out[i] = v ? q[0] : q[2] * 0.3; out[i + 1] = v ? q[1] : q[0] * 0.3; out[i + 2] = v ? q[2] : q[1] * 0.3;
        } else if (filter === "motion") {
          if (!prev || prev.length !== src.length) { out[i] = out[i + 1] = out[i + 2] = 0; continue; }
          const m = Math.abs(lum(src, i) - lum(prev, i)) * 4;
          out[i] = Math.min(255, m); out[i + 1] = Math.min(255, m * 0.5); out[i + 2] = lum(src, i) * 0.25;
        }
      }
      if (filter === "kaleido" || filter === "mirror") {
        for (let y = 0; y < h; y++) for (let x = Math.floor(w / 2); x < w; x++) {
          const s = (y * w + (w - 1 - x)) * 4, t = (y * w + x) * 4;
          out[t] = out[s]; out[t + 1] = out[s + 1]; out[t + 2] = out[s + 2];
        }
        if (filter === "kaleido") for (let y = Math.floor(h / 2); y < h; y++) for (let x = 0; x < w; x++) {
          const s = ((h - 1 - y) * w + x) * 4, t = (y * w + x) * 4;
          out[t] = out[s]; out[t + 1] = out[s + 1]; out[t + 2] = out[s + 2];
        }
      }
      if (filter === "motion") prev = src;
      ctx.putImageData(im, 0, 0);
    }
    function drawHist(w, h) {
      const d = ctx.getImageData(0, 0, w, h).data, bins = new Array(32).fill(0);
      for (let i = 0; i < d.length; i += 16) bins[lum(d, i) >> 3]++;
      const mx = Math.max(...bins), bw = w * 0.4 / 32, bh = h * 0.3;
      ctx.fillStyle = "#0008"; ctx.fillRect(8, h - bh - 14, bw * 32 + 8, bh + 8);
      bins.forEach((n, i) => { ctx.fillStyle = `hsl(${i * 8},80%,60%)`; const hh = n / mx * bh; ctx.fillRect(12 + i * bw, h - 10 - hh, bw - 1, hh); });
      ctx.fillStyle = "#fff"; ctx.font = "11px system-ui"; ctx.fillText("dark → bright", 12, h - bh - 2);
    }
    function frame() {
      if (!on) return;
      requestAnimationFrame(frame);
      if (play) return;                                   // the flipbook owns the canvas
      if (!img.complete || !img.naturalWidth) return;
      const w = img.naturalWidth, h = img.naturalHeight;
      const now = performance.now();
      if (recorder) recEl.textContent = "⏺ " + fmt((now - recStart) / 1000);
      if (now - fpsT > 1000) { fps = frames * 1000 / (now - fpsT); frames = 0; fpsT = now; info.textContent = `${w}×${h} · ${fps.toFixed(1)} fps`; }
      // a 16x12 fingerprint of the picture: only a real new camera frame is drawn
      // and filtered (that is also how the fps is counted)
      sg.drawImage(img, 0, 0, 16, 12);
      const sd = sg.getImageData(0, 0, 16, 12).data;
      let sig = 0;
      for (let i = 1; i < sd.length; i += 4) sig = (sig * 31 + sd[i]) >>> 0;
      const resized = cv.width !== w || cv.height !== h;
      changed = sig !== lastSig || resized || dirty;
      lastSig = sig; dirty = false;
      if (!changed) return;
      frames++;
      if (resized) { cv.width = w; cv.height = h; prev = null; }
      if (zoom > 1) { const zw = w / zoom, zh = h / zoom; ctx.drawImage(img, (w - zw) / 2, (h - zh) / 2, zw, zh, 0, 0, w, h); }
      else ctx.drawImage(img, 0, 0, w, h);
      if (filter === "ghost") {
        if (!ghost || ghost.width !== w) { ghost = document.createElement("canvas"); ghost.width = w; ghost.height = h; }
        const g = ghost.getContext("2d");
        g.globalAlpha = 0.18; g.drawImage(cv, 0, 0); g.globalAlpha = 1;
        ctx.drawImage(ghost, 0, 0);
      } else applyFilter(w, h);
      if (onion && stop.length) { ctx.globalAlpha = 0.35; ctx.drawImage(stop[stop.length - 1], 0, 0, w, h); ctx.globalAlpha = 1; }
      if (hist) drawHist(w, h);
    }
    const fmt = (s) => Math.floor(s / 60) + ":" + String(Math.floor(s % 60)).padStart(2, "0");

    // ---------- photo, video
    const sleep = (ms) => new Promise((r) => setTimeout(r, ms));
    const beep = (hz, ms) => {
      try {
        const a = beep.ac || (beep.ac = new (window.AudioContext || window.webkitAudioContext)());
        const o = a.createOscillator(), g = a.createGain();
        o.frequency.value = hz; g.gain.value = 0.05; o.connect(g); g.connect(a.destination); o.start(); o.stop(a.currentTime + ms / 1000);
      } catch (e) { /* no sound */ }
    };
    async function photo(countdown) {
      if (!img.naturalWidth) return say("No picture yet: is the camera busy? (one viewer at a time)");
      if (countdown) {
        for (const n of [3, 2, 1]) { countEl.textContent = n; beep(880, 120); await sleep(800); }
        countEl.textContent = "";
        POST(`/switch/${enc("Headlights")}/turn_on`);      // the front lights as a flash
        await sleep(450);
      }
      cv.toBlob((b) => { if (b) { addToGallery(b, "photo"); beep(1600, 60); say("📷 Click! Saved in the gallery: tap it to download."); } }, "image/jpeg", 0.92);
      cv.style.filter = "brightness(2.5)"; setTimeout(() => (cv.style.filter = ""), 120);
      if (countdown) { await sleep(300); POST(`/switch/${enc("Headlights")}/turn_off`); }
    }
    function startRec() {
      if (!cv.captureStream || !window.MediaRecorder) return say("This browser can't record video (try Chrome or Firefox).");
      const types = ["video/webm;codecs=vp9", "video/webm;codecs=vp8", "video/webm", "video/mp4"];
      const type = types.find((t) => MediaRecorder.isTypeSupported(t)) || "";
      const chunks = [];
      recorder = new MediaRecorder(cv.captureStream(15), type ? { mimeType: type } : {});
      recorder.ondataavailable = (e) => e.data.size && chunks.push(e.data);
      recorder.onstop = () => { addToGallery(new Blob(chunks, { type: type || "video/webm" }), "video"); say("🎬 Video saved in the gallery (with the filter you used!)."); };
      recorder.start(500);
      recStart = performance.now();
      recEl.style.display = "block";
      recB.textContent = "⏹ Stop"; recB.classList.add("red");
      setTimeout(() => recorder && performance.now() - recStart > 59000 && stopRec(), 60000);
      say("Recording… everything on the picture, filters too. Max 60 s.");
    }
    function stopRec() {
      if (!recorder) return;
      recorder.stop(); recorder = null;
      recEl.style.display = "none";
      recB.textContent = "⏺ Video"; recB.classList.remove("red");
    }

    // ---------- stop-motion, time-lapse
    function addFrame(manual) {
      if (!cv.width) return;
      const w = Math.min(640, cv.width), h = Math.round(cv.height * w / cv.width);
      const c = document.createElement("canvas"); c.width = w; c.height = h;
      c.getContext("2d").drawImage(cv, 0, 0, w, h);
      stop.push(c);
      if (manual) beep(1200, 40);
      smInfo.textContent = `${stop.length} frame${stop.length > 1 ? "s" : ""} — at ${fpsSel.value} frames/s that's ${(stop.length / +fpsSel.value).toFixed(1)} s of film.`;
    }
    function startPlay() {
      if (!stop.length) return say("Add some frames first (➕ Frame or ⏱ Time-lapse).");
      let i = 0;
      play = setInterval(() => {
        const f = stop[i++ % stop.length];
        cv.width = f.width; cv.height = f.height;
        ctx.drawImage(f, 0, 0);
        ctx.fillStyle = "#0008"; ctx.fillRect(6, 6, 96, 22);
        ctx.fillStyle = "#fff"; ctx.font = "bold 13px system-ui"; ctx.fillText(`🎞 ${((i - 1) % stop.length) + 1}/${stop.length}`, 12, 22);
      }, 1000 / +fpsSel.value);
      playB.textContent = "⏸ Stop"; playB.classList.add("on");
    }
    function stopPlay() {
      if (play) clearInterval(play);
      play = null;
      playB.textContent = "▶ Play"; playB.classList.remove("on");
    }
    function saveFrames() {
      if (!stop.length) return say("No frames to save yet.");
      if (!window.MediaRecorder) return say("This browser can't make videos.");
      const c = document.createElement("canvas"); c.width = stop[0].width; c.height = stop[0].height;
      const g = c.getContext("2d"), chunks = [], fpsv = +fpsSel.value;
      const rec = new MediaRecorder(c.captureStream(fpsv));
      rec.ondataavailable = (e) => e.data.size && chunks.push(e.data);
      rec.onstop = () => { addToGallery(new Blob(chunks, { type: "video/webm" }), "video"); say("💾 Your film is in the gallery!"); };
      let i = 0;
      g.drawImage(stop[0], 0, 0);
      rec.start();
      const t = setInterval(() => {
        if (i >= stop.length) { clearInterval(t); rec.stop(); return; }
        g.drawImage(stop[i++], 0, 0, c.width, c.height);
      }, 1000 / fpsv);
      say("Making the video…");
    }
    function startLapse() {
      lapse = setInterval(() => addFrame(false), +lapseSel.value * 1000);
      lapseB.textContent = "⏹ Stop lapse"; lapseB.classList.add("on");
      say(`Time-lapse: one frame every ${lapseSel.value} s. Point it at clouds, a melting ice cube, a plant… then ▶ Play.`);
    }
    function stopLapse() {
      clearInterval(lapse); lapse = null;
      lapseB.textContent = "⏱ Time-lapse"; lapseB.classList.remove("on");
    }

    // ---------- surprise, reset
    const pick = (a) => a[Math.floor(Math.random() * a.length)];
    function surprise() {
      const f = pick(FILTERS)[0], e = pick(EFFECTS);
      setFilter(f);
      C.effect.value = e; POST(`/select/${enc("Camera effect")}/set?option=${enc(e)}`);
      const b = Math.floor(Math.random() * 5) - 2; C.bright.s.value = b; C.bright.o.textContent = b;
      POST(`/number/${enc("Camera brightness")}/set?value=${b}`);
      say(`🎲 Filter ${FILTERS.find((x) => x[0] === f)[1]} + camera effect ${e} + brightness ${b}. Can you guess how it was made?`);
    }
    function resetAll() {
      setFilter("none"); zoom = 1; zoomB.textContent = "🔍 Zoom 1×";
      for (const [n, ent] of [[C.bright, "Camera brightness"], [C.contrast, "Camera contrast"], [C.sat, "Camera saturation"], [C.exp, "Camera exposure"]]) {
        n.s.value = 0; n.o.textContent = 0; POST(`/number/${enc(ent)}/set?value=0`);
      }
      C.quality.s.value = 12; C.quality.o.textContent = 12; POST(`/number/${enc("Camera JPEG quality")}/set?value=12`);
      C.effect.value = "None"; POST(`/select/${enc("Camera effect")}/set?option=None`);
      C.wb.value = "Auto"; POST(`/select/${enc("Camera white balance")}/set?option=Auto`);
      for (const ent of ["Camera night boost", "Camera test pattern"]) { swB[ent].classList.remove("on"); POST(`/switch/${enc(ent)}/turn_off`); }
      say("Back to normal.");
    }

    // ---------- colour picker
    cv.addEventListener("click", (e) => {
      const r = cv.getBoundingClientRect();
      const x = Math.floor((e.clientX - r.left) / r.width * cv.width), y = Math.floor((e.clientY - r.top) / r.height * cv.height);
      const d = ctx.getImageData(Math.max(0, x - 2), Math.max(0, y - 2), 5, 5).data;
      let R = 0, G = 0, B = 0;
      for (let i = 0; i < d.length; i += 4) { R += d[i]; G += d[i + 1]; B += d[i + 2]; }
      const n = d.length / 4;
      picked = [Math.round(R / n), Math.round(G / n), Math.round(B / n)];
      const hex = "#" + picked.map((v) => v.toString(16).padStart(2, "0")).join("");
      sw.style.background = hex;
      swT.textContent = `${hex}  rgb(${picked.join(", ")})`;
      say(`🎯 ${hex}: red ${picked[0]}, green ${picked[1]}, blue ${picked[2]} (each 0..255). Press 💡 to light the robot in it!`);
    });

    // ---------- open / close
    function start() {
      on = true;
      root.classList.add("on");
      let tries = 0;
      img.onerror = () => {                               // camera off since power-on? wake it, try again
        if (!on) return;
        say("No video: the camera allows one viewer at a time. Close the Drive pad or other tabs, then reopen the studio.");
        if (++tries === 1) fetch("/button/" + encodeURIComponent("Camera: try again") + "/press", { method: "POST", body: "" }).catch(() => null);
        if (tries <= 6) setTimeout(() => { if (on) img.src = `http://${location.hostname}:8080/?t=${Date.now()}`; }, 3000);
      };
      img.src = `http://${location.hostname}:8080/?t=${Date.now()}`;
      readSettings();
      requestAnimationFrame(frame);
    }
    function close() {
      on = false;
      stopRec(); stopPlay(); stopLapse();
      img.src = "";                                       // frees the one video viewer
      root.classList.remove("on");
    }
    open.addEventListener("click", start);
    closeB.addEventListener("click", close);
    // page.js: the 🐢 Turtle tab films the robot's run, one frame per step
    window.cpwStudio = { open: () => { if (!on) start(); }, frame: () => { if (on) addFrame(true); }, frames: () => stop.length };
    document.addEventListener("keydown", (e) => { if (e.key === "Escape" && on) close(); });
    document.addEventListener("visibilitychange", () => { if (document.hidden && on && !recorder && !lapse) close(); });
  }

  if (document.readyState === "loading") document.addEventListener("DOMContentLoaded", build);
  else build();
})();

