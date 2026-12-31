// Copyright (C) 2026 James Thomsit
// SPDX-License-Identifier: GPL-3.0-only
// Pretends to be the board, so the phone page can be tested on a PC without hardware.
//   node tools/mock-board.js        then open http://localhost:8788
// It serves the page straight out of page.h and copies the rules and API in pokecard-battle.ino.
// Cards are kept in memory only.
//   FLAKY=0.3 node tools/mock-board.js   cuts 3 replies in 10 short, like poor Wi-Fi
const http = require('http'), fs = require('fs'), path = require('path');
const PORT = 8788, PAGE = path.join(__dirname, '..', 'page.h');
const SPECIAL = 3, MAX_ENERGY = 8;
const HEAL = 1, ENERGY = 2, ASLEEP = 3, BLOCKED = 6, BURNED = 8, HURTS_SELF = 9, DRAINS = 10, RESTS = 11, KO = 12, DOOM = 13, KO_LOW = 14, KO_ILL = 15;   // Effect in pokecard-battle.ino
let slots = [], me = null, opp = null, phase = 'idle', won = false, draw = false;

const page = () => fs.readFileSync(PAGE, 'utf8').split('R"=====(')[1].split(')====="')[0];
const rnd = n => Math.floor(Math.random() * n);
const canFight = c => c.hp > 0 && c.attacks.some(a => a.damage);
const totals = () => ({ count: slots.filter(Boolean).length, totalPence: slots.reduce((s, c) => s + (c ? c.pence : 0), 0) });
const fail = (code, error) => { throw { code, error }; };

