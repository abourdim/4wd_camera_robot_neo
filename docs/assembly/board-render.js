/* Board drawing shared by the kids' assembly page (enfants.html).
   Same drawing code as in index.html: part kinds, bodies, labels, pads and drawBoard().
   Globals the page sets: D (window.BOARD), P (ref -> part), side, labels. */
const $ = id => document.getElementById(id);
const esc = s => String(s).replace(/[&<>"']/g, c => ({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
var D, P = {}, cx = 0, side = 'F', labels = 'val';
const kind = f =>
  /^R_0805/.test(f) ? 'res' : /^C_0805/.test(f) ? 'cap' : /^LED_0805/.test(f) ? 'led' : /^D_SOD/.test(f) ? 'diode' :
  /5050/.test(f) ? 'pix' : /TSSOP|SOIC|ESOP|so-8|SOT-23/i.test(f) ? 'ic' : /^CP_Elec/.test(f) ? 'ecap' :
  /^CP_Radial/.test(f) ? 'rcap' : /^USB_C/.test(f) ? 'usb' : /B3FS/.test(f) ? 'tact' : /SW_PUSH-12/.test(f) ? 'push' :
  /SK12D07/.test(f) ? 'slide' : /ROCPU/.test(f) ? 'micro' : /PinHeader/.test(f) ? 'header' : /PinSocket/.test(f) ? 'socket' :
  /JST/.test(f) ? 'jst' : /TerminalBlock/.test(f) ? 'term' : /Buzzer/.test(f) ? 'buzz' : /LDR/.test(f) ? 'ldr' :
  /BatteryHolder/.test(f) ? 'bat' : /ESP32-CAM/.test(f) ? 'esp' : /SG90/.test(f) ? 'servo' : /N20/.test(f) ? 'motor' :
  /BallCaster/.test(f) ? 'caster' : 'other';

/* point inside a part's body: a along local x (0..1), b along local y */
const pt = (c, a, b) => [c[0][0] + a * (c[1][0] - c[0][0]) + b * (c[3][0] - c[0][0]), c[0][1] + a * (c[1][1] - c[0][1]) + b * (c[3][1] - c[0][1])];
const poly = (c, a0, a1, b0, b1, fill, extra = '') =>
  `<polygon points="${[pt(c, a0, b0), pt(c, a1, b0), pt(c, a1, b1), pt(c, a0, b1)].map(p => p.map(n => n.toFixed(2)).join(',')).join(' ')}" fill="${fill}" ${extra}/>`;
/* sub-rectangle along the long side: a0..a1 along it, b0..b1 across */
const lpoly = (p, a0, a1, b0, b1, fill, extra) => p.bw >= p.bh ? poly(p.body, a0, a1, b0, b1, fill, extra) : poly(p.body, b0, b1, a0, a1, fill, extra);
const centre = p => [(p.body[0][0] + p.body[2][0]) / 2, (p.body[0][1] + p.body[2][1]) / 2];
const along = (p, q) => { /* position of point q along the long side, 0..1 */
  const c = p.body, L = p.bw >= p.bh ? [c[1][0] - c[0][0], c[1][1] - c[0][1]] : [c[3][0] - c[0][0], c[3][1] - c[0][1]];
  const l2 = L[0] ** 2 + L[1] ** 2 || 1; return ((q[0] - c[0][0]) * L[0] + (q[1] - c[0][1]) * L[1]) / l2 };
const across = (p, q) => {
  const c = p.body, L = p.bw >= p.bh ? [c[3][0] - c[0][0], c[3][1] - c[0][1]] : [c[1][0] - c[0][0], c[1][1] - c[0][1]];
  const l2 = L[0] ** 2 + L[1] ** 2 || 1; return ((q[0] - c[0][0]) * L[0] + (q[1] - c[0][1]) * L[1]) / l2 };
const circ = (x, y, r, fill, extra = '') => `<circle cx="${x.toFixed(2)}" cy="${y.toFixed(2)}" r="${r.toFixed(2)}" fill="${fill}" ${extra}/>`;
const longAngle = p => { const c = p.body, v = p.bw >= p.bh ? [c[1][0] - c[0][0], c[1][1] - c[0][1]] : [c[3][0] - c[0][0], c[3][1] - c[0][1]];
  let a = Math.atan2(v[1], v[0]) * 180 / Math.PI; if (a > 90) a -= 180; if (a <= -90) a += 180; return a };
const clamp = (v, a, b) => Math.max(a, Math.min(b, v));

/* pad outline as SVG */
function padSvg(d, cls) {
  if (d.poly) return d.poly.map(o => `<polygon class="${cls}" points="${o.map(p => p.join(',')).join(' ')}"/>`).join('');
  const r = d.s === 'c' ? d.w / 2 : d.s === 'o' ? Math.min(d.w, d.h) / 2 : d.s === 'rr' ? Math.min(d.w, d.h) * .25 : 0;
  if (d.s === 'c') return `<circle class="${cls}" cx="${d.x}" cy="${d.y}" r="${d.w / 2}"/>`;
  return `<rect class="${cls}" x="${-d.w / 2}" y="${-d.h / 2}" width="${d.w}" height="${d.h}" rx="${r}" transform="translate(${d.x} ${d.y}) rotate(${-d.a})"/>`;
}

/* XL-5050RGBC-2812B: the cut corner is pin 3 (GND), diagonally opposite pin 1 (datasheet, outline drawing) */
const notch = p => { const d = p.pads.find(d => d.n === '3'); return [d.x, d.y] };
/* ---------- part bodies ---------- */
function bodySvg(p, mode) {
  const k = mode === 'module' ? 'esp-mod' : mode === 'cell' ? 'cell' : mode === 'wire' ? 'wire' : mode === 'socket' ? 'esp-sock' : kind(p.fp);
  const c = p.body, [x, y] = centre(p), m = Math.min(p.bw, p.bh), pin = p.pin1 || pt(c, 0, 0);
  const a1 = along(p, pin), silver = '#cfd3d8', dark = '#1d1d1f';
  let s = '';
  const leads = () => p.pads.filter(d => !d.d).map(d => `<rect x="${-d.w * .28}" y="${-d.h * .28}" width="${d.w * .56}" height="${d.h * .56}" fill="${silver}" transform="translate(${d.x} ${d.y}) rotate(${-d.a})"/>`).join('');
  const pins = (fill, holeFill) => p.pads.filter(d => d.d && !d.np).map(d => `<rect x="${d.x - .45}" y="${d.y - .45}" width=".9" height=".9" fill="${fill}"/>` + (holeFill ? circ(d.x, d.y, .3, holeFill) : '')).join('');
  switch (k) {
    case 'res': s = poly(c, 0, 1, 0, 1, dark) + lpoly(p, 0, .2, 0, 1, silver) + lpoly(p, .8, 1, 0, 1, silver); break;
    case 'cap': s = poly(c, 0, 1, 0, 1, '#b98a57') + lpoly(p, 0, .2, 0, 1, silver) + lpoly(p, .8, 1, 0, 1, silver); break;
    case 'led': s = poly(c, 0, 1, 0, 1, '#efece3') + lpoly(p, 0, .2, 0, 1, silver) + lpoly(p, .8, 1, 0, 1, silver) +
      lpoly(p, .38, .62, .25, .75, /red/i.test(p.val) ? '#e0402a' : '#3fbf5a'); break;
    case 'diode': s = poly(c, 0, 1, 0, 1, dark) + (a1 < .5 ? lpoly(p, .1, .24, 0, 1, '#c9ccd1') : lpoly(p, .76, .9, 0, 1, '#c9ccd1')); break;
    case 'ic': { const b = clamp(across(p, pin), .14, .86), a = clamp(a1, .1, .9);
      const q = p.bw >= p.bh ? pt(c, a, b) : pt(c, b, a);
      s = leads() + poly(c, 0, 1, 0, 1, '#232325', 'stroke="#3b3b3f" stroke-width=".12"') + circ(q[0], q[1], Math.max(.18, m * .07), '#4a4a50'); break }
    case 'pix': { const g3 = notch(p), cn = c.reduce((b, q) => Math.hypot(q[0] - g3[0], q[1] - g3[1]) < Math.hypot(b[0] - g3[0], b[1] - g3[1]) ? q : b);
      s = poly(c, 0, 1, 0, 1, '#f2f0e8', 'stroke="#cfc9b6" stroke-width=".15"') + circ(x, y, m * .36, '#fff9d6', 'class="lens" stroke="#d8cfa8" stroke-width=".15"') +
        `<polygon points="${cn[0]},${cn[1]} ${(cn[0] * .78 + x * .22).toFixed(2)},${cn[1]} ${cn[0]},${(cn[1] * .78 + y * .22).toFixed(2)}" fill="#8f8a78"/>`; break }
    case 'ecap': { const r = m * .46, sgn = a1 < .5 ? 1 : -1, L = p.bw >= p.bh ? [(c[1][0] - c[0][0]) / p.bw, (c[1][1] - c[0][1]) / p.bw] : [(c[3][0] - c[0][0]) / p.bh, (c[3][1] - c[0][1]) / p.bh];
      s = poly(c, 0, 1, 0, 1, dark) + circ(x, y, r, '#2a2d33') + circ(x - L[0] * r * .3 * sgn, y - L[1] * r * .3 * sgn, r * .82, '#c9ced5'); break }
    case 'rcap': { const r = m / 2 * .98, L = [pin[0] - x, pin[1] - y], n = Math.hypot(...L) || 1;
      s = circ(x, y, r, '#25304a', 'stroke="#121826" stroke-width=".3"') + circ(x - L[0] / n * r * .35, y - L[1] / n * r * .35, r * .72, 'none', `stroke="#c7d0e2" stroke-width="${(r * .22).toFixed(2)}" stroke-dasharray="${(r * 1.1).toFixed(2)} 100" transform="rotate(${(Math.atan2(-L[1], -L[0]) * 180 / Math.PI - 35).toFixed(1)} ${(x - L[0] / n * r * .35).toFixed(2)} ${(y - L[1] / n * r * .35).toFixed(2)})"`) +
        circ(x, y, r * .3, '#3a4766'); break }
    case 'usb': s = poly(c, 0, 1, 0, 1, '#b8bdc4', 'stroke="#8c9198" stroke-width=".15"') + lpoly(p, .08, .92, .12, .3, '#e3e6ea'); break;
    case 'tact': s = poly(c, 0, 1, 0, 1, '#222226') + circ(x, y, m * .28, '#5d626a') ; break;
    case 'push': s = poly(c, 0, 1, 0, 1, '#222226') + circ(x, y, m * .36, '#3a3d43', 'stroke="#55595f" stroke-width=".4"'); break;
    case 'slide': s = poly(c, 0, 1, 0, 1, '#b8bdc4') + lpoly(p, .38, .62, .3, .7, '#222'); break;
    case 'micro': s = poly(c, 0, 1, 0, 1, '#222226') + lpoly(p, .05, .95, 0, .12, '#c9ccd1'); break;
    case 'header': s = poly(c, 0, 1, 0, 1, '#1b1b1d') + pins('#e0bd55'); break;
    case 'socket': s = poly(c, 0, 1, 0, 1, '#1b1b1d') + pins('#3a3a3e', '#050505'); break;
    case 'jst': s = poly(c, 0, 1, 0, 1, '#ece4cf', 'stroke="#bfb49a" stroke-width=".15"'); break;
    case 'term': s = poly(c, 0, 1, 0, 1, '#2f8a57') + p.pads.filter(d => d.n).map(d => circ(d.x, d.y, .9, silver) + `<line x1="${d.x - .7}" y1="${d.y}" x2="${d.x + .7}" y2="${d.y}" stroke="#555" stroke-width=".2"/>`).join(''); break;
    case 'buzz': s = circ(x, y, m / 2, '#1d1d1f', 'stroke="#333" stroke-width=".3"') + circ(x, y, 1, '#000'); break;
    case 'ldr': { const r = m / 2 * .9; s = circ(x, y, r, '#e8c26a') + `<path d="M${x - r * .6} ${y - r * .45} h${r * 1.2} v${r * .3} h${-r * 1.2} v${r * .3} h${r * 1.2} v${r * .3} h${-r * 1.2}" fill="none" stroke="#b5452c" stroke-width=".25"/>`; break }
    case 'bat': s = poly(c, 0, 1, 0, 1, '#1d1d1f') + poly(c, .04, .96, .14, .86, '#2a2a2e'); break;
    case 'cell': { const pl = a1 < .5; s = lpoly(p, .05, .95, .14, .86, '#2c6fbf') + lpoly(p, .05, .95, .2, .3, '#6aa0dc') +
      (pl ? lpoly(p, .03, .07, .35, .65, silver) : lpoly(p, .93, .97, .35, .65, silver)); break }
    case 'esp-sock': { const ps = p.pads.filter(d => d.d), xs = [...new Set(ps.map(d => Math.round(d.x)))], ys = [...new Set(ps.map(d => Math.round(d.y)))];
      const byX = xs.length <= ys.length, groups = {};
      ps.forEach(d => { const key = byX ? Math.round(d.x) : Math.round(d.y); (groups[key] = groups[key] || []).push(d) });
      s = Object.values(groups).map(g => { const x0 = Math.min(...g.map(d => d.x)) - 1.27, x1 = Math.max(...g.map(d => d.x)) + 1.27, y0 = Math.min(...g.map(d => d.y)) - 1.27, y1 = Math.max(...g.map(d => d.y)) + 1.27;
        return `<rect x="${x0}" y="${y0}" width="${x1 - x0}" height="${y1 - y0}" fill="#1b1b1d"/>` + g.map(d => `<rect x="${d.x - .45}" y="${d.y - .45}" width=".9" height=".9" fill="#3a3a3e"/>` + circ(d.x, d.y, .3, '#050505')).join('') }).join(''); break }
    case 'esp-mod': { const front = c.slice().sort((u, v) => u[1] - v[1]), fy = (front[0][1] + front[1][1]) / 2;
      s = poly(c, 0, 1, 0, 1, '#202325', 'stroke="#3a3f44" stroke-width=".3"') + poly(c, .12, .88, .3, .78, '#c3c8cf') +
        circ(x, fy + 6, 4.2, '#111') + circ(x, fy + 6, 2.6, '#1d2c4a') + circ(x - .8, fy + 5.2, .7, '#7fa8ff'); break }
    case 'servo': s = poly(c, 0, 1, 0, 1, '#2b5fb4', 'stroke="#1d4486" stroke-width=".3"') + circ(...pt(c, .5, .28), m * .22, '#f2f2f2'); break;
    case 'motor': { s = poly(c, 0, 1, 0, 1, '#1b1b1d') + Array.from({length: 13}, (_, i) => lpoly(p, .04 + i * .072, .07 + i * .072, 0, 1, '#2e2e32')).join(''); break }
    case 'caster': s = circ(x, y, m / 2 * .9, '#c9ced5', 'stroke="#8c9198" stroke-width=".3"') + circ(x - m * .12, y - m * .12, m * .12, '#eef1f4'); break;
    case 'wire': { const two = p.pads.slice(0, 2), mx = (two[0].x + two[1].x) / 2, my = (two[0].y + two[1].y) / 2;
      const ux = mx - (D.box[0] + D.box[2] / 2), uy = my - (D.box[1] + D.box[3] / 2), n = Math.hypot(ux, uy) || 1;
      s = two.map((d, i) => `<path d="M${d.x} ${d.y} q${(ux / n * 4).toFixed(2)} ${(uy / n * 4 + (i ? 1 : -1)).toFixed(2)} ${(ux / n * 9).toFixed(2)} ${(uy / n * 9).toFixed(2)}" fill="none" stroke="${i ? '#151515' : '#d23a2a'}" stroke-width=".9" stroke-linecap="round"/>`).join(''); break }
    default: s = poly(c, 0, 1, 0, 1, '#333');
  }
  return s;
}

/* value or reference label on the part */
function labelSvg(p, mode) {
  if (!labels || mode === 'wire' || mode === 'cell' || mode === 'socket') return '';
  const k = kind(p.fp), t = labels === 'ref' ? p.ref : (mode === 'module' ? 'ESP32-CAM' : p.val);
  if (['motor', 'caster'].includes(k) && labels === 'val') return '';
  const light = ['cap', 'led', 'pix', 'usb', 'slide', 'jst', 'ldr', 'caster', 'servo'].includes(k) && mode !== 'module';
  const [x, y] = centre(p), L = Math.max(p.bw, p.bh), m = Math.min(p.bw, p.bh);
  const fs = clamp(Math.min(m * .42, L * .92 / (t.length * .58)), .35, 3);
  const mir = side === 'B' ? ' scale(-1 1)' : '', ang = longAngle(p) * (side === 'B' ? -1 : 1);
  return `<text x="0" y="0" transform="translate(${x.toFixed(2)} ${y.toFixed(2)})${mir} rotate(${ang.toFixed(1)})" font-size="${fs.toFixed(2)}" text-anchor="middle" dominant-baseline="central" fill="${light ? '#141312' : '#fff'}" stroke="${light ? '#fff8' : '#0008'}" stroke-width="${(fs * .08).toFixed(2)}" paint-order="stroke" font-weight="500" style="pointer-events:none">${esc(t)}</text>`;
}

/* ---------- board drawing ---------- */
const sideOfPad = (p, d) => d.d ? 'both' : p.side;
let padEls = {}, partsF, partsB, marksF, marksB, worldF, worldB;

function pathsBy(segs, keyFn) {
  const g = {};
  segs.forEach(s => { const k = keyFn(s); (g[k] = g[k] || []).push(`M${s[0]} ${s[1]}L${s[2]} ${s[3]}`) });
  return g;
}

function drawBoard() {
  const svg = $('board'), [bx, by, bw, bh] = D.box;
  cx = bx + bw / 2;
  const edge = D.outline.map(o => 'M' + o.map(p => p.join(' ')).join('L') + 'Z').join('') + D.holes.map(o => 'M' + o.map(p => p.join(' ')).join('L') + 'Z').join('');
  const grid = `<defs><pattern id="grid" width="10" height="10" patternUnits="userSpaceOnUse"><path d="M10 0H0V10" fill="none" stroke="#ffffff14" stroke-width=".15"/></pattern></defs>`;
  let h = grid + `<rect x="${bx - 400}" y="${by - 400}" width="${bw + 800}" height="${bh + 800}" fill="url(#grid)"/>`;
  for (const sd of ['F', 'B']) {
    const tr = pathsBy(D.tracks[sd], s => s[4].toFixed(2)), sk = pathsBy(D.silk[sd], s => Math.max(.1, s[4]).toFixed(2));
    let g = `<path d="${edge}" fill="#a8171f" fill-rule="evenodd" stroke="#5e0a10" stroke-width=".3"/>`;
    g += Object.entries(tr).map(([w, d]) => `<path d="${d.join('')}" stroke="#c9333b" stroke-width="${w}" stroke-linecap="round" fill="none"/>`).join('');
    g += D.vias.map(v => circ(v[0], v[1], v[2] / 2, '#c9333b') + circ(v[0], v[1], v[3] / 2, '#240406')).join('');
    g += `<g id="pads${sd}" fill="#d6b45e">` + D.parts.map(p => {
      const ps = p.pads.filter(d => { const s = sideOfPad(p, d); return s === 'both' || s === sd });
      if (!ps.length) return '';
      return `<g class="pd" data-r="${esc(p.ref)}">` + ps.map(d => padSvg(d, '') + (d.d ? circ(d.x, d.y, d.d / 2, d.np ? '#2d3034' : '#0b0b0c', `class="hole${d.np ? ' np' : ''}"`) : '')).join('') + '</g>';
    }).join('') + '</g>';
    g += `<g fill="none" stroke="#f3f1ea" stroke-linecap="round" opacity=".9">` + Object.entries(sk).map(([w, d]) => `<path d="${d.join('')}" stroke-width="${w}"/>`).join('') + '</g>';
    g += D.silkpoly[sd].map(o => `<polygon points="${o.map(p => p.join(',')).join(' ')}" fill="#f3f1ea"/>`).join('');
    g += `<g id="ghost${sd}"></g><g id="parts${sd}"></g><g id="marks${sd}"></g>`;
    h += `<g id="world${sd}" ${sd === 'B' ? `transform="translate(${2 * cx} 0) scale(-1 1)"` : ''} style="display:${sd === 'F' ? 'inline' : 'none'}">${g}</g>`;
  }
  svg.innerHTML = h;
  worldF = $('worldF'); worldB = $('worldB'); partsF = $('partsF'); partsB = $('partsB'); marksF = $('marksF'); marksB = $('marksB');
  padEls = {};
  svg.querySelectorAll('.pd').forEach(g => (padEls[g.dataset.r] = padEls[g.dataset.r] || []).push(g));
}

