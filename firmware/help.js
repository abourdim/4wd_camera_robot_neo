// help.js - "❓ Help" of the robot page: one plain sentence for every option, group by group,
// with a search box, and the "?" hints beside each option. Same groups and names as 4wd_camera_robot_neo.yaml:
// when you add or rename an option there, add it here, and its words (French, Arabic) in page.js.
(function () {
  const HELP = [
    ["🚗 Drive", [
      ["Forward / Back / Left / Right", "Drive for a moment (the Drive timeout). Press again to keep going."],
      ["Stop", "Stops the wheels at once, and ends any demo."],
      ["Horn", "A short beep-beep. Also USER2 on the robot, or the H key in the Drive pad."],
      ["Speed", "How fast the wheels turn, 20 to 100 %. Everything uses it."],
      ["Speed preset", "Quick choice: Slow, Normal or Turbo."],
      ["Brake for obstacles", "On: the robot slows down and stops in front of things."],
      ["Bumpers stop the robot", "On: a pressed bumper blocks that direction. You can still drive away."],
      ["Drive straight (gyro)", "On: the gyro keeps the robot straight when you drive straight."],
      ["Drive X / Drive Y", "Joystick numbers for your own page or Home Assistant: X turns, Y goes forward/back. The 🎮 Drive pad uses them."],
      ["Joystick", "Both joystick numbers at once: \"x,y\" from -100 to 100. For your own page or program."],
      ["Live map", "Where the robot thinks it is (x, y in cm, heading, bumps), from what its wheels were told. The 🚗 Drive tab draws it."],
      ["Live map: reset", "Start a new map from here."],
    ]],
    ["🎮 Demos", [
      ["Demo mode", "The robot plays by itself. ⚠️ Most demos move: put it on the floor. Stop ends any demo. Each demo:"],
      ["· Explorer 🤖", "Drives around and looks for a free way with its distance sensor. A bump = back up and turn away from that side."],
      ["· Moth 🦋", "Looks for light: turns a little, compares, and drives to the brighter side."],
      ["· Guard dog 🚨", "Stands still and watches with the camera, the distance sensor and the bumpers. An intruder = siren, police lights and a lunge. You have 5 s to walk away."],
      ["· Follow 👋", "Turns towards what moves in front of the camera (your hand) and comes closer."],
      ["· Keep distance 📏", "Stays at a fixed distance from your hand: it follows and backs away. Set the distance with \"Keep distance\"."],
      ["· Turtle 🐢", "Runs the Turtle program (see 🐢 Turtle)."],
      ["· Sumo 🥊", "A 60 s round: looks for the other robot, charges and pushes."],
      ["· Simon 🎵", "A memory game: watch the rings, then repeat with the four bumpers."],
      ["· Theremin 🎶", "Your hand plays music: closer = higher."],
      ["· Dance 💃", "A 4 s dance with music. ⚠️ The wheels turn."],
      ["· Max power ⚡", "Battery test: everything on until the battery dies. Lift the robot."],
      ["· Line follower 🛣️", "Follows a dark tape line on the floor with the camera; lost = it turns back to where the line was. Tape right across the track = finish line: lap times in Status."],
      ["· Colour cards 🎨", "Drives slowly over paper cards on the floor: green = a dash, red = stop 3 s, blue = turn left, yellow = turn right. Program it without a screen!"],
      ["· Maze 🧩", "Right hand on the wall: it curves right to keep touching the wall, a bump = back up and turn left. Solves any maze whose walls are joined."],
      ["· Colour hunt 🎯", "Finds the colour you chose (Hunt colour) with the camera, turns to it and drives to it. A tune when it gets there."],
      ["· Card coder 🃏", "Programming with cards: hold colour cards up to the camera one by one (green = forward 20 cm, blue = left, yellow = right, red = beep). Press USER2: the robot runs your cards!"],
      ["· Jedi 🖐️", "Use the Force: wave a hand on the left of the camera and it turns left, on the right it turns right, a hand right in front pushes it back."],
      ["Status", "What the robot is doing now."],
      ["Hunt colour", "The colour the Colour hunt demo looks for."],
      ["Line follower: white line", "On: follow a white line on a dark floor. Off: a dark line on a light floor."],
      ["Guard dog: motion threshold", "How much must move in the picture to set off the guard dog. Lower = more sensitive."],
      ["Keep distance", "The distance the \"Keep distance\" demo stays at."],
      ["Camera motion", "How much the camera picture changes, in %."],
      ["Simon best", "The longest row you repeated."],
      ["Guard alarms", "How many intruders the guard dog has seen."],
      ["Photo booth", "3-2-1, flash, and the photo stays on both screens."],
    ]],
    ["🌈 Lights", [
      ["Lights", "Light shows for the 24 NeoPixels. Robot (automatic) = car lights: headlights, brakes, turn signals."],
      ["Colour", "Pick any colour for all the lights."],
      ["Brightness", "How bright the lights are."],
      ["Headlights", "White lights in front, red ones behind."],
      ["Lights on in the dark", "The headlights come on by themselves when it gets dark."],
      ["Dark below", "The light level that counts as dark."],
      ["NeoPixel current (estimate)", "How much current the lights take."],
    ]],
    ["👀 Eyes and screens", [
      ["Eyes", "Robot eyes on the two screens. Off = the screens show numbers and the address."],
      ["Eyes mood", "Auto picks the mood from what happens; or choose one."],
      ["Camera on the screen", "The camera picture on a screen, in black and white."],
      ["Clock now and then", "The time shows for 5 s of every 30 when nothing happens."],
      ["Eyes follow motion", "The eyes look at what moves in front of the camera."],
      ["Peekaboo", "Cover the camera with your hand: the eyes sleep. Take it away: surprise!"],
      ["Eyes look the other way", "Turn on if the eyes look away from your hand instead of at it."],
      ["Swap left and right screen", "If each eye is on the wrong side."],
      ["Screens upside down", "If the eyes are upside down."],
    ]],
    ["📡 Sensors", [
      ["Power", "Battery or USB."],
      ["Battery", "How full the battery is, measured when the wheels rest."],
      ["System voltage", "The voltage that feeds the board. The motors stop at 3.4 V."],
      ["Distance", "How far the thing in front is."],
      ["Distance sensor", "Which sensor to use: the laser (J23) or the ultrasound one (J24)."],
      ["Light", "How bright it is, 0 to 100."],
      ["Heading", "Which way the robot points, from the gyro."],
      ["Tilt", "How much the robot leans. Too much = it stops the wheels."],
      ["Bumper front left / Bumper front right / Bumper rear left / Bumper rear right", "On while the bumper is pressed."],
      ["USER1", "Press = choose the next demo, or stop what runs."],
      ["USER2", "Short press = horn, 1 s = next light show, 3 s = quick test."],
    ]],
    ["🐢 Turtle", [
      ["Turtle program", "Commands: F30 (forward 30 cm), B10 (back), R90 / L90 (turn, degrees), W500 (wait, ms), BEEP, SPEED 50, REPEAT 4 [ ... ]."],
      ["Turtle example", "Puts a ready program in the box: square, star, house..."],
      ["Turtle: run / stop", "Runs the program, or stops it. ⚠️ The wheels turn."],
      ["Turtle: cm per second", "Calibration: time F100 at your Speed and set it so 100 cm is 100 cm."],
      ["Turtle: degrees per second", "Only used without the gyro. Change it until R360 makes exactly one turn."],
      ["Turtle status", "Running, done, or the mistake in the program."],
    ]],
    ["📟 Morse", [
      ["Morse key (USER2)", "On: USER2 is a Morse key. Short press = dot, long = dash. Letters appear on the screens."],
      ["Morse text to send", "The text the robot sends with beeps and flashes."],
      ["Morse: send / clear", "Send the text, or clear what the key received."],
      ["Morse speed", "Words per minute, for sending and for reading the key."],
      ["Morse received", "What you keyed with USER2."],
    ]],
    ["🦾 Servos", [
      ["Servos on", "Switches the servos on. The motors run a little rougher then."],
      ["Servo M1 (J20) / Servo M2 (J19) / Servo 3 (J21) / Servo 4 (J22)", "The angle of each servo."],
      ["Nod (yes)", "The head says yes."],
      ["Shake (no)", "The head says no."],
      ["Servos to the middle", "All servos to 0°."],
    ]],
    ["📷 Camera", [
      ["📷 Studio (button)", "The camera playground: live video, photos, videos, stop-motion, time-lapse, fun filters, colour picker. Bottom right of the page."],
      ["Camera upside down", "Turns the picture over."],
      ["Camera mirror", "Swaps left and right in the picture."],
      ["Wi-Fi saver", "When the Wi-Fi is weak, the video gets lighter so driving stays smooth. Your settings come back with a good signal."],
      ["Camera: try again", "Starts the camera again if it failed at power-on."],
      ["Video size", "How many pixels the camera sends. Small = fast and smooth; big = sharp but slower (fewer pictures per second)."],
      ["Camera brightness / contrast / saturation", "From -2 to +2: lighter or darker, more or less contrast, more or less colour. Done by the camera chip itself."],
      ["Camera exposure", "From -2 to +2: lets more or less light in. Try -2 in front of a window."],
      ["Camera effect", "The camera chip changes the colours: negative, black & white, red, green, blue, sepia. Every demo sees it too!"],
      ["Camera white balance", "Makes white look white: Auto, or tell it the light (sunny, cloudy, office, home)."],
      ["Camera JPEG quality", "10 = best picture but big frames; 40 = small blocky frames that travel faster. Watch the 📷 Studio's fps change."],
      ["Camera night boost", "More gain in the dark: brighter but grainy (like a phone at night)."],
      ["Camera test pattern", "The camera draws colour bars instead of the picture: handy to check the video works."],
    ]],
    ["🧰 Test", [
      ["Quick test", "Checks 10 parts, then the lights, the buzzer and each wheel. ⚠️ The wheels turn."],
      ["Quick test result", "The last result, and what failed."],
      ["Test: ...", "One test per part."],
      ["Missing parts", "What does not answer. If it says \"I2C bus\", the fault is in the wires shared by the chips."],
    ]],
    ["🛞 Wheel setup", [
      ["Try front left / Try front right / Try rear left / Try rear right", "Turns that wheel for a second. It must turn forward. ⚠️ Lift the robot."],
      ["Front left reversed / Front right reversed / Rear left reversed / Rear right reversed", "Turn it on if that wheel turned backwards."],
      ["Motor voltage limit", "The motors are 3 V types: the most they may get."],
      ["Wheels start turning at", "Raise it if the wheels only hum at low speed."],
    ]],
    ["⚙️ Settings", [
      ["Drive timeout", "The wheels stop if no command comes for this long (safety)."],
      ["Stop before obstacles", "How close the robot may get before it stops."],
      ["Slow down before obstacles", "From this distance on, the robot slows down."],
      ["Switch off when unused", "Minutes without use before the robot switches off. 0 = never."],
      ["Sound", "Turns every sound on or off."],
      ["Tune", "Type a tune (RTTTL, like old phone ringtones: name:d=4,o=5,b=120:c,e,g) and the buzzer plays it."],
      ["Switch off", "Switches the robot off. With the slide switch it can only sleep."],
      ["Restart", "Restarts the robot."],
    ]],
    ["❤️ Health", [
      ["Wi-Fi signal / Uptime / ESP32 temperature / IP / ESPHome version", "How the board is doing, and its address."],
      ["Last max power run / Max power minutes", "The result of the last test, and the minutes of the one running."],
      ["Max power: buzzer too", "Adds a 2 kHz tone to the battery test (more load)."],
      ["Page opened", "The web page presses it by itself when it opens: the screens rest 8 s so the page loads faster."],
    ]],
  ];

  const css = `
  #hp-btn{position:fixed;left:16px;bottom:16px;z-index:9998;padding:14px 18px;border:0;border-radius:28px;
    background:#6a1b9a;color:#fff;font:600 16px system-ui;box-shadow:0 4px 14px #0005;cursor:pointer}
  #hp{position:fixed;inset:0;z-index:10001;background:#000a;display:none;align-items:flex-start;justify-content:center;
    overflow:auto;padding:16px}
  #hp.on{display:flex}
  #hp-box{background:#fff;color:#222;max-width:640px;width:100%;border-radius:14px;padding:14px 16px 20px;
    font:15px/1.45 system-ui;box-shadow:0 8px 30px #0006}
  #hp-head{display:flex;gap:8px;align-items:center;position:sticky;top:-14px;background:inherit;padding:6px 0 10px}
  #hp-head b{font-size:18px;flex:1}
  #hp-q{flex:2;padding:8px 10px;border:1px solid #ccc;border-radius:8px;font:15px system-ui}
  #hp-x{border:0;border-radius:8px;padding:8px 12px;background:#eee;font:600 15px system-ui;cursor:pointer}
  @media (max-width:640px){#hp{padding:6px}#hp-box{padding:10px 12px 16px;border-radius:12px}
    #hp-head{flex-wrap:wrap}#hp-q{flex:1 1 100%;order:3;font-size:16px;min-height:40px}#hp-x{min-height:40px}}
  #hp h3{margin:14px 0 4px;font-size:16px}
  #hp dl{margin:0}
  #hp dt{font-weight:600;margin-top:6px}
  #hp dd{margin:0 0 0 12px;opacity:.85}
  #hp-none{opacity:.7;margin-top:12px}
  @media (prefers-color-scheme: dark){#hp-box{background:#1f2328;color:#e6e6e6}
    #hp-q{background:#2d333b;color:#e6e6e6;border-color:#444}#hp-x{background:#2d333b;color:#e6e6e6}}`;

  const esc = (t) => t.replace(/[&<>]/g, (c) => ({ "&": "&amp;", "<": "&lt;", ">": "&gt;" }[c]));
  const L = window.cpwL || ((t) => t);                   // page.js: the chosen language
  window.cpwHELP = HELP;                                 // page.js: the Demos panel reads it
  L.en = L.en || ((t) => String(t).trim());

  function build() {
    const st = document.createElement("style");
    st.textContent = css;
    document.head.appendChild(st);

    const btn = document.createElement("button");
    btn.id = "hp-btn";
    btn.textContent = "❓ Help";
    document.body.appendChild(btn);

    const hp = document.createElement("div");
    hp.id = "hp";
    hp.innerHTML = `<div id="hp-box"><div id="hp-head"><b>❓ What does it do?</b>
      <input id="hp-q" type="search" placeholder="Search: eyes, turtle, wheels..."><button id="hp-x">✕</button></div>
      <div id="hp-list"></div><div id="hp-none" hidden>Nothing found.</div></div>`;
    document.body.appendChild(hp);
    const list = hp.querySelector("#hp-list"), q = hp.querySelector("#hp-q"), none = hp.querySelector("#hp-none");

    function render(filter) {
      const f = filter.trim().toLowerCase();
      let html = "", shown = 0;
      for (const [group, items] of HELP) {               // L(): the page's language (page.js)
        const hit = items.filter(([n, t]) => !f ||
          (group + " " + n + " " + t + " " + L(group) + " " + L(n) + " " + L(t)).toLowerCase().includes(f));
        if (!hit.length) continue;
        shown += hit.length;
        html += `<h3>${esc(L(group))}</h3><dl>` +
          hit.map(([n, t]) => `<dt>${esc(L(n))}</dt><dd>${esc(L(t))}</dd>`).join("") + "</dl>";
      }
      list.innerHTML = html;
      none.hidden = shown > 0;
    }
    render("");
    q.addEventListener("input", () => render(q.value));
    btn.addEventListener("click", () => { hp.classList.add("on"); q.value = ""; render(""); });
    hp.querySelector("#hp-x").addEventListener("click", () => hp.classList.remove("on"));
    hp.addEventListener("click", (e) => { if (e.target === hp) hp.classList.remove("on"); });   // click outside
    document.addEventListener("keydown", (e) => { if (e.key === "Escape") hp.classList.remove("on"); });
    tips();
  }

  // ---- Hints on the page itself: hover a control (or tap its "?") to read what it
  // does, from the same HELP list. A select also explains the option picked now.
  // Lines like "Forward / Back / Left / Right" or "Turtle: run / stop" give a hint
  // to each control they name ("Turtle: stop" = the first part's start + "stop").
  const TIPS = new Map();
  for (const [, items] of HELP) {
    let entry = null;
    for (const [n, t] of items) {
      if (n.startsWith("· ")) { if (entry) entry.opts.set(n.slice(2), t); continue; }   // an option of the select above
      entry = { text: t, opts: new Map() };
      const parts = n.split(" / "), first = parts[0].split(" ");
      for (const p of parts) {
        TIPS.set(p, entry);
        const k = p.split(" ").length;
        if (first.length > k) TIPS.set(first.slice(0, first.length - k).join(" ") + " " + p, entry);
      }
    }
  }
  const tipFor = (name) => TIPS.get(name) ||
    (name.startsWith("Test: ") ? TIPS.get("Test: ...") : null);

  const tipCss = `
  #hp-tip{position:fixed;z-index:10002;max-width:min(360px,92vw);background:#263238;color:#fff;font:14px/1.4 system-ui;
    padding:9px 12px;border-radius:10px;box-shadow:0 6px 20px #0006;pointer-events:none;opacity:0;transition:opacity .12s}
  #hp-tip.on{opacity:1}
  #hp-tip b{display:block;margin-bottom:3px;color:#ffd54f}
  #hp-tip i{display:block;margin-top:6px;font-style:normal;color:#b2ebf2}`;
  // inside the page's table (shadow DOM): the "?" badge after each name
  const badgeCss = `
  .hp-i{display:inline-flex;align-items:center;justify-content:center;width:18px;height:18px;margin-inline-start:6px;
    border-radius:50%;background:#6a1b9a;color:#fff;font:700 11px system-ui;cursor:help;vertical-align:middle;opacity:.45}
  .entity-row:hover .hp-i,.hp-i:focus{opacity:1}`;

  // the entity name = the row's text nodes (not our badge)
  // (in English: page.js may show it translated)
  const rowName = (cell) => L.en([...cell.childNodes].filter((n) => n.nodeType === 3).map((n) => n.textContent).join("").trim());

  function tips() {
    const st = document.createElement("style");
    st.textContent = tipCss;
    document.head.appendChild(st);
    const tip = document.createElement("div");
    tip.id = "hp-tip";
    tip.setAttribute("role", "tooltip");
    document.body.appendChild(tip);
    let shown = null;

    const hide = () => { shown = null; tip.classList.remove("on"); };
    const show = (row) => {
      const name = row.dataset.hp, e = tipFor(name);
      if (!e) return;
      let html = `<b>${esc(L(name))}</b>${esc(L(e.text).replace(/\s*(Each (demo|mode)|Chaque (démo|mode)|كل (عرض|وضع)) ?:$/, ""))}`;
      const sel = row.querySelector("select");
      if (sel && e.opts.has(sel.value)) html += `<i>${esc(L("Now:"))} ${esc(L(sel.value))} — ${esc(L(e.opts.get(sel.value)))}</i>`;
      else if (sel && e.opts.size) html += `<i>${esc(L("Pick one to read what it does."))}</i>`;
      tip.innerHTML = html;
      shown = row;
      const r = row.getBoundingClientRect(), w = tip.offsetWidth, h = tip.offsetHeight;
      let top = r.bottom + 6;
      if (top + h > innerHeight - 8) top = Math.max(8, r.top - h - 6);       // no room below: above the row
      tip.style.top = top + "px";
      tip.style.left = Math.max(8, Math.min(innerWidth - w - 8, r.left + 32)) + "px";
      tip.classList.add("on");
    };
    document.addEventListener("click", hide);
    addEventListener("scroll", hide, true);

    let observed = false, timer = 0;
    function decorate() {
      const app = document.querySelector("esp-app");
      const table = app && app.shadowRoot && app.shadowRoot.querySelector("esp-entity-table");
      const sr = table && table.shadowRoot;
      if (!sr || !sr.querySelector(".entity-row")) return false;
      if (!sr.querySelector("#hp-style")) {
        const s = document.createElement("style");
        s.id = "hp-style";
        s.textContent = badgeCss;
        sr.appendChild(s);
      }
      sr.querySelectorAll(".entity-row").forEach((row) => {
        const cell = row.children[1];
        if (!cell) return;
        const name = rowName(cell);
        if (row.dataset.hp === name) return;            // done (a reused row gets its new name)
        const first = !row.dataset.hp;
        if (first && !tipFor(name)) return;
        row.dataset.hp = name;
        if (!first) {
          const old = cell.querySelector(".hp-i");
          if (old) old.style.display = tipFor(name) ? "" : "none";
          return;
        }
        const i = document.createElement("span");
        i.className = "hp-i";
        i.textContent = "?";
        i.tabIndex = 0;
        i.setAttribute("role", "button");
        i.setAttribute("aria-label", "What does it do?");
        cell.appendChild(i);
        row.addEventListener("mouseenter", () => show(row));
        row.addEventListener("mouseleave", hide);
        i.addEventListener("click", (ev) => { ev.stopPropagation(); if (shown === row) hide(); else show(row); });
        i.addEventListener("focus", () => show(row));
        i.addEventListener("blur", hide);
        const sel = row.querySelector("select");
        if (sel) sel.addEventListener("change", () => { if (shown === row) show(row); });
      });
      if (!observed) {                                  // rows added or re-rendered later
        observed = true;
        new MutationObserver(() => { clearTimeout(timer); timer = setTimeout(decorate, 150); })
          .observe(sr, { childList: true, subtree: true });
      }
      return true;
    }
    let tries = 0;
    const wait = setInterval(() => { if (decorate() || ++tries > 60) clearInterval(wait); }, 500);
  }

  if (document.readyState === "loading") document.addEventListener("DOMContentLoaded", build);
  else build();
})();

