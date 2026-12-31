// Copyright (C) 2026 James Thomsit
// SPDX-License-Identifier: GPL-3.0-only

// The phone page. It is stored in the board's flash and runs in the phone's browser.
// The browser (not the board) talks to the internet:
//   api.tcgdex.net             card details, pictures and prices
//   raw.githubusercontent.com  PokeAPI sprites
//   api.frankfurter.dev        euro and dollar to pound rates
#pragma once
#include <pgmspace.h>

// After changing this file run: node tools/pack-page.js
constexpr char PAGE_HTML[] PROGMEM = R"=====(<!DOCTYPE html>
<html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1, viewport-fit=cover">
<meta name="theme-color" content="#c8c4bd"><title>Pok&eacute;card Battle</title>
<style>
:root{--ink:#0f380f;--mid:#306230;--lcd:#9bbc0f;--pale:#dfeba0;--fade:#567311;--shell:#c8c4bd;--shade:#a5a098;--bezel:#53546a;--btn:#8f1f52;--navy:#23265e;
--big:"Press Start 2P",ui-monospace,Menlo,Consolas,monospace;--txt:"VT323",ui-monospace,Menlo,Consolas,monospace}
*{box-sizing:border-box}
body{margin:0;background:var(--shell);color:var(--ink);font:20px/1.25 var(--txt);-webkit-text-size-adjust:100%}
button,input,select{font:inherit;color:inherit}
button{cursor:pointer;touch-action:manipulation}
:focus-visible{outline:3px solid var(--navy);outline-offset:2px}
.shell{max-width:480px;margin:auto;min-height:100dvh;display:flex;flex-direction:column;padding:12px 12px calc(12px + env(safe-area-inset-bottom))}
header{display:flex;justify-content:space-between;align-items:flex-end;gap:10px;padding:0 2px 4px;color:var(--navy)}
h1{font:700 14px/1.4 var(--big);margin:0;letter-spacing:-.5px}
#worth{background:var(--ink);color:var(--pale);padding:5px 9px 4px;text-align:right;min-width:104px;border-radius:3px}
#snd{background:none;border:0;padding:0;min-height:46px;display:grid;place-items:center}#snd canvas{width:26px;height:22px}
#worth small{display:block;font-size:15px;line-height:1;color:var(--lcd)}
#worth b{font:15px/1.35 var(--big);letter-spacing:-1px}
.bezel{background:var(--bezel);border-radius:10px 10px 34px 10px;padding:16px;flex:1;display:flex}
main{background:var(--lcd);flex:1;min-width:0;padding:12px;box-shadow:inset 0 0 0 3px var(--ink);position:relative}
nav{display:grid;grid-template-columns:1fr 1fr 44px .8fr;gap:8px;position:sticky;top:0;z-index:5;background:var(--shell);padding:6px 0 11px;margin:0 -2px}
nav [data-go]{background:var(--btn);color:#fff;border:0;border-radius:22px;min-height:46px;font:10px/1 var(--big);box-shadow:0 3px 0 #5b1033}
nav button[aria-current=page]{background:var(--navy);box-shadow:0 3px 0 #0f1138}
nav [data-go]:active{transform:translateY(2px);box-shadow:0 1px 0 #0f1138}
h2{font:12px/1.5 var(--big);margin:0 0 10px}
p{margin:0 0 10px}
.btn{background:var(--ink);color:var(--pale);border:0;padding:10px 12px;min-height:46px;font-size:21px;width:100%}
.btn.alt{background:transparent;color:var(--ink);box-shadow:inset 0 0 0 3px var(--ink)}
.btn:disabled{opacity:.4;cursor:default}
.row{display:flex;gap:8px}.row>*{flex:1;min-width:0}
.stack{display:grid;gap:8px}
label{display:block;font-size:18px}
input,select{width:100%;background:var(--pale);border:3px solid var(--ink);border-radius:0;padding:8px;font-size:22px;min-height:48px;-webkit-appearance:none;appearance:none}
select{padding-right:34px;background:var(--pale) linear-gradient(var(--ink),var(--ink)) no-repeat right 12px center/14px 5px}
input::placeholder{color:#5d7a3c;opacity:1}
.slash{flex:0 0 auto;align-self:flex-end;font-size:34px;line-height:48px}
.link{background:none;border:0;padding:8px 0;text-decoration:underline;font-size:18px}
canvas{image-rendering:pixelated;image-rendering:crisp-edges;image-rendering:pixelated;display:block}
.grid{display:grid;grid-template-columns:repeat(auto-fill,minmax(104px,1fr));gap:10px;margin-top:12px}
.tile{align-self:start;background:none;border:0;padding:0;text-align:left;font-size:18px;line-height:1.1;min-width:0}
.pic{display:grid;place-items:center;aspect-ratio:63/88;background:var(--mid);color:var(--pale);border-radius:5px;overflow:hidden;text-align:center;font-size:17px;margin-bottom:4px}
.pic img{width:100%;height:100%;object-fit:cover;display:block}
.tile b,.tile span{display:block;overflow-wrap:anywhere}
.tile b{font-weight:400;font-size:20px}
.tight{margin-top:8px;align-items:center}.tight span{flex:none;font-size:28px}.tight .mini{flex:none;width:52px;align-self:stretch}
#found{margin:10px 0 6px}#found:empty{display:none}
.kinds{display:flex;gap:6px;overflow-x:auto;margin:0 -12px 10px;padding:0 12px 4px;scrollbar-width:none}.kinds:empty{display:none}.kinds button{flex:none;background:var(--pale);border:3px solid var(--ink);padding:6px 9px;font-size:19px;line-height:1}.kinds button[aria-pressed=true]{background:var(--ink);color:var(--pale)}
.tile.cant{opacity:.45}
.tile .val{background:var(--ink);color:var(--pale);width:max-content;padding:1px 6px;margin-top:3px}

.slots{display:grid;grid-template-columns:minmax(0,1fr) auto minmax(0,1fr);gap:7px;align-items:stretch;margin-bottom:12px}
.vs{align-self:center;font:12px/1 var(--big)}
/* a Game Boy message box: a 9x9 pixel drawing, stretched from its corners */
.slot{border:12px solid transparent;border-image:url("data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' width='9' height='9' shape-rendering='crispEdges'%3E%3Cpath fill='%23dfeba0' d='M2 0h5v1h1v1h1v5h-1v1h-1v1h-5v-1h-1v-1h-1v-5h1v-1h1z'/%3E%3Cpath fill='%230f380f' d='M2 0h5v1h-5zM1 1h1v1h-1zM7 1h1v1h-1zM0 2h1v5h-1zM8 2h1v5h-1zM1 7h1v1h-1zM7 7h1v1h-1zM2 8h5v1h-5zM3 2h3v1h-3zM2 3h1v3h-1zM6 3h1v3h-1zM3 6h3v1h-3z'/%3E%3C/svg%3E") 4 fill/12px stretch;background:none;padding:4px 0 0;display:flex;flex-direction:column;align-items:center;gap:6px;text-align:center;min-width:0;min-height:250px;line-height:1.1}
.slot small{font:9px/1.5 var(--big);letter-spacing:-.5px}
.slot.empty b{font:44px/1 var(--big);margin:auto 0 0}.slot.empty i{font:10px/1 var(--big);margin-bottom:auto;animation:blink 1.6s steps(1) infinite}
@keyframes blink{60%{opacity:0}}
.slot canvas.pal{width:100px;height:100px}#sM canvas.pal{scale:-1 1}
.slot strong{font-weight:400;font-size:22px;overflow-wrap:anywhere}.slot .off{color:#6f8a2c}
.slot .row{width:100%;margin-top:auto;gap:6px}
.mini{background:var(--ink);color:var(--pale);border:0;padding:6px 2px;min-height:40px;font-size:18px}
.btn.big{font:14px/1 var(--big);min-height:58px}
.picking{display:flex;justify-content:space-between;align-items:center;gap:10px;background:var(--ink);color:var(--pale);padding:6px 10px;margin-bottom:12px}.picking .link{color:inherit;padding:4px 0}
.scene{display:grid;gap:10px}
.side{display:grid;grid-template-columns:minmax(0,1fr) 112px;gap:10px;align-items:end}
.side.me{grid-template-columns:112px minmax(0,1fr)}
.pv canvas{width:112px;height:112px}
.pv{position:relative}.pv canvas+canvas{position:absolute;inset:0}
#mPic{scale:-1 1}
.pv canvas:first-child{transition:opacity .3s,translate .6s}
.dim{opacity:.4}
@media(max-width:345px){.side{grid-template-columns:1fr 88px}.side.me{grid-template-columns:88px 1fr}.pv canvas{width:88px;height:88px}}

.box{border:3px solid var(--ink);padding:7px 8px;min-width:0}
.who{display:flex;justify-content:space-between;align-items:center;gap:6px}
.box.mine{background:var(--pale)}   /* pale = yours, like your attack buttons */
.tab{display:inline-block;padding:6px 7px 5px;font:9px/1 var(--big);box-shadow:inset 0 0 0 2px var(--ink)}.tab i{display:none;font-style:normal}
.tab.now{background:var(--ink);color:var(--pale)}.tab.now i{display:inline;animation:blink 1.6s steps(1) infinite}
.box b{min-width:0;font:400 22px/1 var(--txt);display:block;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
.bar{height:12px;border:2px solid var(--ink);margin:6px 0 4px;background:var(--pale)}
.bar i{display:block;height:100%;background:var(--ink);transition:width .7s steps(14)}
.sym{width:17px;height:17px;flex:none;display:inline-block;vertical-align:-3px}
.typ{background:none;border:0;padding:4px;margin:-4px;line-height:0}
.chips{display:flex;flex-wrap:wrap;gap:4px 6px}.chips:not(:empty){margin-top:6px}
.chip{display:inline-flex;align-items:center;gap:4px;border:0;background:none;padding:2px 6px;font-size:18px;line-height:1.1;white-space:nowrap}
.on{background:var(--ink);color:var(--pale)}.off{color:var(--fade)}.chip.off{padding-left:0}
.nums{display:flex;justify-content:space-between;gap:6px;font-size:18px;line-height:1}
.pips{letter-spacing:1px}
.gone{translate:0 40px;opacity:0}
.say{border:4px double var(--ink);background:var(--pale);padding:9px 11px;min-height:66px;font-size:22px;line-height:1.15}
.moves{display:grid;grid-template-columns:1fr 1fr;gap:8px}
.move{background:var(--pale);border:3px solid var(--ink);padding:7px 9px;text-align:left;min-height:62px;line-height:1.05;min-width:0;overflow-wrap:anywhere}
.move{display:flex;flex-direction:column;justify-content:space-between}
.move small{display:flex;flex-wrap:wrap;justify-content:space-between;align-items:center;gap:3px 6px;font-size:18px;margin-top:4px}
.dmg{display:inline-flex;align-items:center;gap:4px;margin-left:auto;white-space:nowrap}.dmg.on{padding:2px 6px}
.move:disabled{cursor:default;opacity:.6}
.moves.wait .move{background:none;border-color:var(--fade);color:var(--fade);opacity:1}.moves.wait .sym{opacity:.6}
.move.poor{background:none;border-color:var(--fade);color:var(--fade);opacity:1}.need{color:var(--ink);font-size:17px}.also{font-size:17px;line-height:1}
details{border-top:2px solid var(--ink)}summary{cursor:pointer;font-size:20px;padding:8px 0}
.foot{display:flex;flex-wrap:wrap;justify-content:space-between;align-items:baseline;border-top:2px solid var(--ink)}.foot>details{border:0}.foot>details[open]{flex-basis:100%}.foot .link{padding:8px 0}
.drops details{margin-left:12px}.drops details:first-of-type{border-top:0}.drops ul{margin:0 0 10px;padding-left:18px;font-size:19px}.drops li{margin-bottom:4px}
.legend{display:grid;grid-template-columns:1fr 1fr;gap:6px 8px;font-size:18px;margin-bottom:10px}.legend h3{grid-column:1/-1;font:400 18px/1 var(--txt);margin:4px 0 0;text-decoration:underline}
.log:empty::before{content:"Nothing yet."}
.tick{display:flex;align-items:center;gap:10px;font-size:20px}.tick input{appearance:auto;-webkit-appearance:auto;width:26px;min-height:26px;flex:none;accent-color:var(--ink)}
input[type=range]{appearance:auto;-webkit-appearance:auto;padding:0;border:0;background:none;accent-color:var(--ink)}
.log{list-style:none;margin:0;padding:0;font-size:18px;max-height:180px;overflow:auto}

dialog{border:0;padding:0;background:var(--lcd);color:var(--ink);width:min(456px,100vw - 16px);max-height:calc(100dvh - 16px);box-shadow:0 0 0 4px var(--ink)}
dialog::backdrop{background:rgba(35,38,94,.75)}
.sheet{padding:14px}
.top{display:flex;justify-content:space-between;gap:12px;align-items:flex-start;margin-bottom:10px}
.top h2{margin:0;overflow-wrap:anywhere}
.price{background:var(--ink);color:var(--pale);padding:6px 9px;text-align:right;flex:0 0 auto}
.price b{font:14px/1.3 var(--big);letter-spacing:-1px;display:block}.price small{font-size:15px;color:var(--lcd);line-height:1;display:block}
.look{display:grid;grid-template-columns:136px 1fr;gap:12px;align-items:start}
.oled{background:#000;padding:6px;border-radius:4px;width:100%}
.oled canvas{width:100%;height:auto}
.cap{font-size:16px;margin:4px 0 0}
.facts{margin:10px 0;padding:0;list-style:none;font-size:19px}
.facts li{display:flex;justify-content:space-between;gap:10px;border-top:2px solid var(--mid);padding:4px 0}
#toast{position:fixed;left:12px;right:12px;bottom:calc(16px + env(safe-area-inset-bottom));margin:auto;max-width:440px;background:var(--ink);color:var(--pale);padding:12px 14px;z-index:9}
progress{width:100%;height:18px;accent-color:var(--ink)}
[hidden]{display:none!important}
/* phones up to about 800 high: a battle fits without scrolling */
@media(max-height:830px){.shell{padding:8px 8px calc(8px + env(safe-area-inset-bottom))}nav{padding:4px 0 8px}nav [data-go],#snd{min-height:42px}.bezel{padding:10px}main{padding:9px 10px}
 .scene{gap:7px}.box{padding:5px 8px}.bar{margin:4px 0 3px}.tab{padding:5px 7px 4px}.chips{margin-top:3px}.say{padding:6px 10px;min-height:58px;font-size:21px}.move{min-height:54px;padding:5px 9px}.moves{gap:6px}summary{padding:6px 0}.foot .link{padding:6px 0}}
@media(prefers-reduced-motion:reduce){.slot.empty i,.tab.now i{animation:none}.bar i,.pv canvas:first-child{transition:none}}
</style>
<script id="lettering">try{if(localStorage.fonts)document.head.appendChild(document.createElement('style')).textContent=localStorage.fonts}catch(e){}</script></head><body>
<div class="shell">
<header><h1>POK&Eacute;CARD<br>BATTLE</h1><div id="worth" aria-live="polite"><small>&nbsp;</small><b>&nbsp;</b></div></header>
<nav aria-label="Main"><button data-go="battle">Battle</button><button data-go="cards">Cards</button><button id="snd"></button><button data-go="more">More</button></nav>
<div class="bezel"><main>

<div class="picking" id="pickBar" hidden><span id="pickText"></span><button class="link" id="pickStop">Cancel</button></div>
<section id="t-battle">
 <div id="noBattle"><h2>Set up a battle</h2>
  <div class="slots"><div id="sM"></div><div class="vs" aria-hidden="true">VS</div><div id="sO"></div></div>
  <button class="btn big" id="fightBtn">Fight!</button>
  <p id="needs" style="margin:10px 0 0;text-align:center" aria-live="polite"></p></div>
 <div id="fight" class="scene" hidden>
  <div class="side opp"><div><span class="tab" id="oTab"><i aria-hidden="true">&#9654;</i> RIVAL</span><div class="box"><div class="who"><b id="oName"></b><button class="typ" id="oType"></button></div><div class="bar"><i id="oBar"></i></div><div class="nums"><span id="oHp"></span><span class="pips" id="oEn"></span></div><div class="chips" id="oWhy"></div></div></div><div class="pv"><canvas id="oPic" width="50" height="50"></canvas><canvas id="oFx" width="50" height="50"></canvas></div></div>
  <div class="side me"><div class="pv"><canvas id="mPic" width="50" height="50"></canvas><canvas id="mFx" width="50" height="50"></canvas></div><div><span class="tab" id="mTab"><i aria-hidden="true">&#9654;</i> YOU</span><div class="box mine"><div class="who"><b id="mName"></b><button class="typ" id="mType"></button></div><div class="bar"><i id="mBar"></i></div><div class="nums"><span id="mHp"></span><span class="pips" id="mEn"></span></div><div class="chips" id="mWhy"></div></div></div></div>
  <div class="say" id="say" aria-live="polite"></div>
  <div class="moves" id="moves"></div>
  <div class="stack" id="after" hidden><button class="btn" id="again">Rematch</button><button class="btn alt" id="newOpp">New rival</button><button class="btn alt" id="newBattle">New battle</button></div>
  <div class="foot"><details class="drops"><summary>Help and log</summary>
  <details><summary>Symbols</summary><div class="legend" id="legend"></div></details>
  <details><summary>How to play</summary><ul>
   <li>Get the other Pok&eacute;mon's HP down to 0 to win.</li>
   <li>&#9679; is energy. You both gain 1 a turn, and attacks spend it.</li>
   <li><b>Charge</b> skips your attack for 1 extra energy.</li>
   <li><b>Weak</b> and <b>resists</b> are about the attacker's type. Weak usually means double damage. Resists means less.</li>
   <li>A + attack can do more, and a &times; attack can hit several times. Under its name it says why: coins, or energy. If it doesn't, it's down to luck.</li>
   <li>Moves with no damage heal, add energy, or stop the other one: asleep, paralysed, confused or blocked means it misses a turn. Poison and burns hurt after every turn, yours and your rival's. If both are knocked out together, it's a draw.</li>
   <li>Some attacks do something else too, or have a price, such as hurting itself. <b>Heads</b> and <b>tails</b> mean a coin decides.</li></ul></details>
  <details><summary>Battle log</summary><ol class="log" id="log"></ol></details></details>
  <button class="link" id="quit">Leave this battle</button></div>
 </div>
</section>

<section id="t-add" hidden>
 <button class="link" id="back">&lsaquo; Back</button>
 <h2 id="addTitle">Add a card</h2>
 <p id="addNote" hidden>This one is just for the battle. It won't be added to your collection unless you ask.</p>
 <form id="find"><label for="nm">Name, plus corner number if needed</label><input id="nm" autocomplete="off" autocorrect="off" autocapitalize="off" spellcheck="false" placeholder="Pikachu" enterkeyhint="search">
 <div class="row tight"><input id="num" inputmode="numeric" autocomplete="off" autocapitalize="characters" aria-label="Number from the corner of the card" placeholder="No. 58"><span aria-hidden="true">/</span><input id="tot" inputmode="numeric" autocomplete="off" autocapitalize="characters" aria-label="Out of" placeholder="102"><button type="button" class="mini" id="letters" aria-label="Letters in the number" aria-pressed="false">ABC</button></div>
 <button hidden></button></form>
 <p id="found" aria-live="polite"></p><div class="kinds" id="kinds"></div>
 <select id="inSet" aria-label="Which set" hidden></select><div class="grid" id="hits"></div>
 <button class="btn alt" id="more" style="margin-top:12px" hidden>Show more</button>
</section>

<section id="t-cards" hidden>
 <h2>My collection</h2>
 <button class="btn" data-go="add" style="margin-bottom:10px">Add a card</button>
 <div class="row" id="cardTools"><input id="filter" aria-label="Filter by name" placeholder="Filter by name" autocomplete="off"><select id="sort" aria-label="Sort by"><option value="new">Newest</option><option value="val">Value</option><option value="name">Name</option><option value="win">Wins</option></select></div>
 <p id="cardsMsg" style="margin-top:10px"></p><div class="grid" id="mine"></div>
</section>

<section id="t-more" hidden>
 <h2>Backup</h2>
 <p>Your rival looks after your cards. Save a copy to your phone now and then.</p>
 <div class="stack"><button class="btn" id="backup">Back up to a file</button><button class="btn alt" id="restore">Restore from a file</button>
 <input type="file" id="file" accept=".json,application/json" hidden></div>
 <h2 style="margin-top:20px">Prices</h2><p>Prices are Cardmarket's typical selling price, turned into pounds. Condition and grading can change the value a lot.</p>
 <button class="btn alt" id="reprice">Update all prices</button>
 <h2 style="margin-top:20px">Battle</h2><label class="tick"><input type="checkbox" id="hints">Show weak, resists and real damage</label>
 <label for="pool" style="margin-top:10px">Random cards come from</label><select id="pool"><option value="all">The Pok&eacute;card universe</option><option value="mine">My collection</option></select>
 <h2 style="margin-top:20px">Sound</h2><label class="tick"><input type="checkbox" id="sound">Sound effects</label>
 <label for="vol" style="margin-top:10px">Volume</label><input type="range" id="vol" min="5" max="100" step="5">
 <h2 style="margin-top:20px">Your ESP</h2><p id="info"></p><a href="/setup" style="color:inherit">Change Wi-Fi</a>
 <button class="btn alt" id="full" style="margin-top:20px" hidden>Full screen</button>
</section>
</main></div>
</div>
<dialog id="sheet"></dialog><dialog id="ask"></dialog><div id="toast" role="alert" hidden></div>

<script>
const $=id=>document.getElementById(id);
const el=(tag,props={},...kids)=>{const e=document.createElement(tag);for(const[k,v]of Object.entries(props))k in e?e[k]=v:e.setAttribute(k,v);e.append(...kids.filter(k=>k!=null));return e};
const sleep=ms=>new Promise(r=>setTimeout(r,ms));
const SIZE=48,ROW=SIZE/8,ART='https://assets.tcgdex.net/en/';
const STEP={say:500,fx:2000,fade:300,blow:1300,shake:1100};   // same as the board (MS_SAY, MS_FX, MS_FADE, MS_BLOW, MS_SHAKE)
const money=p=>p?'\u00a3'+(p/100).toLocaleString('en-GB',{minimumFractionDigits:2,maximumFractionDigits:2}):'\u00a3 ?';
let state=null,mine=[],tab='battle',busy=false;

// ---- small helpers ----
let toastT;function toast(m){$('toast').textContent=m;$('toast').hidden=false;clearTimeout(toastT);toastT=setTimeout(()=>$('toast').hidden=true,4500)}
const guard=f=>async(...a)=>{try{return await f(...a)}catch(e){console.error(e);toast(e.message||String(e))}};
async function pool(list,n,f){const out=[];let i=0;await Promise.all(Array.from({length:Math.min(n,list.length)},async()=>{while(i<list.length){const k=i++;out[k]=await f(list[k],k)}}));return out}
async function api(path,body){
  // Poor Wi-Fi loses replies, so ask again quietly. Safe for every request: moves are numbered.
  let r,j,tries=0;for(;;){try{r=await fetch(path,{signal:AbortSignal.timeout(10000),cache:'no-store',...(body===undefined?{}:{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(body)})});j=await r.json();break}
    catch{if(++tries>=5)throw new Error("Lost touch with your rival. Check it has power and is connected to the Wi-Fi.");if(tries===3)toast('Slow Wi-Fi. Still trying...');await sleep(250*tries)}}
  if(tries&&r.status===404&&path.endsWith('/delete'))return{};   // the first go worked, only its reply was lost
  if(!r.ok||j.error)throw new Error(j.error||`Something went wrong (${r.status}). Try again, or restart your rival by unplugging it.`);return j}
function ask(title,text,...buttons){return new Promise(done=>{const d=$('ask');d.replaceChildren(el('div',{className:'sheet'},el('h2',{},title),el('p',{},text),el('div',{className:'stack'},...buttons.map(([label,value],i)=>el('button',{className:'btn'+(i?' alt':''),onclick:()=>{d.close(value)}},label)))));d.returnValue='';d.onclose=()=>done(d.returnValue);d.showModal()})}

// ---- card database ----
async function tcg(path){let r;try{r=await fetch('https://api.tcgdex.net/v2/en/'+path)}catch{throw new Error("Can't reach the card database. Does this phone have internet?")}
  if(r.status===404)return null;if(!r.ok)throw new Error('The card database is having trouble ('+r.status+')');return r.json()}
let setsP=null;
function sets(){return setsP||(setsP=(async()=>{const[all,pocket]=await Promise.all([tcg('sets'),tcg('series/tcgp').catch(()=>null)]);
  const digital=new Set((pocket?.sets||[]).map(s=>s.id));return new Map(all.filter(s=>!digital.has(s.id)).map(s=>[s.id,s]))})().catch(e=>{setsP=null;throw e}))}
const tidy=s=>s.trim().toUpperCase().replace(/^0+(?=\d)/,'');
const setId=id=>id.slice(0,id.lastIndexOf('-'));

// ---- the card list: every card's name and number, kept on the phone so searching is instant ----
const plain=s=>s.normalize('NFD').replace(/[\u0300-\u036f]/g,'').toLowerCase().replace(/\u2640/g,' f ').replace(/\u2642/g,' m ').replace(/[\u2606\u2605]/g,' star ').replace(/\u03b4/g,' delta ').replace(/\u25c7/g,' prism ').replace(/['\u2019.]/g,'').replace(/[^a-z0-9]+/g,' ').trim();
const squash=s=>plain(s).replace(/ /g,'');
let listP=null;
// Kept as one line of text a set, about 0.5 MB in all: [id, name, how many cards, series, "number|name" lines]. A "-" means no picture
async function fetchList(){const[all,cards]=await Promise.all([sets(),tcg('cards')]),by=new Map();
  for(const c of cards){const s=setId(c.id);if(all.has(s))(by.get(s)||by.set(s,[]).get(s)).push(c)}
  const list=[...all.values()].filter(s=>by.has(s.id)).map(s=>{const l=by.get(s.id);return[s.id,s.name,s.cardCount.official,(l.find(c=>c.image)?.image||'').replace(ART,'').split('/')[0],l.map(c=>(c.image?'+':'-')+c.localId+'|'+c.name).join('\n')]});
  try{localStorage.cardList=JSON.stringify({at:Date.now(),list})}catch(e){console.warn('No room to keep the card list',e)}
  return list}
function unpackList(list){const names=new Map(),out=[];
  list.forEach(([id,setName,size,series,lines],age)=>{const setKey=plain(setName);for(const l of lines.split('\n')){const i=l.indexOf('|'),localId=l.slice(1,i),name=l.slice(i+1);let k=names.get(name);if(!k){const w=plain(name);names.set(name,k={name,words:' '+w+' ',key:w.replace(/ /g,'')})}
    out.push({id:id+'-'+localId,localId,name,k,setName,setKey,size,age,image:l[0]==='+'?`${ART}${series}/${id}/${localId}`:''})}});
  return{cards:out,names:[...names.values()]}}
function cardList(){return listP||(listP=(async()=>{let old=null;try{old=JSON.parse(localStorage.cardList)}catch{}
  if(old?.list?.length){if(Date.now()-old.at>3*864e5)fetchList().then(l=>listP=Promise.resolve(unpackList(l))).catch(()=>{});return unpackList(old.list)}
  return unpackList(await fetchList())})().catch(e=>{listP=null;throw e}))}
// How many letters differ, up to a limit. For spelling mistakes
function slip(a,b,max){if(Math.abs(a.length-b.length)>max)return 9;let p=Array.from({length:b.length+1},(_,i)=>i),pp;for(let i=1;i<=a.length;i++){const r=[i];let low=i;for(let j=1;j<=b.length;j++){r[j]=Math.min(p[j]+1,r[j-1]+1,p[j-1]+(a[i-1]!==b[j-1]));if(i>1&&j>1&&a[i-1]===b[j-2]&&a[i-2]===b[j-1])r[j]=Math.min(r[j],pp[j-2]+1);low=Math.min(low,r[j])}if(low>max)return 9;pp=p;p=r}return p[b.length]}
function search({cards,names},text,num,tot){
  const both=text.match(/([a-z]*\d+[a-z]*)\s*\/\s*([a-z]*\d+)/i);if(both){text=text.replace(both[0],' ');num=num||both[1];tot=tot||both[2]}
  num=tidy(num);tot=tidy(tot);const words=plain(text).split(' ').filter(Boolean),whole=words.join(''),score=new Map();let near=false;
  if(!whole&&!num)return{hits:[],near};
  const has=(k,w)=>w.length>2?k.key.includes(w):k.words.includes(' '+w+' ');
  const rate=k=>!whole||k.key===whole?0:k.key.startsWith(whole)?1:k.key.includes(whole)&&whole.length>2?2:words.every(w=>has(k,w))?3:9;
  for(const k of names)score.set(k,rate(k));
  let hits=[];
  for(const c of cards){let r=score.get(c.k);
    if(r===9&&words.length>1){const left=words.filter(w=>!has(c.k,w));if(left.length<words.length&&left.every(w=>c.setKey.includes(w)||tidy(c.localId)===w.toUpperCase()))r=4}   // "pikachu base", "pikachu 58"
    if(r<9)hits.push([r,c])}
  if(!hits.length&&whole.length>3){const max=whole.length>6?2:1,ok=new Set(names.filter(k=>[k.key,k.words.trim().split(' ')[0]].some(x=>x.length>3&&slip(whole,x,max)<=max)));hits=cards.filter(c=>ok.has(c.k)).map(c=>[5,c]);near=hits.length>0}
  if(num)hits=hits.filter(([,c])=>tidy(c.localId)===num);
  const size=tot.match(/\d+/);if(size){const m=hits.filter(([,c])=>c.size===+size[0]);if(m.length||/^\d+$/.test(tot)&&/^\d+$/.test(num))hits=m}
  return{hits:hits.sort((a,b)=>a[0]-b[0]||a[1].k.key.length-b[1].k.key.length||b[1].age-a[1].age).map(h=>h[1]),near}}

// ---- prices ----
let ratesP=null;
function rates(){return ratesP||(ratesP=(async()=>{const day=new Date().toISOString().slice(0,10);let old=null;try{old=JSON.parse(localStorage.rates)}catch{}
  if(old?.day===day)return old;
  try{const get=async b=>(await(await fetch('https://api.frankfurter.dev/v1/latest?symbols=GBP&base='+b)).json()).rates.GBP;const[EUR,USD]=await Promise.all([get('EUR'),get('USD')]);
    const r={day,EUR,USD};try{localStorage.rates=JSON.stringify(r)}catch{}return r}
  catch{ratesP=null;return old||{EUR:0,USD:0}}})())}
function variants(c){
  let v=(c.variants_detailed||[]).map(v=>({type:v.type,label:[...(v.stamp||[]),v.subtype,v.foil&&v.foil+' foil',v.type==='reverse'?'reverse holo':v.type].filter(Boolean).join(', ').replace(/-/g,' '),pricing:v.pricing||null,first:(v.stamp||[]).some(s=>/1st/.test(s))}));
  if(!v.length)v=[['normal','normal'],['holo','holo'],['reverse','reverse holo'],['firstEdition','1st edition']].filter(([k])=>c.variants?.[k]).map(([type,label])=>({type,label,pricing:c.pricing,first:type==='firstEdition'}));
  if(!v.length)v=[{type:'normal',label:'normal',pricing:c.pricing}];
  if(!v.some(x=>x.pricing))v.forEach(x=>x.pricing=c.pricing);   // often only priced for the card as a whole
  const seen=new Set();return v.filter(x=>!seen.has(x.label)&&seen.add(x.label))}
async function pence(v){const p=v.pricing;if(!p)return 0;const r=await rates(),cm=p.cardmarket||{},tp=p.tcgplayer||{};
  const eur=v.type==='reverse'?cm['trend-holo']||cm['avg30-holo']||cm.trend:cm.trend||cm.avg30||cm.avg;
  if(eur&&r.EUR)return Math.round(eur*r.EUR*100);
  const keys=v.type==='reverse'?['reverse-holofoil']:v.first?['1st-edition-holofoil','1st-edition']:['normal','holofoil','unlimited-holofoil','unlimited'];
  for(const k of keys){const usd=tp[k]?.marketPrice;if(usd&&r.USD)return Math.round(usd*r.USD*100)}return 0}

// ---- turning a database card into a battle card ----
// Knocked out at once (12, perhaps if every coin is heads), at the end of its next turn (13),
// only with this much HP or less left (14), or only if asleep, poisoned and so on (15, amount 1 = only asleep)
function finishes(t){const them="(?:the defending pokemon|your opponent's active pokemon|that pokemon)";let m=t.match(/knock out (?:each|1|one) of your opponent's pokemon [^.]*?(\d+) hp or less remaining/)||t.match(/if your opponent's active pokemon has (\d+) hp or less remaining, it is knocked out/);if(m)return{effect:14,flip:0,amount:+m[1]};
  if((m=t.match(/if (?:the defending pokemon|your opponent's active pokemon) is (asleep|affected by a special condition)\b[^.]* is knocked out/)))return{effect:15,flip:0,amount:m[1]==='asleep'?1:0};
  m=t.match(new RegExp('(?:^|\\. ?)([^.]*'+them+' (is|will be) knocked out)'));if(!m)return null;
  if(/at the end of your opponent's next turn/.test(m[1]))return{effect:13,flip:/if heads/.test(m[1])?1:0,amount:0};
  if(/^\s*if (?!heads|both of them are heads|all of them are heads)/.test(m[1]))return null;
  const n=+(t.match(/flip (\d) coins/)?.[1]||1),flip=/heads/.test(m[1])?1:0;return{effect:12,flip,amount:flip&&n>1?n:0}}
// "Put 12 damage counters on that Pokemon instead of 1", unless it depends on something
function venom(t){for(const s of t.split('.')){if(/^\s*if /.test(s))continue;const m=s.match(/(?:put|place) (\d+) damage counters [^.]*instead of 1/)||s.match(/takes (\d+)0 poison damage/);if(m)return m[1]*10}return 10}
// What an attack with no damage number really does, read from its text. Same list as Effect in pokecard-battle.ino:
// 1 heal, 2 energy, 3 asleep, 4 paralysed, 5 confused, 6 blocked, 7 poisoned, 8 burned, 12 knocked out, 13 doomed, 14 and 15 knocked out if it's weak enough
function special(text,cost){
  const t=(text||'').toLowerCase().normalize('NFD').replace(/[\u0300-\u036f]/g,'').replace(/\u2019/g,"'").replace(/<[^>]*>|\([^)]*\)/g,' '),has=r=>r.test(t);let m;
  const flip=has(/flip (a|2|3) coins?/)&&has(/if (heads|tails, this attack does nothing|either|both)/)?1:0,each=has(/for each|times the/),ready=n=>({effect:2,flip:0,amount:cost+n});
  if((m=finishes(t)))return m;
  if((m=t.match(/does (\d+) (?:more )?damage (?:times|for each|to (?!itself|this|your|each of your (?!opponent)|1 of your (?!opponent)))/)||t.match(/(\d+) damage to (?:each of |1 of |2 of |one of )?your opponent's/)||t.match(/\bdo (\d+) damage to (?:it|that)\b/)))return{damage:+m[1],kind:each?2:0};
  if((m=t.match(/(?:put|place) (?:up to )?(\d+|an?) damage counters? on (?!this|your (?!opponent)|1 of your (?!opponent)|each of your (?!opponent)|itself)/)||t.match(/move (\d+|an?) damage counters? from [^.]* to (?:the defending|1 of your opponent|your opponent)/)))return{damage:(+m[1]||1)*10,kind:each?2:0};
  if((m=t.match(/heal (\d+|all)/)))return{effect:1,flip,amount:+m[1]||999};
  if((m=t.match(/remove (?:up to )?(\d+|all|any number|an?) (?:of )?damage counters?/)))return{effect:1,flip,amount:/^a(ll|ny)/.test(m[1])?999:(+m[1]||1)*10};
  const them=t.split('.').filter(x=>/defending|opponent|both|that pokemon/.test(x)&&/now|make/.test(x)).join('.');
  for(const[r,effect]of[[/paralyzed/,4],[/asleep/,3],[/confused/,5],[/poisoned/,7],[/burned/,8]])if(r.test(them))return{effect,flip,amount:effect===7?venom(t):effect===8?20:0}
  if(has(/next turn|during your opponent/)){if(has(/can't (attack|use)|prevent (all|any)|takes? no damage|does nothing/))return{effect:6,flip,amount:0};if(has(/less damage|reduced by|damage is reduced/))return{effect:6,flip:1,amount:0};if(has(/more damage|base damage/))return ready(2)}
  if(has(/energy/)&&has(/attach|move[^.]*energy|gain[^.]*energy/)&&!has(/discard[^.]*opponent/))return ready(has(/up to [2-9]|any number|as many|each of|\b[2-5]\b[^.]*energy|energy cards/)?2+!has(/each of/):2);
  return ready(1)}   // needs a deck, a bench or something else we don't have: get ready for the next attack instead
// What an attack does besides its damage: one effect, the most important first. See Effect in pokecard-battle.ino:
// 1 heals itself, 3-8 as in special(), 9 hurts itself, 10 uses up all its energy, 11 has to rest next turn.
// flip: 1 = only on heads, 2 = the whole attack does nothing on tails, 3 = only on tails
function extra(text){
  const t=(text||'').toLowerCase().normalize('NFD').replace(/[\u0300-\u036f]/g,'').replace(/\u2019/g,"'").replace(/<[^>]*>|\([^)]*\)/g,' ');let m;
  const S=t.split('.').map(x=>x.trim()).filter(Boolean),fails=/if tails, this attack does nothing|if tails, [^.]*this attack does nothing/.test(t),coin=/flip a coin|if heads|if tails/.test(t);
  const flipFor=s=>fails?2:!coin?0:/\bif tails/.test(s)?3:/\bif heads/.test(s)||S[S.indexOf(s)-1]&&/if heads/.test(S[S.indexOf(s)-1])?1:0;
  const sure=s=>!/^if (?!heads|tails)|\bif (this|the|your|you|that|it|there|either|both)\b|\b(by|from) (?!attacks|that|this)[\w-]+ pokemon|if that damage|unless|until your opponent|you may discard/.test(s);   // only what the game can judge
  const out=(effect,s,amount=0)=>({effect,flip:flipFor(s),amount});
  if((m=finishes(t)))return m;
  for(const s of S){if(!sure(s)||!/(is|are) now/.test(s))continue;const them=/defending|opponent|both|that pokemon/.test(s.split(/(is|are) now/)[0])||/^(if heads, |if tails, )?it is now/.test(s);
    for(const[r,e]of[[/paralyzed/,4],[/asleep/,3],[/confused/,5],[/poisoned/,7],[/burned/,8]])if(r.test(s)){if(!them){if(e<6)return out(11,s);continue}
      return out(e,s,e===7?venom(t):e===8?20:0)}}
  for(const s of S)if(sure(s)&&(m=s.match(/does (\d+) damage to itself/)||s.match(/put (\d+) damage counters? on (?:this pokemon|itself)/)))return out(9,s,/counter/.test(m[0])?m[1]*10:+m[1]);
  for(const s of S)if(sure(s)&&/discard all [^.]*energy/.test(s)&&!/defending|opponent|your hand|your deck/.test(s)&&/attached to|from/.test(s))return out(10,s);
  for(const s of S)if(sure(s)&&/can't (attack|use)/.test(s)&&/next turn/.test(s)){if(/defending|opponent|that pokemon/.test(s))return out(6,s);if(/your next turn/.test(s))return out(11,s,/can't use(?! attacks| any)/.test(s)?1:0)}
  for(const s of S)if(sure(s)&&/prevent all/.test(s)&&/opponent's next turn/.test(t))return out(6,s);
  for(const s of S)if(sure(s)&&/this pokemon|itself|from it|remove/.test(s)&&(m=s.match(/heal (\d+|all) damage/)||s.match(/remove (\d+|all) damage counters?/)))return out(1,s,m[1]==='all'?999:/counter/.test(m[0])?m[1]*10:+m[1]);
  return fails?{effect:0,flip:2,amount:0}:null}
// Damage that grows, read from an attack's text. by says what it grows with:
// 1 so many coins, 2 coins until one is tails, 3 a coin for each of its energy, 4 each of its energy,
// 5 each of its energy left after paying, 6 each of the other side's energy, 7 each energy on both sides.
// per = damage for each one, count = how many coins, cap = the most it can add
const lower=t=>(t||'').toLowerCase().normalize('NFD').replace(/[\u0300-\u036f]/g,'').replace(/\u2019/g,"'").replace(/<[^>]*>|\([^)]*\)/g,' ').replace(/\s+/g,' ');
const howMany=w=>({a:1,an:1,one:1,two:2,three:3,four:4,five:5})[w]||+w||0;
// Our energy has no type, so a type is taken to match on your own side. Only plain "energy" is counted on the other side.
const ENERGY=/^(?:basic )?(?:(?:grass|fire|water|lightning|psychic|fighting|darkness|metal|fairy|dragon|colorless|\{[a-z]\}) )?$/;
const ownEnergy=(adj,who)=>ENERGY.test(adj)&&!/^(?:the defending|your opponent|each|any|1 of|2 of|both|your |all pokemon|that|them|it )/.test(who);
function grows(text){const t=lower(text),S=t.split('.').map(x=>x.trim());let m;
  const cap=+(t.match(/can't (?:add|do) more than (\d+) (?:more )?damage/)?.[1]||0),found=(by,per,more,count=0)=>({by,count,per,...(cap?{cap}:{}),more});
  for(const s of S){if(/benched/.test(s))continue;
    if((m=s.match(/does (?:\d+ damage (?=plus ))?(plus )?(\d+) (more )?(?:damage )?(?:for each|(?:times|multiplied by) the number of) heads/)||s.match(/^if heads, [^,;]*?does (?:\d+ damage )?(plus )?(\d+) (more )damage/))){const n=+m[2],more=!!(m[1]||m[3]);
      const each=t.match(/flip a coin for each ([^.]*?)energy (?:cards? )?attached to ([^.]*)/),coins=howMany(t.match(/flip (\w+) coins?/)?.[1]);
      if(/until you get tails/.test(t))return found(2,n,more);
      if(/flip a coin for each/.test(t))return each&&ownEnergy(each[1],each[2])?found(3,n,more):null;
      return coins?found(1,n,more,coins):null}
    if(/^if /.test(s))continue;
    if((m=s.match(/does (?:\d+ damage (?=plus ))?(plus )?(\d+) (more )?damage (?:for each|(?:times|multiplied by) the (?:amount|number) of) ([^.]*?)energy (?:cards? )?attached to (.*)/))){const[,plus,n,also,adj,who]=m,more=plus||also;
      if(/^both active/.test(who))return adj?null:found(7,+n,!!more);
      if(/^(?:the defending pokemon|your opponent's active pokemon|all of your opponent's pokemon)/.test(who))return adj?null:found(6,+n,!!more);
      return ownEnergy(adj,who)?found(/not used to pay/.test(who)?5:4,+n,!!more):null}}
  return null}
// Energy it uses up as well as its cost. on: 0 = always, 1 = heads, 3 = tails
function burnsUp(text){for(const s of lower(text).split('.')){
  const m=s.trim().match(/^(?:if (heads|tails), )?discard (an?|\d+|two|three) ([^.]*?)energy (?:cards? )?(?:attached to|from) (.*)/);
  if(m&&ownEnergy(m[3],m[4])&&!/unless|if you/.test(s))return{uses:howMany(m[2]),...(m[1]?{usesOn:m[1]==='heads'?1:3}:{})}}return null}
// In a word or two. For an attack with damage, this goes under its name
const EFFECT=['heals','heals','','sleep','paralyse','confuse','block','poison','burn','hurts itself','uses all its energy','then rests','KO','KO next turn','KO','KO'];
const FLIP=['','heads: ','fails on tails','tails: '];
function growth(a){const n=(a.kind===1?'+':'')+a.per;return!a.by?'':(a.by===1?a.count===1&&a.kind===1?'heads: '+n:`${a.count} coin${a.count>1?'s':''}, ${n} each`:['','','flips until tails, '+n+' each','a coin for each \u25cf, '+n+' each',n+' for each \u25cf',n+' for each spare \u25cf',n+' for each rival \u25cf',n+' for each \u25cf on both'][a.by])+(a.cap?`, up to +${a.cap}`:'')}
const costsMore=a=>a.uses?FLIP[a.usesOn||0]+`uses ${a.uses} more \u25cf`:'';
const also=a=>[growth(a),alsoDoes(a),costsMore(a)].filter(Boolean).join(', ');
function alsoDoes(a){if(a.effect===14)return`if it has ${a.amount} HP or less left`;if(a.effect===15)return a.amount?"if it's asleep":"if it's asleep, poisoned or similar";if(!a.damage||!(a.effect||a.flip))return'';const w=!a.effect?'':a.effect===1?'heals '+(a.amount>998?'fully':a.amount):a.effect===9?'hurts itself '+a.amount:a.effect===11&&a.amount?'not twice in a row':EFFECT[a.effect];return FLIP[a.flip||0]+(a.flip===2&&w?', '+w:w)}
const does=a=>a.damage?a.damage+['','+','\u00d7'][a.kind]:(a.flip?a.effect===12&&a.amount>1?a.amount+' heads: ':'heads: ':'')+(a.effect===2?`+${a.amount} \u25cf`:a.effect===1&&a.amount?'heals '+(a.amount>998?'all':a.amount):EFFECT[a.effect||0]);
function toBattle(c){
  let attacks=(c.attacks||[]).map(a=>{const s=String(a.damage??''),n=parseInt(s)||0;const cost=(a.cost||[]).length;return{name:a.name||'Attack',cost,damage:n,kind:!n?3:/[x\u00d7]/i.test(s)?2:s.includes('+')?1:0,...(n?extra(a.effect):special(a.effect,cost)),...burnsUp(a.effect)}}).slice(0,4);
  c.attacks?.slice(0,4).forEach((a,i)=>{const b=attacks[i],g=b.damage&&grows(a.effect);if(g){const{more,...rest}=g;Object.assign(b,rest,{kind:more?1:2})}});
  const hp=+c.hp||0;
  if(hp&&!attacks.some(a=>a.damage))attacks=[...attacks.slice(0,3),{name:'Tackle',cost:1,kind:0,damage:10}];
  const w=c.weaknesses?.[0],r=c.resistances?.[0],w2=c.weaknesses?.[1]?.type,r2=c.resistances?.[1]?.type,t2=c.types?.[1],num=s=>parseInt(String(s||'').replace(/\D/g,''))||0;
  const off=c.set?.cardCount?.official;
  return{id:c.id,name:c.name,set:c.set?.name||c.setName||'',number:/^\d+$/.test(c.localId)&&off?+c.localId+'/'+off:String(c.localId),img:(c.image||'').replace(ART,''),type:c.types?.[0]||'',hp,dex:c.dexId?.[0]||0,
    weakType:w?.type||'',weakVal:num(w?.value)||(w?2:0),weakMul:/^\+/.test(w?.value||'')?0:1,resType:r?.type||'',resVal:num(r?.value),attacks,rules:RULES,...(t2?{type2:t2}:{}),...(w2?{weakType2:w2}:{}),...(r2?{resType2:r2}:{})}}
const RULES=5;   // how much of a card is read. Go up one when toBattle() learns more, and saved cards are read again
const fights=c=>c.hp>0&&c.attacks.some(a=>a.damage);

// ---- sprites: 48x48, 1 bit, rows of 6 bytes, left pixel = high bit (drawBitmap format) ----
const loadImg=u=>new Promise((ok,no)=>{const i=new Image();i.crossOrigin='anonymous';i.onload=()=>ok(i);i.onerror=()=>no(new Error('No picture'));i.src=u});
function pixels(img,sx,sy,sw,sh){const c=el('canvas',{width:sw,height:sh}),g=c.getContext('2d',{willReadFrequently:true});g.drawImage(img,sx,sy,sw,sh,0,0,sw,sh);return g.getImageData(0,0,sw,sh).data}
// Average the source pixels under each output pixel. Gives brightness and cover (alpha), 0-1.
function shrink(d,sw,sh,w,h){const L=new Float32Array(w*h),A=new Float32Array(w*h);
  for(let y=0;y<h;y++)for(let x=0;x<w;x++){const x0=Math.floor(x*sw/w),x1=Math.max(x0+1,Math.floor((x+1)*sw/w)),y0=Math.floor(y*sh/h),y1=Math.max(y0+1,Math.floor((y+1)*sh/h));let l=0,a=0,n=0;
    for(let v=y0;v<y1;v++)for(let u=x0;u<x1;u++){const i=(v*sw+u)*4,al=d[i+3]/255;l+=al*(d[i]*.299+d[i+1]*.587+d[i+2]*.114);a+=al;n++}
    L[y*w+x]=a?l/a:0;A[y*w+x]=a/n}return{L,A}}
function pack(w,h,lit){const out=new Uint8Array(ROW*SIZE),ox=(SIZE-w)>>1,oy=SIZE-h;for(let y=0;y<h;y++)for(let x=0;x<w;x++)if(lit(x,y)){const X=x+ox,Y=y+oy;out[Y*ROW+(X>>3)]|=128>>(X&7)}return out}
function range(vals,lo,hi){vals=Float32Array.from(vals).sort();return[vals[Math.floor(vals.length*lo)],vals[Math.min(vals.length-1,Math.floor(vals.length*hi))]]}
function fromSprite(img){
  const W=img.width,H=img.height,d=pixels(img,0,0,W,H);let l=W,t=H,r=0,b=0;
  for(let y=0;y<H;y++)for(let x=0;x<W;x++)if(d[(y*W+x)*4+3]>127){l=Math.min(l,x);r=Math.max(r,x+1);t=Math.min(t,y);b=Math.max(b,y+1)}
  if(r<=l)throw new Error('Empty sprite');
  const sw=r-l,sh=b-t,k=Math.min(1,SIZE/Math.max(sw,sh)),w=Math.round(sw*k)||1,h=Math.round(sh*k)||1;
  const{L,A}=shrink(pixels(img,l,t,sw,sh),sw,sh,w,h),[lo,hi]=range(L.filter((_,i)=>A[i]>.5),.12,.8);
  return pack(w,h,(x,y)=>{const i=y*w+x;if(A[i]<=.5)return false;const v=(L[i]-lo)/Math.max(1,hi-lo);return v>=.6||(v>=.22&&(x+y)%2===0)})}
function fromArt(img){   // no sprite: use the picture on the card itself, dithered
  const B=[0,8,2,10,12,4,14,6,3,11,1,9,15,7,13,5],W=img.width,H=img.height,s=Math.round(H*.36),d=pixels(img,Math.round((W-s)/2),Math.round(H*.13),s,s);
  const{L}=shrink(d,s,s,SIZE,SIZE),[lo,hi]=range(L,.05,.95);
  return pack(SIZE,SIZE,(x,y)=>(L[y*SIZE+x]-lo)/Math.max(1,hi-lo)>(B[(y&3)*4+(x&3)]+.5)/16)}
async function makeSprite(c){
  if(c.dex)try{return fromSprite(await loadImg(`https://raw.githubusercontent.com/PokeAPI/sprites/master/sprites/pokemon/${c.dex}.png`))}catch(e){console.warn('No sprite',e)}
  if(c.img)try{return fromArt(await loadImg(ART+c.img+'/high.webp'))}catch(e){console.warn('No art',e)}
  return new Uint8Array(ROW*SIZE)}
const toHex=b=>Array.from(b,x=>x.toString(16).padStart(2,'0')).join('');
const fromHex=h=>Uint8Array.from((h||'').match(/../g)||[],x=>parseInt(x,16));
const lit=(b,x,y)=>x>=0&&y>=0&&x<SIZE&&y<SIZE&&!!(b[y*ROW+(x>>3)]&(128>>(x&7)));
function drawScene(cv,b){   // battle view: pale body with a dark outline
  const g=cv.getContext('2d');g.clearRect(0,0,50,50);
  for(const[pad,col]of[[1,'#0f380f'],[0,'#dfeba0']]){g.fillStyle=col;for(let y=0;y<SIZE;y++)for(let x=0;x<SIZE;x++)if(lit(b,x,y))g.fillRect(x+1-pad,y+1-pad,1+2*pad,1+2*pad)}}
function drawOled(cv,c,b){   // what the little screen will show
  const g=cv.getContext('2d');g.fillStyle='#000';g.fillRect(0,0,128,64);g.textBaseline='top';g.font='9px monospace';
  g.fillStyle='#ffd83a';g.fillText(c.name.slice(0,14),0,0);const h=c.hp+'/'+c.hp;if(c.hp){g.fillText(h,128-g.measureText(h).width,0);g.fillRect(0,9,128,6)}
  g.fillStyle='#5ac3ff';for(let y=0;y<SIZE;y++)for(let x=0;x<SIZE;x++)if(lit(b,x,y))g.fillRect(x,16+y,1,1);
  g.fillText('ready?',58,34)}

// ---- navigation and the value box ----
function worth(label,p){const[s,b]=$('worth').children;s.textContent=label;b.textContent=p==null?'\u2013':p?money(p):'\u00a30.00'}
function showWorth(){
  if(tab==='battle'&&(state?.me||state?.opp))worth('On the table',(state.me?.card.pence||0)+(state.opp?.card.pence||0));
  else worth('Collection',state?state.totalPence:null)}
let addFrom='cards';   // where to go back to after adding a card
let picking=null;      // 'm' or 'o' while choosing a card for that side
function go(t){if(t==='add'&&tab!=='add'){addFrom=tab;$('find').reset();lookUp()}tab=t;if(t==='battle'||t==='more')picking=null;
  $('addTitle').textContent=picking==='o'?'Find a rival':'Add a card';$('addNote').hidden=picking!=='o';$('pickBar').hidden=!picking;if(picking)$('pickText').textContent=picking==='m'?'Choosing your card':"Choosing your rival's card";
  for(const s of['battle','add','cards','more'])$('t-'+s).hidden=s!==t;
  const at=t==='add'?addFrom:t;document.querySelectorAll('nav [data-go]').forEach(b=>b.dataset.go===at?b.setAttribute('aria-current','page'):b.removeAttribute('aria-current'));
  scrollTo(0,0);showWorth();if(t==='cards')guard(loadCards)();if(t==='battle'&&!busy)guard(refresh)();if(t==='more')guard(async()=>{await refresh();
    $('info').textContent=state.storage?`${state.count} of ${state.max} cards stored. Version ${state.fw}. On for ${Math.floor(state.uptime/60)} min, Wi-Fi signal ${state.signal>-60?'good':state.signal>-72?'fair':'weak'} (${state.signal}), ${state.wifiDrops} drop-outs, lowest power ${(state.mvMin/1000).toFixed(2)} V. Last start: ${state.started}.`:'The ESP has nowhere to store cards. Set Flash Size to 4MB (FS:2MB) and upload again.'})()}
$('back').onclick=()=>go(addFrom);$('pickStop').onclick=()=>go('battle');
document.querySelectorAll('[data-go]').forEach(b=>b.onclick=()=>go(b.dataset.go));

// ---- attack effects: the same shapes as fxShape in pokecard-battle.ino, so change both together ----
const FX=['Colorless','Grass','Fire','Water','Lightning','Psychic','Fighting','Darkness','Metal','Fairy','Dragon'],HEAL=11,CHARGE=12;
const fxRnd=(i,n)=>{let v=Math.imul(i,2654435761);v^=v>>>15;v=Math.imul(v,2246822519);v^=v>>>13;return(v>>>0)%n};
function fxShape(fx,t,ms,box,cut){
  const{cos,sin,min,max,abs}=Math,clamp=(v,a,b)=>max(a,min(b,v)),p=t*100/ms|0;
  const dot=(x,y,r)=>{if(r<2)return box(x-r,y-r,x+r,y+r);box(x-r,y-r+1,x+r,y+r-1);box(x-r+1,y-r,x+r-1,y+r)};
  const line=(x0,y0,x1,y1,r)=>{const n=max(1,abs(x1-x0),abs(y1-y0));for(let i=0;i<=n;i++)dot(x0+((x1-x0)*i/n|0),y0+((y1-y0)*i/n|0),r)};
  const ray=(cx,cy,a,r0,r1,w)=>{const c=cos(a),s=sin(a);r0|=0;r1|=0;line(cx+(c*r0|0),cy+(s*r0|0),cx+(c*r1|0),cy+(s*r1|0),w)};
  switch(fx){
    case 1:for(let i=0;i<10;i++){const a=i*.628+t/160,r=22-((t/25|0)+i*7)%16,x=24+(cos(a)*r|0),y=24+(sin(a)*r|0);i&1?line(x-2,y+1,x+1,y-2,1):line(x-2,y-2,x+1,y+1,1)}break;
    case 2:for(let k=0;k<6;k++){const h=(16+(abs(sin(t/110+k*1.9))*18|0))*min(t+60,220)/220|0;for(let d=0;d<h;d++){const x=4+k*8+(sin(t/70+k+d/5)*3*d/h|0),w=4*(h-d)/h|0;box(x-w,47-d,x+w,47-d)}}
      for(let i=0;i<8;i++)dot(3+fxRnd(i,42),30-((t/9|0)+fxRnd(i+9,30))%30,i&1);break;
    case 3:{const level=46-(sin(p*.0314)*26|0);for(let x=0;x<48;x++){const y=level+(sin(x/6-t/70)*3|0);box(x,y,x,47);for(let d=6;y+d<47;d+=7)if((x+d+(t/40|0))%12<7)cut(x,y+d)}
      for(let i=0;i<7;i++){const y=((t/7|0)+fxRnd(i,60))%60-6,x=3+i*7;if(y<level-4){line(x,y-3,x,y,0);dot(x,y,1)}}break}
    case 4:{const at=[15,33,22,36],n=min(3,t/175|0),len=14+(t%175/2|0),b=[[8,0],[-5,21],[6,19],[-7,47]];let x=at[n];for(let i=0;i<3;i++)if(b[i][1]<len)line(x+b[i][0],b[i][1],x+b[i+1][0],b[i+1][1],1);
      x=at[(n+1)%4];line(x+4,4,x-1,14,0);line(x-1,14,x+4,13,0);line(x+4,13,x-2,26,0);if(len>47)for(let i=0;i<4;i++)ray(at[n]-7,45,3.5+i*.75,5,9,0);break}
    case 5:for(let k=0;k<3;k++){const r=((t/14|0)+k*12)%36;let u=24+r,v=24;if(r>2)for(let i=1;i<=16;i++){const x=24+(cos(i*.3927)*r|0),y=24+(sin(i*.3927)*r|0);line(u,v,x,y,k?0:1);u=x;v=y}}break;
    case 6:{const n=min(2,t*3/ms|0),u=t-(n*ms/3|0),x=[14,34,24][n],y=[16,30,22][n];for(let i=0;i<8;i++)ray(x,y,i*.785,u/25,5+u/14,i&1?0:1);break}
    case 7:for(let k=0;k<3;k++){const q=clamp((t-k*120)*100/220|0,0,100),x=24+k*10;if(q)line(x,2,x-(20*q/100|0),2+(42*q/100|0),1)}break;
    case 8:{const a=min(100,t/2|0),b=clamp((t-220)/2|0,0,100);line(4,6,4+(40*a/100|0),6+(36*a/100|0),1);if(b)line(44,6,44-(40*b/100|0),6+(36*b/100|0),1);
      if(t>420)for(let i=0;i<8;i++)ray(24,24,i*.785+.39,(t-420)/11,(t-420)/9,0);break}
    case 9:for(let i=0;i<7;i++){const c=(t/5|0)+i*37,q=c%100,s=(q<50?q:100-q)/8|0,k=i*3+(c/100|0)*31,x=6+fxRnd(k,36),y=6+fxRnd(k+7,36);line(x-s,y,x+s,y,0);line(x,y-s,x,y+s,0);if(s>2)dot(x,y,1)}break;
    case 10:for(let i=0;i<5;i++){const e=[10,30,18,38,24][i],q=(t-i*85)*100/300|0;if(t>=i*85&&q<=100){const x=e+14-(14*q/100|0),y=42*q/100|0;line(x,y,x+3,y-9,1);line(x+3,y-9,x+6,y-18,0);dot(x,y,3)}
      else if(q>100&&q<170)for(let k=0;k<5;k++)ray(e,43,3.14+k*.785,(q-100)/6,(q-100)/5+3,0)}break;
    case HEAL:for(let i=0;i<7;i++){const l=((t/8|0)+i*43)%100,x=5+i*6,y=46-(l*44/100|0),w=i&1;line(x-2-w,y,x+2+w,y,w);line(x,y-2-w,x,y+2+w,w)}break;
    case CHARGE:for(let i=0;i<12;i++){const d=4+((100-((t/5|0)+i*37)%100)*24/100|0);ray(24,24,i*.5236,d,d+5,0)}dot(24,24,1+(p/20|0));break;
    default:{const u=t%(ms/2|0);for(let i=0;i<8;i++)ray(24,24,i*.785,u/18,3+u/14,i&1?0:1)}}}
function fxFrame(g,fx,t,ms,ox,oy,ink,edge){if(fx===7)[ink,edge]=[edge,ink];   // darkness: black marks with a lit edge
  for(const[grow,col]of[[1,edge],[0,ink]]){g.fillStyle=col;fxShape(fx,t,ms,(x0,y0,x1,y1)=>{x0=Math.max(0,x0-grow);y0=Math.max(0,y0-grow);x1=Math.min(47,x1+grow);y1=Math.min(47,y1+grow);if(x0<=x1&&y0<=y1)g.fillRect(ox+x0,oy+y0,x1-x0+1,y1-y0+1)},
    (x,y)=>{if(!grow){g.fillStyle=edge;g.fillRect(ox+x,oy+y,1,1);g.fillStyle=ink}})}}
async function playFx(cv,fx,ms){   // the target fades down, the effect fades in and plays at half speed, then both fade back
  if(still())return sleep(ms);
  const g=cv.getContext('2d'),from=performance.now(),pic=cv.previousElementSibling;pic.classList.add('dim');
  await new Promise(done=>{const end=setTimeout(done,ms+100),step=now=>{const t=Math.max(0,now-from|0);if(t>=ms){clearTimeout(end);return done()}
    if(t>=ms-STEP.fade)pic.classList.remove('dim');cv.style.opacity=Math.max(0,Math.min(1,Math.min(t-150,ms-150-t)/250));
    g.clearRect(0,0,50,50);if(t>150)fxFrame(g,fx,(t-150)>>1,(ms-300)>>1,1,1,'#f6fbd8','#0f380f');requestAnimationFrame(step)};requestAnimationFrame(step)});
  g.clearRect(0,0,50,50);pic.classList.remove('dim')}
const fxOf=(f,b)=>b.charge||b.effect===2?CHARGE:b.selfOnly?HEAL:Math.max(0,FX.indexOf(f.card.type));

// ---- sound: made by the phone as it plays, so there is nothing to download but the cries ----
const saved=k=>{try{return localStorage[k]}catch{}},keep=(k,v)=>{try{localStorage[k]=v}catch{}};
let ac=null,out=null,hiss=null,sound=saved('sound')!=='off';
const setVol=()=>{if(out)out.gain.value=((+saved('volume')||50)/100)**1.5};
// Phones only allow sound after a tap, so this runs on every tap until it's awake
function wake(){if(!sound)return null;try{if(!ac){ac=new(window.AudioContext||window.webkitAudioContext)();out=ac.createGain();out.connect(ac.createDynamicsCompressor()).connect(ac.destination);setVol();
    hiss=ac.createBuffer(1,ac.sampleRate,ac.sampleRate);const d=hiss.getChannelData(0);for(let i=0;i<d.length;i++)d[i]=Math.random()*2-1}
  if(ac.state==='suspended')ac.resume()}catch(e){console.warn('No sound',e);ac=null}return ac}
document.addEventListener('pointerdown',wake);
function env(at,len,vol,soft){const g=ac.createGain(),t=ac.currentTime+at;g.gain.setValueAtTime(.0001,t);g.gain.exponentialRampToValueAtTime(vol,t+(soft||.008));g.gain.exponentialRampToValueAtTime(.0001,t+len);g.connect(out);return g}
function tone(type,f0,f1,at,len,vol,soft){const o=ac.createOscillator(),t=ac.currentTime+at;o.type=type;o.frequency.setValueAtTime(f0,t);o.frequency.exponentialRampToValueAtTime(f1,t+len);o.connect(env(at,len,vol,soft));o.start(t);o.stop(t+len+.02);return o}
function noise(kind,f0,f1,q,at,len,vol,soft){const n=ac.createBufferSource(),f=ac.createBiquadFilter(),t=ac.currentTime+at;n.buffer=hiss;n.loop=true;f.type=kind;f.Q.value=q;f.frequency.setValueAtTime(f0,t);f.frequency.exponentialRampToValueAtTime(f1,t+len);n.connect(f).connect(env(at,len,vol,soft));n.start(t,Math.random());n.stop(t+len+.02)}
// Phone speakers can't play much below 300 Hz, so every thump starts higher than you'd expect.
// One for each effect, in FX order and in time with the picture, which shows from 0.15 s to 1.85 s
function fxSound(fx){if(!sound||!wake())return;const r=Math.random;switch(fx){
  case 1:for(let i=0;i<5;i++)noise('bandpass',2200+r()*900,3800,1.6,.15+i*.31,.34,.65,.12);break;
  case 2:noise('bandpass',420,1100,.6,.15,1.7,.7,.35);for(let i=0;i<20;i++)noise('bandpass',1100+r()*2200,800,3,.2+r()*1.5,.06,1.8);break;
  case 3:noise('lowpass',250,1500,.8,.1,1,.5,.5);noise('lowpass',1500,260,.8,.95,.95,.45,.05);for(let i=0;i<7;i++)tone('sine',500+r()*300,1300+r()*500,.2+i*.22,.09,.13);break;
  case 4:for(let i=0;i<4;i++){const t=.15+i*.35;tone('sawtooth',2400,90,t,.2,.16);tone('square',1500,60,t+.02,.16,.1);noise('highpass',2500,5000,.7,t,.13,.3)}break;
  case 5:for(let i=0;i<4;i++){tone('sine',330+i*70,760+i*90,.15+i*.4,.62,.18,.2);tone('sine',337+i*70,748+i*90,.15+i*.4,.62,.15,.2)}break;
  case 6:for(let i=0;i<3;i++){const t=.17+i*.56;tone('triangle',430,60,t,.2,.75);noise('bandpass',1100,300,.8,t,.1,.9)}break;
  case 7:for(let i=0;i<3;i++)noise('bandpass',3600,500,2,.17+i*.24,.34,1.3,.02);tone('sawtooth',170,85,.2,1.4,.16,.3);break;
  case 8:for(const[t,f]of[[.17,1100],[.6,1420]])for(const k of[1,1.51,2.37,3.13])tone('triangle',f*k,f*k*.985,t,.8/k+.15,.15);noise('highpass',5000,7500,.7,1,.4,.1);break;
  case 9:for(let i=0;i<11;i++)tone('sine',[1047,1319,1568,2093,1760][i*3%5],[1047,1319,1568,2093,1760][i*3%5]*1.01,.16+i*.15,.36,.3);break;
  case 10:for(let i=0;i<5;i++){const t=.15+i*.17;tone('triangle',1500-i*90,190,t,.5,.12,.05);tone('triangle',330,45,t+.55,.32,.5);noise('bandpass',900,220,.7,t+.55,.3,.7)}break;
  case HEAL:[523,659,784,1047,1319].forEach((f,i)=>{tone('sine',f,f,.15+i*.24,.9,.27,.03);tone('triangle',f*2,f*2,.15+i*.24,.5,.09,.03)});break;
  case CHARGE:tone('triangle',170,620,.1,3,.34,.6);tone('sawtooth',171,628,.1,3,.06,.8);for(let i=0;i<12;i++)tone('sine',500+i*95,590+i*105,.3+i*.225,.12,.14);break;
  default:for(const t of[.17,1.02]){tone('triangle',420,80,t,.18,.55);noise('bandpass',1200,500,1,t,.12,.6)}}}
function thump(b){if(!sound||!wake())return;if(b.resist&&!b.weak){tone('triangle',240,90,0,.2,.6);return}tone('triangle',460,55,0,.3,.8);noise('bandpass',b.weak?1900:1000,260,.7,0,.2,1.1);if(b.weak){tone('square',520,90,.03,.3,.22);tone('triangle',380,50,.17,.36,.8)}}
function jingle(won){if(!sound||!wake())return;(won?[[523,0],[659,.13],[784,.26],[1047,.39],[880,.62],[1047,.78]]:[[392,0],[349,.24],[311,.48],[262,.74]]).forEach(([f,t],i,l)=>{const len=i===l.length-1?.8:.2;tone('square',f,f,t,len,.13);tone('triangle',f/2,f/2,t,len,.22)})}
// Real cries, by Pokedex number. Some cards don't have one, so find the Pokemon inside the card's name
let speciesP=null;const cries=new Map();
async function dexOf(c){if(c.dex)return c.dex;speciesP=speciesP||fetch('https://pokeapi.co/api/v2/pokemon-species?limit=2000').then(r=>r.json()).then(j=>j.results.map(x=>[squash(x.name),+x.url.match(/(\d+)\/$/)[1]])).catch(()=>{speciesP=null;return[]});
  const k=squash(c.name);return(await speciesP).filter(([n])=>k.includes(n)).sort((a,b)=>b[0].length-a[0].length)[0]?.[1]||0}
const getCry=c=>{if(!cries.has(c.name))cries.set(c.name,(async()=>{const n=await dexOf(c);if(!n)return null;const r=await fetch(`https://raw.githubusercontent.com/PokeAPI/cries/main/cries/pokemon/latest/${n}.ogg`);return r.ok?await ac.decodeAudioData(await r.arrayBuffer()):null})().catch(()=>null));return cries.get(c.name)};
async function cry(c,faint){if(!sound||!wake())return;const b=await Promise.race([getCry(c),sleep(1500)]);if(!sound||!ac)return;
  if(b){const n=ac.createBufferSource(),g=ac.createGain();n.buffer=b;n.playbackRate.value=faint?.62:1;g.gain.value=.55;n.connect(g).connect(out);n.start();return}
  let h=0;for(const x of c.name)h=(h*31+x.charCodeAt(0))>>>0;const f=(260+h%420)*(faint?.6:1);tone('square',f,f*1.6,0,.16,.14);tone('square',f*1.5,f*(faint?.5:.9),.15,faint?.5:.26,.14)}
function drawSound(){const b=$('snd'),c=el('canvas',{width:13,height:11}),g=c.getContext('2d');g.fillStyle='#23265e';
  [[0,3,3,5],[3,2,1,7],[4,1,1,9],[5,0,1,11],...(sound?[[7,4,1,3],[9,3,1,1],[10,4,1,3],[9,7,1,1],[11,1,1,1],[12,2,1,7],[11,9,1,1]]:[[8,3,1,1],[9,4,1,1],[10,5,1,1],[11,6,1,1],[12,7,1,1],[12,3,1,1],[11,4,1,1],[9,6,1,1],[8,7,1,1]])].forEach(r=>g.fillRect(...r));
  b.replaceChildren(c);b.setAttribute('aria-label','Sound');b.setAttribute('aria-pressed',String(sound));b.title=sound?'Sound is on':'Sound is off';$('sound').checked=sound;$('vol').value=+saved('volume')||50}
function setSound(on){sound=on;keep('sound',on?'on':'off');if(on){wake();[784,1047].forEach((f,i)=>tone('square',f,f,i*.09,.12,.1))}else if(ac){ac.close();ac=null;cries.clear()}drawSound()}
$('snd').onclick=()=>{setSound(!sound);toast(sound?'Sound on':'Sound off')};$('sound').onchange=e=>setSound(e.target.checked);
$('vol').oninput=e=>{keep('volume',e.target.value);setVol()};$('vol').onchange=()=>{if(sound&&wake())thump({})};drawSound();

// ---- type symbols: 11x11 pixels, 3 hex digits a row, in FX order. TYPE_ICON in pokecard-battle.ino is the same set ----
const SYMBOLS=('0200200700707ff3fe1fc1fc38e306202'+
  '00603e0fe1fa3f63ee3dc3bc3782e0400'+
  '0200600700f41f61fe3de38e38e1dc0f8'+
  '0200200700700f81fc1fc37e37e1bc0f8'+
  '01e03c0780f01fe03c0780f01c0100200'+
  '0000f81042724d94894d92721040f8000'+
  '00036c36d36d3ff3ff3873ff1ff1fe1fe'+
  '0f01c03803807807807813c23fe1fc070'+
  '0f81fc3de3067076037073063de1fc0f8'+
  '0200200700701fc7ff1fc070070020020'+
  '4016237777ff3fe1fc0f80f8070020020').match(/.{33}/g);
function sym(type,tone){const s=SYMBOLS[FX.indexOf(type)];if(!s)return null;
  const c=el('canvas',{width:11,height:11,className:'sym',title:type,role:'img','aria-label':type}),g=c.getContext('2d');g.fillStyle={on:'#dfeba0',off:'#567311'}[tone]||'#0f380f';
  s.match(/.../g).forEach((r,y)=>{for(let x=0;x<11;x++)if(parseInt(r,16)&(1024>>x))g.fillRect(x,y,1,1)});return c}

// ---- match-ups ----
const hintsOn=()=>{try{return localStorage.hints!=='off'}catch{return true}};
// Every card unless you've chosen your own: someone with one card still gets a good fight
const poolMine=()=>{try{return localStorage.pool==='mine'}catch{return false}};
$('pool').value=poolMine()?'mine':'all';$('pool').onchange=e=>{try{localStorage.pool=e.target.value}catch{}};
$('hints').checked=hintsOn();$('hints').onchange=e=>{try{localStorage.hints=e.target.checked?'on':'off'}catch{}};
// What n damage becomes against this card. Same order as strike() on the board.
const isType=(c,t)=>!!t&&(c.type===t||c.type2===t),syms=(c,tone)=>[c.type,c.type2].map(t=>sym(t,tone)).filter(Boolean);
function against(d,a,n){if(d.weakVal&&(isType(a,d.weakType)||isType(a,d.weakType2)))n=d.weakMul?n*d.weakVal:n+d.weakVal;if(d.resVal&&(isType(a,d.resType)||isType(a,d.resType2)))n=Math.max(0,n-d.resVal);return n}
// The reason goes on the one being attacked: black = counts in this battle, faded = not this time
function chips(c,foe){if(!hintsOn())return[];
  const chip=(word,type,text,what)=>{const on=isType(foe,type);return el('button',{type:'button',className:'chip '+(on?'on':'off'),onclick:()=>toast(`${type} attacks do ${what} damage to ${c.name}. `+(on?'That counts in this battle.':`${foe.name} isn't a ${type} type, so it doesn't count this time.`))},word,sym(type,on?'on':'off'),text)};
  return[...[c.weakType,c.weakType2].map(t=>t&&c.weakVal?chip('weak',t,(c.weakMul?'\u00d7':'+')+c.weakVal,c.weakMul?c.weakVal===2?'double':c.weakVal+' times the':c.weakVal+' extra'):null),
    ...[c.resType,c.resType2].map(t=>t&&c.resVal?chip('resists',t,'\u2212'+c.resVal,c.resVal+' less'):null)].filter(Boolean)}
// Would a knock-out that needs something work right now? Same as koNow() on the board
const koNow=(d,m)=>d.hp>0&&(m.effect===14?d.hp<=m.amount:m.amount?d.how===3:d.hurt>0||d.how>2&&d.how<6);
// The result goes on the attack: 30 \u25b8 60
// The least and most a growing attack can do before weakness, with this much energy on each side. null = no limit
function reach(a,mine,theirs){const base=a.kind===2?0:a.damage,left=mine-a.cost,add=k=>base+Math.min(a.per*k,a.cap||9999);
  if(a.by===2)return[base,null];if(a.by===1||a.by===3)return[base,add(a.by===1?a.count:mine)];const n=add([mine,left,theirs,mine+theirs][a.by-4]);return[n,n]}
function damage(a,c,foe,poor,f,m){if(!a.damage)return a.effect>13&&!poor&&koNow(f,a)?el('span',{className:'dmg on'},'KO!'):el('span',{className:'dmg'},does(a));
  const base=a.damage+['','+','\u00d7'][a.kind];
  if(a.by&&!poor&&hintsOn()){const hit=n=>n?against(foe,c,n):0,[lo,hi]=reach(a,m.energy,f.energy),sum=lo===hi;
    if(sum||hit(a.damage)!==a.damage)return el('span',{className:'dmg on'},sym(c.type,'on'),`${base} \u25b8 ${hit(lo)}${sum?'':hi===null?'+':'\u2013'+hit(hi)}`)}
  const n=against(foe,c,a.damage),changed=hintsOn()&&n!==a.damage,now=a.kind===2?n+'\u2013'+against(foe,c,a.damage*3):n+(a.kind===1?'+':'');
  return poor?el('span',{className:'dmg'},sym(c.type,'off'),changed?now:base):changed?el('span',{className:'dmg on'},sym(c.type,'on'),`${base} \u25b8 ${now}`):el('span',{className:'dmg'},sym(c.type),base)}
function drawLegend(a,b){const here=[...new Set([a,b].flatMap(c=>[c.type,c.type2,c.weakType,c.weakType2,c.resType,c.resType2]))].filter(t=>FX.includes(t)),row=t=>el('span',{},sym(t),' '+t);
  $('legend').replaceChildren(el('h3',{},'In this battle'),...here.map(row),el('h3',{},'What they mean'),el('span',{},'\u25cf energy'),el('span',{},el('span',{className:'on',style:'padding:0 6px'},'black'),' counts now'),el('span',{},'30 \u25b8 60 real damage'),el('span',{className:'off'},'faded: not this time'),
    el('h3',{},'All the types'),...FX.map(row))}

// ---- battle ----
// After a move only the numbers change, so ask without the pictures and keep the ones we have
async function refresh(lite){const old=state;state=await api('/api/state'+(lite?'?lite=1':''));
  if(lite)for(const k of['me','opp']){const n=state[k]?.card,o=old?.[k]?.card;if(!n)continue;if(o?.sprite&&o.id===n.id&&o.variant===n.variant)n.sprite=o.sprite;else return refresh()}
  drawBattle();showWorth()}
const pips=n=>n?'\u25cf'.repeat(n):'no energy';
// The tab of whoever's turn it is goes black with an arrow. '' = nobody's
const turnOf=w=>{for(const k of['m','o'])$(k+'Tab').classList.toggle('now',k===w)};
const whose=w=>w==='m'?'Your ':"Rival's ";
function setHp(w,hp){const full=state[w==='o'?'opp':'me'].card.hp;$(w+'Bar').style.width=100*hp/full+'%';$(w+'Hp').textContent=`${hp}/${full}`}
function drawBattle(){
  const{me,opp,phase}=state,on=phase!=='idle';$('noBattle').hidden=on;$('fight').hidden=!on;if(!on)return drawSlots();
  for(const[w,f]of[['o',opp],['m',me]]){$(w+'Name').textContent=f.card.name;setHp(w,f.hp);$(w+'En').textContent=pips(f.energy);$(w+'Pic').classList.toggle('gone',f.hp<=0);drawScene($(w+'Pic'),fromHex(f.card.sprite));
    const foe=w==='o'?me:opp;$(w+'Type').replaceChildren(...syms(f.card));$(w+'Type').onclick=()=>toast(`${f.card.name} is a ${[f.card.type,f.card.type2].filter(Boolean).join(' and ')} type.`);$(w+'Why').replaceChildren(...(f.doom?[el('button',{type:'button',className:'chip on',onclick:()=>toast(`${f.card.name} will be knocked out at the end of its next turn.`)},'doomed')]:[]),...(f.hurt?[el('button',{type:'button',className:'chip on',onclick:()=>toast(`${f.card.name} loses ${f.hurt} HP after every turn, yours and your rival's.`+(f.burn?' The burn may heal by itself.':''))},`${f.burn?'burned':'poisoned'} \u2212${f.hurt}`)]:[]),...chips(f.card,foe.card))}
  drawLegend(opp.card,me.card);
  if(phase==='over'){turnOf('');$('say').textContent=ending(state)}
  else if(!busy){turnOf('m');$('say').textContent=`Your turn! What will ${me.card.name} do?`}
  drawMoves()}
const ending=r=>r.draw?"Both are knocked out. It's a draw!":r.won?`Rival's ${state.opp.card.name} is out. You win!`:`Your ${state.me.card.name} is out. Your rival wins!`;
function drawMoves(){const{me,opp,phase}=state;$('moves').classList.toggle('wait',busy);$('after').hidden=phase!=='over'||busy;$('quit').hidden=phase==='over';$('moves').hidden=phase==='over'&&!busy;
  $('moves').replaceChildren(...me.card.attacks.map((a,i)=>{const tired=me.rest===255||me.rest===i+1,poor=a.cost>me.energy||tired;return el('button',{className:'move'+(poor?' poor':''),disabled:busy||poor,onclick:()=>act({attack:i})},a.name,
    poor?el('span',{className:'need'},tired?'Resting this turn':`Needs ${a.cost}, have ${me.energy}`):also(a)?el('span',{className:'also'},also(a)):null,el('small',{},el('span',{},a.cost?'\u25cf'.repeat(a.cost):'free'),damage(a,me.card,opp.card,poor,opp,me)))}),
    el('button',{className:'move',disabled:busy,onclick:()=>act({charge:true})},'Charge',el('small',{},el('span',{},'free'),el('span',{},'+1 \u25cf'))))}
function log(t){$('log').prepend(el('li',{},t))}
function say(t){$('say').textContent=t;log(t)}
function outcome(b,who,d,ds){   // d = the card that was hit, ds = whose it is
  if(b.charge)return who+' stores 1 extra energy.';if(b.missed)return'It gets its energy, but no attack.';if(b.failed)return'Tails. The attack fails!';if(b.effect&&!b.damage&&!b.by){const h=b.coin===1?'Heads! ':'';if(!b.worked)return b.effect===14?`${ds}${d.name} has more than ${b.amount} HP left, so nothing happens.`:b.effect===15?`${ds}${d.name} isn't ${b.amount?'asleep':'asleep, poisoned or anything like that'}, so nothing happens.`:b.coin===0?'Tails. Nothing happens.':h+'It makes no difference.';if(b.effect===2)return`${h}${who} gains ${b.amount} energy.`;if(b.effect>2)return h+ds+d.name+[' falls asleep! It misses a turn.',' is paralysed! It misses a turn.',' is confused! It misses a turn.',' is blocked! It misses a turn.',` is poisoned! It loses ${b.amount} HP every turn.`,` is burned! It loses ${b.amount} HP every turn.`,'','','',' is knocked out!',' is doomed! It will be knocked out at the end of its next turn.',' is knocked out!',' is knocked out!'][b.effect-3];if(b.heal)return`${h}${who} heals ${b.heal} HP.`}if(!b.damage&&(b.resist||!b.by))return b.resist?ds+d.name+' resists all of it!':'No effect.';
  const n=b.damage,sum=b.weak&&!b.resist?(d.weakMul?`${n/d.weakVal} \u00d7 ${d.weakVal} = ${n}`:`${n-d.weakVal} + ${d.weakVal} = ${n}`)+'. Super effective!':b.resist&&!b.weak?`${n+d.resVal} \u2212 ${d.resVal} = ${n}. It resists some of it.`:n+' damage.';
  return tally(b)+(n?sum:'No damage.')+besides(b,who,ds+d.name)}
// What the coins or the energy came to
const tally=b=>b.roll<0?'':b.by>3?`${b.roll} energy. `:b.by&&!b.one?`${b.roll||'No'} heads. `:b.by||b.plus?(b.roll?'Heads! ':'Tails. '):`Hits ${b.roll} time${b.roll>1?'s':''}. `;
// What the attack did as well as its damage. Hurting or healing itself gets its own step
const besides=(b,who,them)=>extras(b,who,them)+(b.used?` It uses up ${b.used} more energy.`:'');
function extras(b,who,them){if(!b.effect&&b.flip!==2)return'';if(!b.worked)return b.flip===1&&!b.coin?' Tails, so nothing extra.':b.flip===3&&b.coin?' Heads, so no harm done.':'';
  return(b.coin===1&&b.flip===1?' Heads!':'')+({3:` ${them} falls asleep!`,4:` ${them} is paralysed!`,5:` ${them} is confused!`,6:` ${them} is blocked!`,7:` ${them} is poisoned!`,8:` ${them} is burned!`,12:` ${them} is knocked out!`,13:` ${them} is doomed!`,10:' All its energy is used up.',11:` ${who} must rest next turn.`}[b.effect]||'')}
const still=()=>matchMedia('(prefers-reduced-motion:reduce)').matches;
// Same damped wobble as the board: every swing is smaller and slower than the last. side: -1 = pushed left first.
const wobble=t=>{const s=t/1000;return 10*Math.exp(-s/.42)*Math.sin(6.2832*4.73*(1-Math.exp(-s/.9)))};
function glide(c,ms,at){if(!still())c.animate({translate:Array.from({length:56},(_,i)=>i===55?'0px':at(i*ms/55).toFixed(2)+'px')},ms)}
const shake=(c,side)=>glide(c,STEP.shake,t=>wobble(t)*2.2*side);
const lunge=(c,side)=>glide(c,500,t=>Math.sin(Math.PI*t/500)*15*side);
const act=guard(async body=>{
  if(busy)return;busy=true;drawMoves();
  try{
    const r=await api('/api/player-attack',{...body,turn:state.turn}),{me,opp}=state,A=r.attack,B=r.counterAttack,C=r.extraAttack;
    for(const b of[A,B,C])if(b){const a=b===A?me.card.attacks[body.attack]:opp.card.attacks.find(a=>a.name===b.name);b.plus=a?.kind===1;b.one=a?.by===1&&a.count===1}
    // One side's move. Charging and healing play on the one doing it and carry on while the result shows.
    // Every move comes with both sides' HP and energy afterwards: b.hp and b.en are [me, opponent].
    const blow=async(w,f,b,spent)=>{turnOf(w);const foe=w==='m'?'o':'m',self=b.charge||b.selfOnly,push=w==='m'?1:-1;
      const own=b.self&&!b.selfOnly?b.self:0,land=()=>{setHp('m',b.hp[0]-(w==='m'?own:0));setHp('o',b.hp[1]-(w==='o'?own:0));$('mEn').textContent=pips(b.en[0]);$('oEn').textContent=pips(b.en[1])};
      if(b.missed){say(`${whose(w)}${f.card.name} can't move! It misses a turn.`);await sleep(STEP.fx);return land()}
      if(!b.charge)$(w+'En').textContent=pips(spent);
      say(b.charge?`${whose(w)}${f.card.name} is charging.`:`${whose(w)}${f.card.name} used ${b.name}!`);await sleep(STEP.say);
      if(!self)lunge($(w+'Pic'),push);
      const k=fxOf(f,b),fx=playFx($((self?w:foe)+'Fx'),k,self?STEP.fx+STEP.blow:STEP.fx);fxSound(k);await(self?sleep(STEP.fx):fx);
      if(b.damage||(b.effect===12||b.effect>13)&&b.worked){shake($(foe+'Pic'),push);thump(b)}
      land();say(outcome(b,whose(w)+f.card.name,(w==='m'?opp:me).card,whose(foe)));await sleep(STEP.blow);await fx;
      if(own){say(own<0?`${whose(w)}${f.card.name} hurts itself: ${-own} damage.`:`${whose(w)}${f.card.name} heals ${own} HP.`);if(own<0){shake($(w+'Pic'),-push);thump({resist:true})}setHp(w,b.hp[w==='m'?0:1]);await sleep(STEP.blow)}};
    const cost=b=>f=>f.card.attacks.find(a=>a.name===b.name)?.cost||0;
    // Poison and burns, between turns. n = [me, opponent] and hp = where both were just before
    const burnt=(f,...hits)=>hits.reduce((was,b)=>b?.worked&&(b.effect===7||b.effect===8)?b.effect===8:was,f.burn);
    const ache=async(n,hp)=>{hp=[...hp];if(n)for(const[i,w,f,burn]of[[1,'o',opp,burnt(opp,A)],[0,'m',me,burnt(me,B,C)]])if(n[i]){hp[i]-=n[i];turnOf('');say(`${whose(w)}${f.card.name} loses ${n[i]} HP to ${burn?'its burn':'poison'}.`);shake($(w+'Pic'),w==='o'?1:-1);thump({resist:true});setHp(w,hp[i]);await sleep(STEP.blow)}return hp};
    await blow('m',me,A,Math.max(0,me.energy-(me.card.attacks[body.attack]?.cost||0)));
    await ache(r.hurt[0],A.hp);
    if(B)await blow('o',opp,B,Math.max(0,Math.min(8,opp.energy+1)-cost(B)(opp)));
    if(B)await ache(r.hurt[2],await ache(r.hurt[1],B.hp));   // [2] is the turn you miss
    if(C)await blow('o',opp,C,Math.max(0,Math.min(8,B.en[1]+1)-cost(C)(opp)));
    if(C)await ache(r.hurt[3],C.hp);
    if(r.doom){const w=r.doom==='me'?'m':'o',f=w==='m'?me:opp;turnOf('');say(`Time's up for ${w==='m'?'your ':"rival's "}${f.card.name}!`);shake($(w+'Pic'),w==='o'?1:-1);thump({weak:true});setHp(w,0);await sleep(STEP.blow)}
    if(r.over){for(const[w,f,out]of[['o',opp,r.won||r.draw],['m',me,!r.won]])if(out){$(w+'Pic').classList.add('gone');cry(f.card,true)}if(!r.draw)setTimeout(()=>jingle(r.won),900);turnOf('');say(ending(r));await sleep(900);mine=[]}
  }finally{busy=false;await refresh(true)}});
$('again').onclick=guard(async()=>{$('log').replaceChildren();state=await api('/api/rematch',{});drawBattle();enter()});
$('newBattle').onclick=$('quit').onclick=guard(async()=>{if(busy)return;$('log').replaceChildren();state=await api('/api/reset',{});drawBattle();showWorth()});
$('newOpp').onclick=guard(async()=>{if(busy)return;$('log').replaceChildren();state=await api('/api/clear',{side:'opp'});drawBattle();showWorth();await choose('o')});

// ---- setting up: a card for each side, then Fight! ----
// Teams (#4): each side becomes a list. The slot keeps showing the active card, with the rest in a small row under it.
const SIDE={m:{path:'/api/set-player',key:'me',label:'You',title:'Choose your card'},o:{path:'/api/set-opponent',key:'opp',label:'Rival',title:"Choose your rival's card"}};
let finding=null;   // side waiting for a random card
function drawSlots(){
  for(const w of['m','o']){const S=SIDE[w],f=state[S.key],foe=state[SIDE[w==='m'?'o':'m'].key];let box;
    if(finding===w)box=el('div',{className:'slot empty'},el('small',{},S.label),el('b',{},'?'),el('i',{},'Finding'));
    else if(!f)box=el('button',{className:'slot empty',onclick:guard(()=>choose(w))},el('small',{},S.label),el('b',{},'?'),el('i',{},'\u25bc Choose'));
    else{const pic=el('canvas',{width:50,height:50,className:'pal'});drawScene(pic,fromHex(f.card.sprite));
      box=el('div',{className:'slot'},el('small',{},S.label),pic,el('strong',{},f.card.name),el('span',{},...syms(f.card),` HP ${f.card.hp}`),foe?el('div',{className:'chips',style:'justify-content:center;margin:0'},...chips(f.card,foe.card)):null,
        el('div',{className:'row'},el('button',{className:'mini',onclick:guard(()=>choose(w))},'Change'),el('button',{className:'mini',onclick:guard(async()=>{state=await api('/api/clear',{side:S.key});drawBattle();showWorth()})},'Clear')))}
    box.id=w==='m'?'sM':'sO';$(box.id).replaceWith(box)}
  const{me,opp}=state;$('fightBtn').disabled=!(me&&opp)||!!finding;
  $('needs').textContent=!me&&!opp?'Choose a card for each side.':!me?'Now choose your card.':!opp?"Now choose your rival's card.":hintsOn()?forecast(me.card,opp.card):''}
async function choose(w){
  const S=SIDE[w],other=state[SIDE[w==='m'?'o':'m'].key],mineOnly=poolMine();
  const how=await ask(S.title,mineOnly?'Random picks from your collection. To use the whole Pok\u00e9card universe, change it under More.':'Random picks from the Pok\u00e9card universe, and doesn\'t add it to your collection. To use only your own cards, change it under More.',['From my collection','deck'],
    ...(other?[[`Random: a fair fight for ${other.card.name}`,'fair']]:[]),['Random: surprise me','any'],[w==='o'?'From the universe':'Add one from the universe','add'],['Cancel','']);
  if(how==='deck'||how==='add'){picking=w;go(how==='deck'?'cards':'add')}
  else if(how){finding=w;drawSlots();let got;try{got=await randomCard(how==='fair'?other.card:null,other?.card.id,w==='o');if(typeof got!=='string')await use(w,got)}finally{finding=null;if(tab==='battle')await refresh()}
    if(typeof got!=='string')return;
    const next=await ask('No match',got+' Random is set to use only your collection.',['Change that setting','more'],['Pick another way','again'],['Cancel','']);
    if(next==='again')return choose(w);
    if(next==='more'){go('more');await sleep(50);$('pool').scrollIntoView({block:'center'});$('pool').focus()}}}
async function use(w,body){   // body: {slot} for a saved card, or a whole card that isn't saved
  if(state?.phase==='ready'&&await ask('Leave your battle?','Choosing another card ends the one you are in.',['Leave it','yes'],['Keep fighting','no'])!=='yes')return false;
  $('log').replaceChildren();state=await api(SIDE[w].path,body);$('sheet').open&&$('sheet').close();picking=null;finding=null;go('battle');return true}
const enter=()=>{if(sound&&state.phase==='ready'){const{me,opp}=state;cry(me.card);setTimeout(()=>cry(opp.card),1100)}};
$('fightBtn').onclick=guard(async()=>{$('log').replaceChildren();state=await api('/api/fight',{});drawBattle();scrollTo(0,0);enter()});

// How even is it? Play the match many times, with both sides choosing the way the board does.
// Same rules as opponentTurn() and strike() in pokecard-battle.ino.
function playTurn(a,d){const last=a.doom;takeTurn(a,d);if(last&&d.hp>0)a.hp=0}
const low=(d,m)=>koNow({hp:d.hp,hurt:d.hurt,how:d.miss?d.how:0},m);
function takeTurn(a,d){a.e=Math.min(8,a.e+1);const rest=a.rest;a.rest=0;if(a.miss===1){a.miss=2;return}a.miss=0;const rnd=n=>Math.floor(Math.random()*n),can=[];let best=0,later=0,sure=-1;
  a.c.attacks.forEach((m,i)=>{if(rest===255||rest===i+1||(!m.damage&&((m.effect||1)===1?a.hp===a.c.hp:m.effect===2?a.e>6:m.effect<7?d.miss:m.effect===12?false:m.effect===13?d.doom:m.effect>13?!low(d,m):d.hurt>=m.amount))||(m.effect===9&&!m.flip&&a.hp<=m.amount&&d.hp>m.damage))return;if(m.cost<=a.e){can.push(i);if(!m.damage&&m.effect>13&&sure<0)sure=i;best=Math.max(best,m.damage)}else later=Math.max(later,!m.damage&&m.effect>13?999:m.damage)});
  if(sure<0&&(!can.length||(later>best&&rnd(100)<35))){a.e=Math.min(8,a.e+1);return}
  const i=sure<0?can[rnd(can.length)]:sure,m=a.c.attacks[i];a.e-=m.cost;let coin=m.flip?rnd(2):-1;if(m.effect===12)for(let k=1;k<m.amount;k++)if(!rnd(2))coin=0;if(m.flip===2&&!coin)return;const on=(m.effect||!m.damage)&&(!m.flip||(m.flip===3?!coin:coin));
  if(!m.damage){if(on)sway(a,d,m,i);burn(a,m,coin);return}
  let n=m.damage;if(m.by){let k=heads(m,a.e+m.cost,a.e,d.e,coin);if(k<0){k=0;while(k<20&&rnd(2))k++}n=(m.kind===2?0:n)+Math.min(m.per*k,m.cap||9999);if(m.by===1&&m.count===1&&coin<0)coin=k}
  else{if(m.kind===1&&rnd(2))n+=Math.max(10,Math.floor((Math.floor(n/2)+9)/10)*10);if(m.kind===2)n*=1+rnd(3)}
  if(n)d.hp-=against(d.c,a.c,n);if(on)sway(a,d,m,i);burn(a,m,coin)}
// How many heads, or how much energy, for an attack whose damage grows. had = its energy before paying. -1 = keep going until tails
function heads(m,had,left,theirs,coin){const toss=n=>{let k=0;while(n-->0)if(Math.random()<.5)k++;return k};return m.by===1?m.count===1&&coin>=0?coin:toss(m.count):m.by===2?-1:m.by===3?toss(had):m.by===4?had:m.by===5?left:m.by===6?theirs:left+m.cost+theirs}
function burn(a,m,coin){if(m.uses&&(!m.usesOn||(m.usesOn===1)===(coin<0?Math.random()<.5:!!coin)))a.e=Math.max(0,a.e-m.uses)}
function sway(a,d,m,i){const e=m.effect||1;if(e===1)a.hp=Math.min(a.c.hp,a.hp+(m.amount||Math.max(10,Math.floor(a.c.hp*Math.max(1,m.cost)/100)*10)));else if(e===2)a.e=Math.min(8,a.e+m.amount);else if(e<7){if(!d.miss){d.miss=1;d.how=e}}else if(e<9){if(d.hurt<m.amount){d.hurt=m.amount;d.burn=e===8}}else if(e===9)a.hp-=m.amount;else if(e===10)a.e=0;else if(e===12)d.hp=0;else if(e===13)d.doom=true;else if(e>13){if(low(d,m))d.hp=0}else a.rest=m.amount?i+1:255}
function ache(a){a.hp-=a.hurt;if(a.burn&&Math.random()<.5)a.hurt=a.burn=0}
function odds(x,y,games=300){let won=0;const out=(a,b)=>a.hp>0&&b.hp>0?false:(won+=a.hp>0?1:b.hp>0?0:.5,true),aches=(a,b)=>{ache(a);ache(b)};   // a draw counts as half
  for(let g=0;g<games;g++){const a={c:x,hp:x.hp,e:0,miss:0,hurt:0,rest:0},b={c:y,hp:y.hp,e:0,miss:0,hurt:0,rest:0};for(let t=0;t<120;t++){playTurn(a,b);if(out(a,b))break;aches(a,b);if(out(a,b))break;playTurn(b,a);if(out(a,b))break;aches(a,b);if(out(a,b))break}}return won/games}
const even=(a,b)=>1-2*Math.abs(odds(a,b)-.5);   // 1 = perfectly even, 0 = one side always wins
const FAIR=.66;                                  // about one win in three, or better
function forecast(a,b){const p=odds(a,b);return p>.88?'You should win easily.':p>.66?'You have the edge.':p<.12?"You're a huge underdog!":p<.34?"You're the underdog.":'This looks like a fair fight!'}
const shuffle=a=>{for(let i=a.length;i>1;){const j=Math.floor(Math.random()*i--);[a[i],a[j]]=[a[j],a[i]]}return a};
// A card for one side. target = the other side's card, for a fair fight. first = the target is yours, so it moves first.
// Sticks to where the setting under More says to look. Gives back text instead of a card when nothing there will do.
async function randomCard(target,skip,first){
  const rate=c=>first?even(target,c):even(c,target);
  if(poolMine()){await loadCards();const can=shuffle(mine.filter(c=>fights(c)&&c.id!==skip)),near=target?can.filter(c=>rate(c)>=FAIR):can;
    return near.length?{slot:near[0].slot}:can.length?`None of your other cards is a fair match for ${target.name}.`:mine.length?"You don't have another card that can fight.":"You haven't added any cards yet."}
  const all=await sets(),real=c=>c&&c.id!==skip&&all.has(setId(c.id));let best=null,list=null;
  if(target)for(const wide of[.2,.45,1]){list=shuffle((await tcg(`cards?hp=gte:${Math.max(10,Math.floor(target.hp*(1-wide)/10)*10)}&hp=lte:${Math.ceil(target.hp*(1+wide)/10)*10}`)||[]).filter(real));if(list.length>=12)break}
  for(let go=0;go<9;go++){
    const got=(await Promise.all([0,1,2,3].map(async k=>{try{const c=target?list[go*4+k]&&await tcg('cards/'+list[go*4+k].id):await tcg('random/card');return real(c)&&c.category==='Pokemon'?c:null}catch{return null}}))).filter(Boolean);
    for(const full of got){const c=toBattle(full);if(!fights(c)||!c.img)continue;const score=target?rate(c):1;if(!best||score>best.score)best={c,full,score}}
    if(best&&best.score>=FAIR)break}
  if(!best)throw new Error("Couldn't find a card this time. Please try again.");
  const{c,full}=best,s=await makeSprite(c);c.variant='random';c.pence=await pence(variants(full)[0]).catch(()=>0);c.priceAt=c.pence?Math.floor(Date.now()/1000):0;return{...c,sprite:toHex(s)}}

// ---- finding a card ----
let lettersOn=false,kind=null,seen=0,shown=[];
$('letters').onclick=()=>{lettersOn=!lettersOn;for(const i of['num','tot'])$(i).inputMode=lettersOn?'text':'numeric';$('letters').textContent=lettersOn?'123':'ABC';$('letters').setAttribute('aria-pressed',String(lettersOn));$('num').focus()};
function tile(c,img,lines,value,onclick,cant){const pic=el('div',{className:'pic'});
  if(img)pic.append(el('img',{alt:'',loading:'lazy',onerror:()=>pic.replaceChildren(c.name),src:ART+img+'/low.webp'}));else pic.append(c.name);
  const v=el('span',{className:'val'},value);const t=el('button',{className:'tile'+(cant?' cant':''),onclick},pic,el('b',{},c.name+' ',sym(c.type||c.types?.[0])),...lines.map(l=>el('span',{},l)),v);t.val=v;return t}
// Prices and types come from the database one card at a time, so only fetch them for cards on screen
const watcher=new IntersectionObserver(es=>es.forEach(e=>{if(!e.isIntersecting)return;const t=e.target,c=t.card;watcher.unobserve(t);(async()=>{
  try{await sleep(250);if(!t.isConnected)return;if(!c.category)Object.assign(c,await tcg('cards/'+c.id));if(picking&&!fights(toBattle(c)))t.classList.add('cant');t.val.textContent=money(await pence(variants(c)[0]));const m=sym(c.types?.[0]);if(m)t.querySelector('b').append(m)}catch{t.val.textContent='\u00a3 ?'}})()}),{rootMargin:'80px'});
function addTiles(){const next=shown.slice(seen,seen+30);seen+=next.length;$('more').hidden=seen>=shown.length;
  $('hits').append(...next.map(({k,setKey,...c})=>{const t=tile(c,c.image.replace(ART,''),[c.setName,`${tidy(c.localId)}/${c.size}`],'...',guard(()=>openFound(c)));t.card=c;watcher.observe(t);return t}))}
$('more').onclick=addTiles;
let look=0;const lookUp=guard(async(keep)=>{const me=++look,text=$('nm').value,num=$('num').value,tot=$('tot').value;
  const clear=m=>{$('found').textContent=m;$('kinds').replaceChildren();$('hits').replaceChildren();$('inSet').hidden=$('more').hidden=true};
  if(plain(text).length<2&&!num.trim()&&!/\d/.test(text)){kind=null;return clear('The Pok\u00e9card universe is tens of thousands of real cards, looked up online at TCGdex.')}
  if(!keep)kind=null;
  if(!listP&&!localStorage.cardList)clear('Fetching the Pok\u00e9card universe. This is only slow the first time...');
  let l;try{l=await cardList()}catch(e){if(me===look)clear('');throw e}if(me!==look)return;
  const{hits,near}=search(l,text,num,tot);
  if(!hits.length)return clear(`No card found for ${[text.trim(),num&&(tot?num+'/'+tot:num)].filter(Boolean).join(' ')}. Check the spelling${num?' and the number':''}.`);
  const by=new Map();for(const c of hits)(by.get(c.name)||by.set(c.name,[]).get(c.name)).push(c);
  if(kind&&!by.has(kind))kind=null;
  const some=kind?by.get(kind):hits,inSets=[...new Set(some.map(c=>c.setName))],set=keep&&inSets.includes($('inSet').value)?$('inSet').value:'';shown=set?some.filter(c=>c.setName===set):some;
  $('found').textContent=near?'No exact match. Did you mean one of these?':shown.length===1?'Is this it? Tap the picture.':`${shown.length} cards. Tap yours.`;
  $('kinds').replaceChildren(...by.size>1&&hits.length>6?[...by].map(([n,c],i)=>[n,c,i]).sort((a,b)=>(b[0]===kind)-(a[0]===kind)||!b[2]-!a[2]||b[1].length-a[1].length).slice(0,20).map(([n,c])=>el('button',{type:'button','aria-pressed':String(n===kind),onclick:()=>{kind=kind===n?null:n;$('inSet').value='';lookUp(true)}},`${n} (${c.length})`)):[]);
  $('inSet').hidden=some.length<7||inSets.length<2;$('inSet').replaceChildren(el('option',{value:''},'Any set'),...inSets.map(n=>el('option',{value:n},n)));$('inSet').value=set;
  $('hits').replaceChildren();seen=0;addTiles()});
let lookT;for(const i of['nm','num','tot'])$(i).oninput=()=>{clearTimeout(lookT);lookT=setTimeout(lookUp,180)};
$('inSet').onchange=()=>lookUp(true);
$('find').onsubmit=e=>{e.preventDefault();document.activeElement.blur();clearTimeout(lookT);lookUp()};
async function openFound(c){if(!c.category){const f=await tcg('cards/'+c.id);if(!f)throw new Error('The card database has no details for that one.');Object.assign(c,f)}showCard(toBattle(c),{variants:variants(c)})}

// What a card can be used for, best first, given what is already chosen
function useAs(){const m=state?.me?.card.name,o=state?.opp?.card.name;
  return picking==='m'?[['Use as my card','m']]:picking==='o'?[["Use as your rival's card",'o']]:o&&!m?[[`Fight ${o} with this card`,'m'],[`Use instead of ${o}`,'o']]:m&&!o?[[`Make it fight ${m}`,'o'],[`Use instead of ${m}`,'m']]:
    m&&o?[[`Use as my card, instead of ${m}`,'m'],[`Use as your rival's, instead of ${o}`,'o']]:[['Use as my card','m'],["Use as your rival's card",'o']]}

// ---- card sheet (a card you just found, or one of yours) ----
function showCard(c,{variants:vs,slot}={}){
  const d=$('sheet'),oled=el('canvas',{width:128,height:64}),val=el('b',{},money(c.pence)),when=el('small',{},'worth about');let sprite=null,v=vs?.[0],ready;
  const pick=async()=>{val.textContent='...';c.pence=await pence(v);c.variant=v.label;c.priceAt=c.pence?Math.floor(Date.now()/1000):0;val.textContent=money(c.pence)};
  if(vs)ready=Promise.all([pick(),makeSprite(c).then(s=>{sprite=s;drawOled(oled,c,s)})]);
  else ready=api(`/api/cards?from=${slot}&n=1&sprites=1`).then(r=>{sprite=fromHex(r.cards[0].sprite);drawOled(oled,c,sprite)});
  ready.catch(e=>toast(e.message));
  const save=async()=>{await ready;if(slot!=null)return slot;const r=await api('/api/cards',{...c,sprite:toHex(sprite)});mine=[];if(state){state.count=r.count;state.totalPence=r.totalPence}showWorth();return r.slot};
  const run=f=>guard(async e=>{const b=e.currentTarget;b.disabled=true;try{await f()}finally{b.disabled=false}});
  const li=(a,b)=>el('li',{},el('span',{},...[].concat(a).filter(Boolean)),el('span',{},...[].concat(b).filter(Boolean)));
  d.replaceChildren(el('div',{className:'sheet'},
    el('div',{className:'top'},el('h2',{},c.name),el('div',{className:'price'},when,val)),
    el('div',{className:'look'},el('div',{className:'pic'},c.img?el('img',{alt:c.name+' card',src:ART+c.img+'/low.webp'}):c.name),
      el('div',{},...(fights(c)?[el('div',{className:'oled'},oled),el('p',{className:'cap'},'On the little screen')]:[]),
        el('p',{className:'cap'},`${c.set} ${c.number}`),slot!=null?el('p',{className:'cap'},c.variant+(fights(c)?`. Won ${c.wins}, lost ${c.losses}.`:'')):null)),
    vs&&vs.length>1?el('div',{style:'margin-top:10px'},el('label',{htmlFor:'ver'},'Which version is it?'),el('select',{id:'ver',onchange:guard(e=>{v=vs[e.target.value];ready=Promise.all([ready,pick()]);return ready})},...vs.map((x,i)=>el('option',{value:i},x.label)))):null,
    el('ul',{className:'facts'},c.hp?li('HP',[c.hp+' ',...syms(c),' '+[c.type,c.type2].filter(Boolean).join(', ')]):li('This card can\'t fight, but you can keep it in your collection.'+(picking?' For a battle, choose one that can.':''),''),...c.attacks.map(a=>li([`${a.name} ${'\u25cf'.repeat(a.cost)}`,also(a)?el('small',{style:'display:block;font-size:17px'},also(a)):null],does(a))),c.weakType?li(['Weak to ',sym(c.weakType),' '+c.weakType],(c.weakMul?'\u00d7':'+')+c.weakVal):null,c.resType?li(['Resists ',sym(c.resType),' '+c.resType],'-'+c.resVal):null),
    el('div',{className:'stack'},
      ...(fights(c)?useAs().map(([label,w],i)=>el('button',{className:'btn'+(i?' alt':''),onclick:run(async()=>use(w,w==='m'||slot!=null?{slot:await save()}:(await ready,{...c,sprite:toHex(sprite)})))},label)):[]),
      slot==null?el('button',{className:'btn alt',onclick:run(async()=>{slot=await save();if(picking&&fights(c))return toast(c.name+' is in your collection now.');d.close();if(picking)return toast(c.name+' is in your collection. Now choose one that can fight.');go(addFrom);toast(c.name+' added to your collection.')})},picking==='o'&&fights(c)?'Add to my collection too':'Add to my collection'):
        picking?null:el('button',{className:'btn alt',onclick:run(async()=>{if(await ask('Remove '+c.name+'?','Its wins and losses go too.',['Remove it','yes'],['Keep it','no'])!=='yes')return;await api('/api/cards/delete',{slot,id:c.id});mine=[];d.close();await refresh();await loadCards()})},'Remove from my collection'),
      el('button',{className:'btn alt',onclick:()=>d.close()},picking?'Back to choosing':'Close'))));
  d.showModal();d.scrollTop=0}

// ---- collection ----
async function loadCards(force){
  if(mine.length&&!force&&state&&mine.length===state.count)return drawCards();
  $('cardsMsg').textContent='Loading...';const all=[];for(let from=0;from>=0;){const r=await api(`/api/cards?from=${from}&n=25`);all.push(...r.cards);from=r.next}
  mine=all;if(state){state.count=all.length;state.totalPence=all.reduce((s,c)=>s+c.pence,0)}showWorth();drawCards();freshen()}
// Saved cards that were read by an older version: read them again, once, and keep their scores and value
let freshening=false;async function freshen(){const old=mine.filter(c=>(c.rules||0)<RULES);if(freshening||!old.length)return;freshening=true;
  for(const c of old)try{const f=await tcg('cards/'+c.id);if(!f)continue;const{attacks,rules,type2,weakType2,resType2}=toBattle(f),{cards:[now]}=await api(`/api/cards?from=${c.slot}&n=1&sprites=1`);if(now?.id!==c.id)continue;const more={attacks,rules,type2,weakType2,resType2};await api('/api/cards',{...now,...more});Object.assign(c,more)}catch(e){console.warn('Not updated',c.name,e)}
  freshening=false}
function drawCards(){const f=squash($('filter').value),by={new:(a,b)=>b.slot-a.slot,val:(a,b)=>b.pence-a.pence,name:(a,b)=>a.name.localeCompare(b.name),win:(a,b)=>b.wins-a.wins}[$('sort').value];
  const list=mine.filter(c=>squash(c.name).includes(f)).sort((a,b)=>(picking?fights(b)-fights(a):0)||by(a,b));   // choosing for a battle: fighters first
  $('cardTools').hidden=!mine.length;
  $('cardsMsg').textContent=!mine.length?'No cards yet. Add your first one.':f&&!list.length?'No cards with that name.':`${list.length} card${list.length===1?'':'s'}`;
  $('mine').replaceChildren(...list.map(c=>tile(c,c.img,[c.number,picking&&!fights(c)?"Can't fight":c.wins||c.losses?`Won ${c.wins}, lost ${c.losses}`:''].filter(Boolean),money(c.pence),()=>showCard(c,{slot:c.slot}),picking&&!fights(c))))}
$('filter').oninput=$('sort').onchange=drawCards;

// ---- backup, restore, prices ----
async function working(title,total,job){const d=$('ask'),bar=el('progress',{max:total||1,value:0}),t=el('p',{},'');d.replaceChildren(el('div',{className:'sheet'},el('h2',{},title),bar,t));d.onclose=null;const stop=e=>e.preventDefault();d.addEventListener('cancel',stop);d.showModal();
  try{return await job(n=>{bar.value=n;t.textContent=`${n} of ${total}`})}finally{d.removeEventListener('cancel',stop);d.close()}}
$('backup').onclick=guard(async()=>{await refresh();if(!state.count)return toast('There are no cards to back up yet.');
  const cards=await working('Backing up',state.count,async tick=>{const all=[];for(let from=0;from>=0;){const r=await api(`/api/cards?from=${from}&n=10&sprites=1`);all.push(...r.cards.map(({slot,...c})=>c));from=r.next;tick(all.length)}return all});
  const url=URL.createObjectURL(new Blob([JSON.stringify({app:'pokecard-battle',version:1,saved:new Date().toISOString(),cards})],{type:'application/json'}));
  const a=el('a',{href:url,download:`pokecard-battle-${new Date().toISOString().slice(0,10)}.json`});document.body.append(a);a.click();a.remove();setTimeout(()=>URL.revokeObjectURL(url),60000);toast(`${cards.length} cards saved to your phone's downloads.`)});
$('restore').onclick=()=>$('file').click();
$('file').onchange=guard(async()=>{const f=$('file').files[0];$('file').value='';if(!f)return;let j;try{j=JSON.parse(await f.text())}catch{}
  if(!['pokecard-battle','card-battle'].includes(j?.app)||!Array.isArray(j.cards)||!j.cards.every(c=>c&&typeof c.name==='string'))throw new Error("That isn't a Pokecard Battle backup file.");
  await refresh();const how=!state.count?'add':await ask('Restore '+j.cards.length+' cards?',`Saved ${new Date(j.saved).toLocaleDateString('en-GB')}. You have ${state.count} card${state.count===1?'':'s'} now.`,['Add to what\'s there','add'],['Replace everything','replace'],['Cancel','']);
  if(!how)return;
  if(how==='replace'&&await ask('Delete the '+state.count+' cards on your ESP first?','They will be gone unless they are in a backup.',['Cancel','no'],['Delete and restore','yes'])!=='yes')return;
  let done=0;try{await working('Restoring',j.cards.length,async tick=>{if(how==='replace')await api('/api/cards/clear',{confirm:'delete all cards'});for(const c of j.cards){await api('/api/cards',c);tick(++done)}})}
  catch(e){throw new Error(`Stopped after ${done} of ${j.cards.length} cards. ${e.message}`)}
  finally{mine=[];await refresh()}toast(`${done} cards restored.`);go('cards')});
$('reprice').onclick=guard(async()=>{await refresh();await loadCards(true);if(!mine.length)return toast('No cards to price yet.');let n=0,missed=0;
  await working('Updating prices',mine.length,async tick=>{for(let i=0;i<mine.length;i+=4){const part=mine.slice(i,i+4);
    const got=await Promise.all(part.map(async c=>{try{const full=await tcg('cards/'+c.id);if(!full)return 0;const vs=variants(full),v=vs.find(v=>v.label===c.variant);return v?await pence(v):0}catch{return 0}}));
    for(let k=0;k<part.length;k++){const c=part[k];if(!got[k])missed++;else if(got[k]!==c.pence||Date.now()/1000-c.priceAt>86400){const{cards:[old]}=await api(`/api/cards?from=${c.slot}&n=1&sprites=1`);await api('/api/cards',{...old,pence:got[k],priceAt:Math.floor(Date.now()/1000)})}tick(++n)}}});
  mine=[];await refresh();toast(missed?`Prices updated. ${missed} had no price to look up.`:'Prices updated.')});

// Full screen hides the browser's bars. Not every phone allows it, so the button only shows where it works
if(document.fullscreenEnabled){const b=$('full'),big=()=>!!document.fullscreenElement;b.hidden=false;
  b.onclick=guard(async()=>{if(big())return document.exitFullscreen();await document.documentElement.requestFullscreen({navigationUI:'hide'});go('battle')});
  document.addEventListener('fullscreenchange',()=>b.textContent=big()?'Leave full screen':'Full screen')}

// Tell the board this page is open. It shows its connect screen again after 30 s of silence.
const ping=()=>{if(!document.hidden)fetch('/api/ping',{cache:'no-store'}).catch(()=>{})};setInterval(ping,10000);
document.addEventListener('visibilitychange',()=>{ping();if(!document.hidden&&!busy&&tab==='battle')guard(refresh)()});
go('battle');
setTimeout(()=>{try{if(!localStorage.cardList)cardList().catch(()=>{})}catch{}},4000);   // have the card list ready before it's needed
// The pixel lettering comes from Google. Keep a copy, so next time it's there from the start (see the top of the page)
if(!saved('fonts')){const href='https://fonts.googleapis.com/css2?family=Press+Start+2P&family=VT323&display=swap';document.head.append(el('link',{rel:'stylesheet',href}));
  setTimeout(async()=>{try{const css=await(await fetch(href)).text(),faces=css.match(/@font-face\s*{[^}]*}/g).filter(f=>/U\+0000-00FF/i.test(f));
    const own=await Promise.all(faces.map(async f=>{const url=f.match(/url\(([^)]+)\)/)[1],b=await(await fetch(url)).blob();return f.replace(url,await new Promise((ok,no)=>{const r=new FileReader();r.onload=()=>ok(r.result);r.onerror=no;r.readAsDataURL(b)}))}));
    if(own.length===2)keep('fonts',own.join('\n'))}catch(e){console.warn('Lettering not kept',e)}},2500)}
</script></body></html>
)=====";
