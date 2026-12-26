// Copyright (C) 2026 James Thomsit
// SPDX-License-Identifier: GPL-3.0-only
// Saves what the little screen is showing as a picture, in its real colours.
//   node tools/screenshot.js 192.168.1.50 [screen.svg] [number to take, 250 ms apart]
const fs = require('fs');
const [, , host, out = 'screen.svg', count = '1'] = process.argv;
if (!host) { console.log('Usage: node tools/screenshot.js <board address> [file.svg] [how many]'); process.exit(1); }
const sleep = ms => new Promise(r => setTimeout(r, ms));

(async () => {
  const shots = [];
  for (let n = 0; n < +count; n++) {
    try { shots.push(Buffer.from((await (await fetch(`http://${host}/api/screen`, { signal: AbortSignal.timeout(8000) })).json()).screen, 'hex')); }
    catch (e) { console.log('Missed one:', e.message); }
    if (+count > 1) await sleep(250);
  }
  const seen = shots.filter((b, i) => !i || !b.equals(shots[i - 1])), across = Math.min(4, seen.length);
  let svg = '';
  seen.forEach((b, n) => {
    const ox = 6 + n % across * 140, oy = 6 + Math.floor(n / across) * 76;
    svg += `<rect x="${ox - 3}" y="${oy - 3}" width="134" height="70" rx="3"/>`;
    for (const [col, from, to] of [['#ffd83a', 0, 16], ['#5ac3ff', 16, 64]]) {
      let d = '';
      for (let y = from; y < to; y++) for (let x = 0; x < 128; x++) if (b[(y >> 3) * 128 + x] >> (y & 7) & 1) { let w = 1; while (x + w < 128 && b[(y >> 3) * 128 + x + w] >> (y & 7) & 1) w++; d += `M${ox + x} ${oy + y}h${w}v1h-${w}z`; x += w; }
      svg += `<path fill="${col}" d="${d}"/>`;
    }
  });
  const w = across * 140, h = Math.ceil(seen.length / across) * 76;
  fs.writeFileSync(out, `<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 ${w} ${h}" width="${w * 3}" height="${h * 3}" shape-rendering="crispEdges"><rect width="100%" height="100%" fill="#777"/>${svg}</svg>`);
  console.log(`${seen.length} different screens saved to ${out}`);
})();