function clean(j) {
  if (!j.name) fail(400, 'The card has no name');
  if (j.sprite && !/^[0-9a-f]{576}$/i.test(j.sprite)) fail(400, 'The sprite must be 576 hex digits');
  const t = (s, n) => { let b = Buffer.from(String(s || '')); while (b.length > n - 1) b = Buffer.from([...b.toString()].slice(0, -1).join('')); return b.toString(); };
  return { id: t(j.id || j.name, 28), variant: t(j.variant, 36), name: t(j.name, 40), set: t(j.set, 40), number: t(j.number, 16), img: t(j.img, 48),
    type: t(j.type, 12), hp: j.hp | 0, dex: j.dex | 0, weakType: t(j.weakType, 12), weakVal: j.weakVal | 0, weakMul: j.weakMul ? 1 : 0, resType: t(j.resType, 12), resVal: j.resVal | 0,
    pence: j.pence | 0, priceAt: j.priceAt | 0, wins: j.wins | 0, losses: j.losses | 0,
    attacks: (j.attacks || []).slice(0, 4).map(a => ({ name: t(a.name || 'Attack', 28), cost: Math.min(a.cost | 0, MAX_ENERGY), damage: a.damage | 0, kind: a.damage ? Math.min(a.kind | 0, 2) : SPECIAL, ...(a.by ? { by: Math.min(a.by | 0, 7), count: Math.min(a.count | 0, 20), per: Math.min(a.per | 0, 999), cap: Math.min(a.cap | 0, 999) } : {}), ...(a.uses ? { uses: Math.min(a.uses | 0, MAX_ENERGY), usesOn: Math.min(a.usesOn | 0, 3) } : {}), ...(!a.damage || a.effect || a.flip ? { effect: Math.min(a.effect | 0, KO_ILL), flip: Math.min(a.flip | 0, 3), amount: Math.min(a.amount | 0, 999) } : {}) })),
    rules: j.rules | 0, ...(j.type2 ? { type2: t(j.type2, 12) } : {}), ...(j.weakType2 ? { weakType2: t(j.weakType2, 12) } : {}), ...(j.resType2 ? { resType2: t(j.resType2, 12) } : {}),
    sprite: j.sprite || '0'.repeat(576) };
}
const findSlot = c => slots.findIndex(s => s && s.id === c.id && s.variant === c.variant);
const start = () => {
  if (me) { me.hp = me.card.hp; me.energy = 1; }
  if (opp) { opp.hp = opp.card.hp; opp.energy = 0; }
  for (const f of [me, opp]) if (f) { f.miss = 0; f.how = 0; f.hurt = 0; f.burn = false; f.rest = 0; f.doom = false; }
};
const fight = () => { if (!me || !opp) fail(409, 'Pick both cards first'); start(); phase = 'ready'; lastReply = null; return state(); };
const gain = (a, n) => { const was = a.energy; a.energy = Math.min(a.energy + n, MAX_ENERGY); return a.energy - was; };
const blow = b => ({ charge: false, name: '', damage: 0, heal: 0, roll: -1, weak: false, resist: false, selfOnly: false, effect: 0, worked: false, missed: false, amount: 0, coin: -1, flip: 0, failed: false, self: 0, by: 0, used: 0, ...b });
const after = b => ({ ...b, hp: [me.hp, opp.hp], en: [me.energy, opp.energy] });
const charge = a => { gain(a, 1); return blow({ charge: true }); };
const missTurn = a => { a.miss = 2; a.rest = 0; gain(a, 1); return blow({ missed: true }); };
const suffer = a => { const was = a.hp; a.hp = Math.max(0, a.hp - a.hurt); if (a.burn && rnd(2)) { a.hurt = 0; a.burn = false; } return was - a.hp; };
// After every turn, both sides at the same moment, so both can be knocked out together
const betweenTurns = () => opp.hp > 0 && me.hp > 0 ? [suffer(me), suffer(opp)] : [0, 0];
const koNow = (d, m) => d.hp > 0 && (m.effect === KO_LOW ? d.hp <= m.amount : m.amount ? !!d.miss && d.how === ASLEEP : d.hurt > 0 || !!d.miss && d.how !== BLOCKED);
function applyEffect(a, d, m, i, b) {
  const was = a.hp; b.worked = true;
  if (b.effect === HEAL) { a.hp = Math.min(a.card.hp, a.hp + (m.amount || Math.max(10, Math.floor(a.card.hp * Math.max(m.cost, 1) / 100) * 10))); b.heal = a.hp - was; }
  else if (b.effect === ENERGY) b.amount = gain(a, m.amount);
  else if (b.effect <= BLOCKED) { if (d.miss || d.hp <= 0) b.worked = false; else { d.miss = 1; d.how = b.effect; } }
  else if (b.effect <= BURNED) { if (d.hurt >= m.amount || d.hp <= 0) b.worked = false; else { d.hurt = m.amount; d.burn = b.effect === BURNED; } }
  else if (b.effect === HURTS_SELF) a.hp = Math.max(0, a.hp - m.amount);
  else if (b.effect === DRAINS) { b.worked = a.energy > 0; a.energy = 0; }
  else if (b.effect === RESTS) a.rest = m.amount ? i + 1 : 255;
  else if (b.effect === KO) { b.worked = d.hp > 0; d.hp = 0; }
  else if (b.effect >= KO_LOW) { b.worked = koNow(d, m); if (b.worked) d.hp = 0; }
  else if (b.effect === DOOM) { b.worked = !d.doom && d.hp > 0; d.doom = true; }
  b.self = a.hp - was;
}
const isType = (c, t) => !!t && (c.type === t || c.type2 === t);
const pointless = (a, d, m) => m.effect <= HEAL ? a.hp === a.card.hp : m.effect === ENERGY ? a.energy >= MAX_ENERGY - 1 : m.effect <= BLOCKED ? !!d.miss : m.effect === KO ? false : m.effect === DOOM ? d.doom : m.effect >= KO_LOW ? !koNow(d, m) : d.hurt >= m.amount;
// Damage that grows: how many heads, or how much energy. had = its energy before paying
const toss = n => { let k = 0; while (n-- > 0) k += rnd(2); return k; };
const untilTails = () => { let k = 0; while (k < 20 && rnd(2)) k++; return k; };
const howMany = (m, a, d, had, b) => m.by === 1 ? (m.count === 1 && b.flip ? b.coin : toss(m.count)) : m.by === 2 ? untilTails() : m.by === 3 ? toss(had) : m.by === 4 ? had : m.by === 5 ? a.energy : m.by === 6 ? d.energy : had + d.energy;
function burnUp(a, m, b) {
  if (!m.uses) return;
  let on = b.coin; if (m.usesOn && on < 0) on = m.by === 1 && m.count === 1 && b.roll >= 0 ? b.roll : b.coin = rnd(2);
  if (m.usesOn && (m.usesOn === 1) !== !!on) return;
  b.used = Math.min(a.energy, m.uses); a.energy -= b.used;
}
function strike(a, d, i) {
  const m = a.card.attacks[i], b = blow({ name: m.name }), had = a.energy;
  a.energy -= m.cost;
  b.effect = !m.damage && !m.effect ? HEAL : m.effect || 0; b.selfOnly = !m.damage && b.effect <= ENERGY; b.amount = m.amount || 0; b.flip = m.flip || 0;
  if (b.flip) b.coin = rnd(2);
  if (b.effect === KO) for (let k = 1; k < m.amount; k++) if (!rnd(2)) b.coin = 0;
  const works = b.effect && (!b.flip || (b.flip === 3 ? !b.coin : b.coin));
  if (b.flip === 2 && !b.coin) { b.failed = true; return b; }
  if (!m.damage) { if (works) applyEffect(a, d, m, i, b); burnUp(a, m, b); return b; }
  let dmg = m.damage;
  if (m.by) { b.by = m.by; b.roll = howMany(m, a, d, had, b); dmg = (m.kind === 2 ? 0 : dmg) + Math.min(m.per * b.roll, m.cap || 9999); }
  else if (m.kind === 1) { b.roll = rnd(2); if (b.roll) dmg += Math.max(10, Math.floor((Math.floor(dmg / 2) + 9) / 10) * 10); }
  else if (m.kind === 2) { b.roll = 1 + rnd(3); dmg *= b.roll; }
  if (dmg) {
    if (d.card.weakVal && (isType(a.card, d.card.weakType) || isType(a.card, d.card.weakType2))) { b.weak = true; dmg = d.card.weakMul ? dmg * d.card.weakVal : dmg + d.card.weakVal; }
    if (d.card.resVal && (isType(a.card, d.card.resType) || isType(a.card, d.card.resType2))) { b.resist = true; dmg = Math.max(0, dmg - d.card.resVal); }
  }
  b.damage = dmg; d.hp = Math.max(0, d.hp - dmg);
  if (works) applyEffect(a, d, m, i, b);
  burnUp(a, m, b);
  return b;
}
function boardTurn() {
  gain(opp, 1); opp.miss = 0; const rest = opp.rest; opp.rest = 0;
  const can = []; let best = 0, later = 0, sure = -1;
  opp.card.attacks.forEach((a, i) => {
    if (rest === 255 || rest === i + 1) return;
    if (!a.damage && pointless(opp, me, a)) return;
    if (a.effect === HURTS_SELF && !a.flip && opp.hp <= a.amount && me.hp > a.damage) return;
    if (!a.damage && a.effect >= KO_LOW && a.cost <= opp.energy && sure < 0) sure = i;
    if (a.cost <= opp.energy) { can.push(i); best = Math.max(best, a.damage); } else later = Math.max(later, !a.damage && a.effect >= KO_LOW ? 999 : a.damage);
  });
  if (sure >= 0) return strike(opp, me, sure);
  return !can.length || (later > best && rnd(100) < 35) ? charge(opp) : strike(opp, me, can[rnd(can.length)]);
}
let turn = 0, lastReply = null;
const bare = f => f && { ...f, how: f.miss ? f.how : 0, card: { ...f.card, sprite: undefined } };
const state = (_, q) => ({ turn, phase, won, draw, ...totals(), max: 1600, fw: 'mock', storage: true, heap: 0, uptime: 60, started: 'Pretend', signal: -50, wifiDrops: 0, mv: 3300, mvMin: 3300, slowest: 0, ...(q && q.get('lite') === '1' ? { opp: bare(opp), me: bare(me) } : { opp, me }) });

