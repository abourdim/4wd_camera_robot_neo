// SVG layers of the board for the promo video: bare top side, then per mission the soldered parts (m) and yellow outlines (h).
// Usage: node layers.js <out_dir>
const fs = require('fs'), vm = require('vm'), path = require('path');
const A = path.join(__dirname, '../../docs/assembly/'), OUT = process.argv[2];
const els = {}, el = id => els[id] || (els[id] = {innerHTML: '', style: {}, querySelectorAll: () => []});
const ctx = {document: {getElementById: el}, console}; ctx.window = ctx; vm.createContext(ctx);
for (const f of ['board.js', 'board-render.js']) vm.runInContext(fs.readFileSync(A + f, 'utf8'), ctx);
const K = JSON.parse(fs.readFileSync(A + 'enfants.html', 'utf8').match(/window\.KIDS = (\{.*?\});<\/script>/s)[1]);
vm.runInContext('D = window.BOARD; D.parts.forEach(p => P[p.ref] = p); drawBoard();', ctx);
const [bx, by, bw, bh] = ctx.BOARD.box, m = 3, W = 2000, H = Math.round(W * (bh + 2 * m) / (bw + 2 * m));
const head = `<svg font-family="Ubuntu, DejaVu Sans, sans-serif" xmlns="http://www.w3.org/2000/svg" viewBox="${bx - m} ${by - m} ${bw + 2 * m} ${bh + 2 * m}" width="${W}" height="${H}">`;
const save = (n, s) => fs.writeFileSync(path.join(OUT, n + '.svg'), head + s + '</svg>');
save('base', el('board').innerHTML.replace(/<rect x="[^"]*" y="[^"]*" width="[^"]*" height="[^"]*" fill="url\(#grid\)"\/>/, ''));
ctx.__K = K;
const out = vm.runInContext(`__K.meta.map(mm => {
  const its = mm.refs.map(r => { const [ref, mode] = r.split('@'); return {ref, mode: mode || ''} }).filter(o => P[o.ref] && P[o.ref].side === 'F');
  const pads = its.filter(o => o.mode !== 'module' && o.mode !== 'cell').map(o => P[o.ref].pads.filter(d => sideOfPad(P[o.ref], d) !== 'B').map(d => padSvg(d, '')).join('')).join('');
  const parts = its.map(o => { const p = P[o.ref];
    const sh = o.mode === 'wire' || o.mode === 'socket' ? '' : '<polygon points="' + p.body.map(q => (q[0] + .35).toFixed(2) + ',' + (q[1] + .55).toFixed(2)).join(' ') + '" fill="#000" opacity=".35"/>';
    return sh + bodySvg(p, o.mode) + labelSvg(p, o.mode) }).join('');
  const hl = its.map(o => '<polygon points="' + P[o.ref].body.map(q => q.join(',')).join(' ') + '" fill="none" stroke="#ffd400" stroke-width=".55"/>').join('');
  return {n: its.length, parts: '<g fill="#dfe3e7">' + pads + '</g>' + parts, hl} })`, ctx);
out.forEach((o, k) => { save('m' + k, o.parts); save('h' + k, o.hl) });
fs.writeFileSync(path.join(OUT, 'titles.json'), JSON.stringify(Object.fromEntries(['fr', 'en', 'ar'].map(l => [l, K.T[l].map(t => t.t)]))));
console.log(W + 'x' + H, out.map(o => o.n).join(' '));
