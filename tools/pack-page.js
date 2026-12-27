// Copyright (C) 2026 James Thomsit
// SPDX-License-Identifier: GPL-3.0-only
// Squashes page.h into page_gz.h, so the phone page loads about 2.5 times faster.
//   node tools/pack-page.js           after changing page.h
//   node tools/pack-page.js --check   says whether page_gz.h is up to date
// If you forget, the game still works: the sketch notices and sends the full-size page instead.
const fs = require('fs'), path = require('path'), zlib = require('zlib');
const at = f => path.join(__dirname, '..', f);

const page = Buffer.from(fs.readFileSync(at('page.h'), 'utf8').replace(/\r\n/g, '\n').split('R"=====(')[1].split(')====="')[0]);
let sum = 2166136261;                                   // FNV-1a, the same sum as pageSum() in the sketch
for (const b of page) sum = Math.imul(sum ^ b, 16777619) >>> 0;

if (process.argv.includes('--check')) {
  const old = fs.existsSync(at('page_gz.h')) ? fs.readFileSync(at('page_gz.h'), 'utf8') : '';
  const bytes = Buffer.from((old.split('{')[1] || '').split('}')[0].split(',').filter(x => x.trim()).map(Number));
  const ok = old.includes(`PAGE_GZ_SOURCE = ${sum}u`) && bytes.length > 0 && zlib.gunzipSync(bytes).equals(page);
  console.log(ok ? `page_gz.h is up to date (${page.length} bytes sent as ${bytes.length})` : 'page_gz.h is out of date. Run: node tools/pack-page.js');
  process.exit(ok ? 0 : 1);
}

const gz = zlib.gzipSync(page, { level: 9 });
const rows = [];
for (let i = 0; i < gz.length; i += 32) rows.push([...gz.subarray(i, i + 32)].join(','));
fs.writeFileSync(at('page_gz.h'), `// Made from page.h by tools/pack-page.js. Change page.h, not this.
#pragma once
#include <pgmspace.h>

constexpr uint32_t PAGE_GZ_SOURCE = ${sum}u;   // which page.h this was made from
const uint8_t PAGE_GZ[] PROGMEM = {
${rows.join(',\n')}
};
`);
console.log(`page_gz.h written: ${page.length} bytes squashed to ${gz.length}`);