const routes = {
  'GET /api/state': state,
  'GET /api/ping': () => ({}),
  'GET /api/cards': (_, q) => {
    const n = Math.min(Math.max(+q.get('n') || 1, 1), 50), out = []; let s = +q.get('from') || 0;
    for (; s < slots.length && out.length < n; s++) if (slots[s]) { const { sprite, ...c } = slots[s]; out.push({ slot: s, ...c, ...(q.get('sprites') === '1' ? { sprite } : {}) }); }
    const next = slots.findIndex((c, i) => i >= s && c);
    return { cards: out, next };
  },
  'POST /api/cards': j => {
    const c = clean(j); let s = findSlot(c);
    if (s >= 0) { if (j.wins === undefined) { c.wins = slots[s].wins; c.losses = slots[s].losses; } if (!c.pence) { c.pence = slots[s].pence; c.priceAt = slots[s].priceAt; } }
    else { s = slots.findIndex(x => !x); if (s < 0) s = slots.length; }
    slots[s] = c; return { slot: s, ...totals() };
  },
  'POST /api/cards/delete': j => { if (!slots[j.slot] || slots[j.slot].id !== j.id) fail(404, "That card isn't in the collection"); slots[j.slot] = null; return { slot: j.slot, ...totals() }; },
  'POST /api/cards/clear': j => { if (j.confirm !== 'delete all cards') fail(400, 'Not confirmed'); slots = []; return { slot: -1, ...totals() }; },
  'POST /api/set-opponent': j => set(j, c => opp = { hp: 0, energy: 0, card: c }),
  'POST /api/set-player': j => set(j, c => me = { hp: 0, energy: 0, card: c }),
  'POST /api/fight': fight,
  'POST /api/clear': j => { if (j.side === 'me') me = null; else opp = null; start(); phase = 'idle'; return state(); },
  'POST /api/rematch': fight,
  'POST /api/reset': () => { me = opp = null; phase = 'idle'; return state(); },
  'POST /api/player-attack': j => {
    if (Number.isInteger(j.turn)) { if (j.turn + 1 === turn && lastReply) return lastReply; if (j.turn !== turn) fail(409, 'That move is out of date'); }
    if (phase !== 'ready') fail(409, phase === 'over' ? 'The battle is over' : 'Pick both cards first');
    const m = me.card.attacks[j.attack];
    if (!j.charge) { if (!m) fail(400, 'No such attack'); if (m.cost > me.energy) fail(409, 'Not enough energy for that attack'); if (me.rest === 255 || me.rest === j.attack + 1) fail(409, 'It has to rest from that this turn'); }
    if (me.miss === 2) me.miss = 0; me.rest = 0;
    const myLastTurn = me.doom; let doom = '';
    const attack = after(j.charge ? charge(me) : strike(me, opp, j.attack)), mine = me.hp;
    if (myLastTurn && opp.hp > 0 && me.hp > 0) { me.hp = 0; doom = 'me'; }
    let counterAttack = null, extraAttack = null; const hurt = [betweenTurns()];
    if (opp.hp > 0 && me.hp > 0) {
      let b = opp.miss === 1 ? missTurn(opp) : boardTurn(); if (me.hp > 0) gain(me, 1); counterAttack = after(b);
      if (opp.doom && opp.hp > 0 && me.hp > 0) { opp.hp = 0; doom = 'opp'; }
      hurt.push(betweenTurns());
      if (me.miss === 1 && me.hp > 0 && opp.hp > 0) {
        me.miss = 2; me.rest = 0;
        if (me.doom) { me.hp = 0; doom = 'me'; }
        else {
          hurt.push(betweenTurns());
          if (me.hp > 0 && opp.hp > 0) {
            b = boardTurn(); if (me.hp > 0) gain(me, 1); extraAttack = after(b);
            if (opp.doom && opp.hp > 0 && me.hp > 0) { opp.hp = 0; doom = 'opp'; }
            hurt.push(betweenTurns());
          }
        }
      }
    }
    if (!opp.hp || !me.hp) {
      phase = 'over'; draw = !opp.hp && !me.hp; won = !opp.hp && !draw;
      const a = slots[findSlot(me.card)], b = slots[findSlot(opp.card)];
      if (!draw) { if (a) won ? a.wins++ : a.losses++; if (b) won ? b.losses++ : b.wins++; }
    }
    turn++; return lastReply = { opponentHp: opp.hp, playerHp: me.hp, playerHpAfterAttack: mine, playerEnergy: me.energy, opponentEnergy: opp.energy, defeated: !opp.hp, over: phase === 'over', won: phase === 'over' && won, draw: phase === 'over' && draw, attack, counterAttack, extraAttack, hurt, doom };
  },
};
function set(j, put) {
  const c = Number.isInteger(j.slot) && j.slot >= 0 ? slots[j.slot] && { ...slots[j.slot] } : clean(j);
  if (!c) fail(400, "That card isn't in the collection");
  if (!canFight(c)) fail(400, "That card can't fight: it has no HP or no attacks");
  put(c); start(); phase = 'idle'; return state();
}

http.createServer((req, res) => {
  const u = new URL(req.url, 'http://x'); let body = '';
  const send = (code, type, out) => { res.writeHead(code, { 'Content-Type': type, 'Cache-Control': 'no-store', 'Content-Length': Buffer.byteLength(out) }); if (type.includes('json') && Math.random() < (+process.env.FLAKY || 0)) { res.write(Buffer.from(out).subarray(0, 40)); return setTimeout(() => res.destroy(), 60); } res.end(out); };
  req.on('data', d => body += d).on('end', () => {
    if (u.pathname === '/') return send(200, 'text/html; charset=utf-8', page());
    const f = routes[req.method + ' ' + u.pathname];
    if (!f) return send(404, 'application/json', '{"error":"Not found"}');
    try { send(200, 'application/json', JSON.stringify(f(body ? JSON.parse(body) : {}, u.searchParams))); }
    catch (e) { send(e.code || 500, 'application/json', JSON.stringify({ error: e.error || String(e) })); }
  });
}).listen(PORT, '127.0.0.1', () => console.log('Pretend board on http://localhost:' + PORT));
