#include <WiFi.h>
#include <WebServer.h>

// ========== WIFI SETTINGS ==========
const char* ssid = "motorola edge 40";
const char* password = "1122334455";

// ========== BED DETAILS ==========
const char* bedNumber = "Bed 01";
const char* bedLocation = "Ward A - Room 101";

// ========== ESP32 PINS ==========
#define CALL_BUTTON  4
#define RESET_BUTTON 19
#define RED_LED      2
#define GREEN_LED    18
#define RELAY_PIN    5

// Active-LOW relay module
#define RELAY_ON HIGH
#define RELAY_OFF LOW

WebServer server(80);

// ========== SYSTEM STATE ==========
bool callActive = false;
bool buzzerState = false;

int lastCallState = HIGH;
int lastResetState = HIGH;

unsigned long lastBeepTime = 0;
unsigned long greenStartTime = 0;

const unsigned long BEEP_INTERVAL = 500;
const unsigned long GREEN_DURATION = 3000;

bool resetGreenActive = false;

String logText = "";

// ========== CALL LOGS ==========
void addLog(String message) {
  String entry = "[" + String(millis() / 1000) +
                 " sec] " + message + "\n";

  logText += entry;

  if (logText.length() > 2500) {
    int cut = logText.indexOf('\n', 500);

    if (cut >= 0) {
      logText.remove(0, cut + 1);
    }
  }

  Serial.print(entry);
}

// ========== DASHBOARD ==========
const char dashboard[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Nursing Call Dashboard</title>
<style>
:root{
  --green-900:#0f5c46; --green-700:#16805f; --green-500:#22a06b; --green-100:#e3f5ec; --green-50:#f1faf5;
  --red:#e5484d; --red-100:#fde8e9; --ink:#12304a; --muted:#6b7f90; --line:#dbe8e2; --bg:#f2f7f5; --card:#fff;
  --radius:14px;
}
*{box-sizing:border-box}
body{margin:0;font-family:system-ui,-apple-system,"Segoe UI",Roboto,Arial,sans-serif;background:var(--bg);color:var(--ink);font-size:15px}
button{font:inherit;cursor:pointer}
svg{width:1em;height:1em;fill:none;stroke:currentColor;stroke-width:2;stroke-linecap:round;stroke-linejoin:round;vertical-align:-.125em}
 
header{display:flex;align-items:center;justify-content:space-between;padding:12px 24px;color:#fff;background:linear-gradient(90deg,var(--green-900),var(--green-500))}
.brand{display:flex;align-items:center;gap:14px}
.brand svg{font-size:40px;stroke-width:1.8}
.brand h1{margin:0;font-size:22px;line-height:1.1}
.brand small{opacity:.85}
.hdr-right{display:flex;align-items:center;gap:22px;font-size:13px}
.online{display:flex;align-items:center;gap:6px}
.dot{width:9px;height:9px;border-radius:50%;background:#5ee19a;display:inline-block}
.dot.off{background:#ffb4b4}
.bell{position:relative;background:none;border:0;color:#fff;font-size:22px;padding:4px}
.bell .badge{position:absolute;top:-4px;right:-6px}
.user{display:flex;align-items:center;gap:8px;background:#fff;color:var(--ink);border-radius:999px;padding:5px 14px 5px 6px;font-weight:600}
.user i{width:28px;height:28px;border-radius:50%;background:var(--green-100);display:grid;place-items:center;color:var(--green-700);font-style:normal}
 
.shell{display:grid;grid-template-columns:200px 1fr;min-height:calc(100vh - 66px)}
nav{background:#fff;border-right:1px solid var(--line);padding:16px 12px;display:flex;flex-direction:column;gap:4px}
nav button{display:flex;align-items:center;gap:12px;border:0;background:none;padding:12px 14px;border-radius:10px;color:var(--ink);font-weight:500;text-align:left}
nav button svg{font-size:19px;color:var(--green-700)}
nav button.active{background:var(--green-100);color:var(--green-900);font-weight:700}
nav button .badge{margin-left:auto}
nav .foot{margin-top:auto;font-size:12px;color:var(--muted);padding:10px 14px}
main{padding:20px;display:grid;gap:18px;align-content:start}
.page{display:none}.page.active{display:grid;gap:18px}
 
.card{background:var(--card);border-radius:var(--radius);box-shadow:0 1px 3px rgba(18,48,74,.08);padding:18px}
.badge{background:var(--red);color:#fff;border-radius:999px;font-size:11px;font-weight:700;min-width:18px;height:18px;padding:0 5px;display:inline-grid;place-items:center}
.badge:empty,.badge[data-n="0"]{display:none}
 
.top{display:grid;grid-template-columns:1fr 330px;gap:18px;align-items:start}
.left{display:grid;gap:18px}
.stats{display:grid;grid-template-columns:repeat(3,1fr);gap:18px}
.stat{display:flex;align-items:center;gap:16px}
.stat .ic{width:46px;height:46px;border-radius:12px;display:grid;place-items:center;font-size:24px;background:var(--green-100);color:var(--green-700)}
.stat.red .ic{background:var(--red-100);color:var(--red)}
.stat small{color:var(--muted);display:block}
.stat b{font-size:26px}
.stat.red b{color:var(--red)}
 
.ward-head{display:flex;align-items:center;gap:12px;margin-bottom:14px;flex-wrap:wrap}
.ward-head h2{margin:0;font-size:19px}
.ward-head .loc{color:var(--muted);font-size:13px}
.beds{display:grid;grid-template-columns:repeat(4,1fr);gap:14px}
.bed{position:relative;text-align:left;border:1px solid var(--line);background:var(--green-50);border-radius:12px;padding:12px;display:grid;gap:6px;transition:.2s;cursor:default}
.bed .bi{font-size:20px;color:var(--green-700)}
.bed b{font-size:15px}
.bed small{color:var(--muted);font-size:11px}
.pill{display:inline-block;width:max-content;border-radius:999px;padding:2px 10px;font-size:11px;font-weight:700;background:#d3f0e1;color:var(--green-700)}
.pill.active{background:var(--red-100);color:var(--red);border:1px solid #f5b5b8}
.pill.resolved{background:#d3f0e1;color:var(--green-700)}
.pill.off{background:#e8edf0;color:var(--muted)}
.bed.call{background:#fff5f5;border:2px solid var(--red);animation:pulse 1.2s infinite}
.bed.call .bi{color:var(--red)}
.bed.off{opacity:.6}
.bed .badge{position:absolute;top:10px;right:10px}
@keyframes pulse{0%,100%{box-shadow:0 0 0 0 rgba(229,72,77,.35)}50%{box-shadow:0 0 0 8px rgba(229,72,77,0)}}
 
.alert .head{display:flex;justify-content:space-between;align-items:center;background:var(--red);color:#fff;border-radius:10px;padding:10px 14px;font-weight:700;margin-bottom:12px}
.alert.idle .head{background:var(--green-500)}
.alert.lost .head{background:#7a8a97}
.alert .body{border:1px solid var(--line);border-radius:12px;padding:16px;text-align:center;display:grid;gap:8px;justify-items:center}
.alert .big{font-size:30px;font-weight:800;color:var(--red);font-variant-numeric:tabular-nums}
.alert.idle .big{color:var(--green-700)}
.alert.lost .big{color:var(--muted)}
.alert .bedname{font-weight:800;font-size:17px}
.alert .sub{color:var(--muted);font-size:13px}
.quick h3{font-size:13px;margin:16px 0 8px;color:var(--muted)}
.quick .row{display:flex;justify-content:space-between;align-items:center;padding:9px 10px;border:1px solid var(--line);border-radius:10px;margin-bottom:8px;font-size:13px}
.quick .row.act{background:#fff5f5;border-color:#f5b5b8}
.quick .row span{display:flex;align-items:center;gap:8px}
.quick small{display:block;color:var(--muted);font-size:11px}
 
.table-head{display:flex;align-items:center;gap:10px;margin-bottom:12px}
.table-head h2{margin:0;font-size:18px}
.link{margin-left:auto;border:1px solid var(--line);background:#fff;border-radius:8px;padding:7px 16px;font-weight:600}
.scroll{overflow-x:auto}
table{width:100%;border-collapse:collapse;font-size:13px;min-width:640px}
th{text-align:left;color:var(--muted);font-weight:600;background:var(--green-50);padding:10px}
td{padding:10px;border-bottom:1px solid var(--line)}
.hint{color:var(--muted);font-size:13px;line-height:1.5;margin:8px 0 0}
#logs{margin:0;min-height:120px;max-height:420px;overflow-y:auto;white-space:pre-wrap;overflow-wrap:anywhere;padding:15px;border-radius:12px;background:var(--green-50);line-height:1.7;font-size:13px}
 
.toast{position:fixed;bottom:18px;right:18px;background:var(--ink);color:#fff;padding:12px 18px;border-radius:10px;opacity:0;transform:translateY(10px);transition:.25s;pointer-events:none}
.toast.show{opacity:1;transform:none}
 
@media(max-width:1000px){.top{grid-template-columns:1fr}.beds{grid-template-columns:repeat(3,1fr)}}
@media(max-width:720px){
  .shell{grid-template-columns:1fr}
  nav{flex-direction:row;overflow-x:auto;border-right:0;border-bottom:1px solid var(--line);padding:8px}
  nav button{white-space:nowrap;padding:10px}nav .foot{display:none}
  .stats{grid-template-columns:1fr}.beds{grid-template-columns:repeat(2,1fr)}
  .hdr-right .online,.user span{display:none}
  main{padding:12px}
}
</style>
</head>
<body>
 
<header>
  <div class="brand">
    <svg viewBox="0 0 24 24"><path d="M12 21s-7-4.5-9.3-9A5.2 5.2 0 0 1 12 6a5.2 5.2 0 0 1 9.3 6C19 16.500 12 21 12 21z"/><path d="M6 12h3l1.500-3 3 6 1.500-3h3"/></svg>
    <div><h1>Nursing Call Bell</h1><small>Patient Alert System</small></div>
  </div>
  <div class="hdr-right">
    <span class="online"><span class="dot off" id="conDot"></span><span id="conText">Connecting...</span></span>
    <button class="bell" id="muteBtn" title="Toggle alert sound" aria-label="Toggle alert sound">
      <svg viewBox="0 0 24 24"><path d="M6 8a6 6 0 0 1 12 0c0 7 3 9 3 9H3s3-2 3-9"/><path d="M10.300 21a1.900 1.900 0 0 0 3.400 0"/></svg>
      <span class="badge" id="hdrBadge" data-n="0"></span>
    </button>
    <div class="user"><i>&#9679;</i><span>Nurse Station</span></div>
  </div>
</header>
 
<div class="shell">
  <nav id="nav">
    <button data-page="dashboard" class="active"><svg viewBox="0 0 24 24"><rect x="3" y="3" width="7" height="7" rx="1"/><rect x="14" y="3" width="7" height="7" rx="1"/><rect x="3" y="14" width="7" height="7" rx="1"/><rect x="14" y="14" width="7" height="7" rx="1"/></svg>Dashboard</button>
    <button data-page="alerts"><svg viewBox="0 0 24 24"><path d="M6 8a6 6 0 0 1 12 0c0 7 3 9 3 9H3s3-2 3-9"/><path d="M10.300 21a1.900 1.900 0 0 0 3.400 0"/></svg>Live Alerts<span class="badge" id="navBadge" data-n="0"></span></button>
    <button data-page="history"><svg viewBox="0 0 24 24"><circle cx="12" cy="12" r="9"/><path d="M12 7v5l3 2"/></svg>Call History</button>
    <button data-page="logs"><svg viewBox="0 0 24 24"><path d="M6 3h9l4 4v14H6z"/><path d="M9 12h7M9 16h7M9 8h3"/></svg>Device Logs</button>
    <div class="foot"><b>Nursing Call Bell</b><br>Better Care | Faster Response</div>
  </nav>
 
  <main>
    <!-- DASHBOARD -->
    <section class="page active" id="page-dashboard">
      <div class="top">
        <div class="left">
          <div class="stats">
            <div class="card stat"><div class="ic" data-ic="bed"></div><div><small>Total Beds</small><b id="sTotal">1</b></div></div>
            <div class="card stat red"><div class="ic" data-ic="bell"></div><div><small>Active Calls</small><b id="sActive">0</b></div></div>
            <div class="card stat"><div class="ic" data-ic="check"></div><div><small>Available</small><b id="sAvail">1</b></div></div>
          </div>
          <div class="card">
            <div class="ward-head">
              <h2>Ward Layout</h2>
              <span class="loc" id="wardLoc"></span>
            </div>
            <div class="beds" id="beds"></div>
            <p class="hint">Live data from the ESP32. A call is cleared with the RESET button on the bed unit.</p>
          </div>
        </div>
        <aside class="card alert idle" id="alertCard">
          <div class="head"><span>Live Alert</span><span id="alBed">No call</span></div>
          <div class="body">
            <div class="bedname" id="alName">All beds normal</div>
            <div class="sub" id="alLoc">Waiting for calls</div>
            <span class="pill" id="alPill">Normal</span>
            <div class="big" id="alTime">--:--</div>
            <div class="sub">(Alert Duration)</div>
            <div class="sub" id="alNote">Press RESET on the bed unit to clear a call.</div>
          </div>
          <div class="quick"><h3>Recent Calls (Quick View)</h3><div id="quick"></div></div>
        </aside>
      </div>
      <div class="card">
        <div class="table-head"><h2>Recent Call History</h2><button class="link" data-go="history">View All</button></div>
        <div class="scroll"><table><thead><tr><th>#</th><th>Device Time</th><th>Bed No.</th><th>Ward</th><th>Room</th><th>Event</th><th>Status</th><th>Duration</th></tr></thead><tbody id="recentBody"></tbody></table></div>
      </div>
    </section>
 
    <!-- LIVE ALERTS -->
    <section class="page" id="page-alerts">
      <div class="card"><h2 style="margin-top:0">Live Alerts</h2><div id="alertList" class="quick"></div></div>
    </section>
 
    <!-- HISTORY -->
    <section class="page" id="page-history">
      <div class="card">
        <div class="table-head"><h2>Call History</h2></div>
        <div class="scroll"><table><thead><tr><th>#</th><th>Device Time</th><th>Bed No.</th><th>Ward</th><th>Room</th><th>Event</th><th>Status</th><th>Duration</th></tr></thead><tbody id="histBody"></tbody></table></div>
        <p class="hint" id="histCount"></p>
        <p class="hint">Device Time = time since the ESP32 started (hh:mm:ss). Built from the ESP32 call log.</p>
      </div>
    </section>
 
    <!-- DEVICE LOGS -->
    <section class="page" id="page-logs">
      <div class="card"><h2 style="margin-top:0">Call History Logs</h2><pre id="logs">Loading logs...</pre></div>
    </section>
  </main>
</div>
<div class="toast" id="toast"></div>
 
<script>
const $ = id => document.getElementById(id);
const pad = n => String(n).padStart(2, "0");
const fmt = s => pad(Math.floor(s / 60)) + ":" + pad(s % 60);
const fmtUp = s => pad(Math.floor(s / 3600)) + ":" + pad(Math.floor(s % 3600 / 60)) + ":" + pad(s % 60);
 
const IC = {
  bed:'<svg viewBox="0 0 24 24"><path d="M3 18V6M3 14h18v4M21 14v-2a3 3 0 0 0-3-3h-7v5"/><circle cx="7" cy="11" r="1.500"/></svg>',
  bell:'<svg viewBox="0 0 24 24"><path d="M6 8a6 6 0 0 1 12 0c0 7 3 9 3 9H3s3-2 3-9"/><path d="M10.300 21a1.900 1.900 0 0 0 3.400 0"/></svg>',
  check:'<svg viewBox="0 0 24 24"><circle cx="12" cy="12" r="9"/><path d="m8 12 3 3 5-6"/></svg>'
};
document.querySelectorAll("[data-ic]").forEach(e => e.innerHTML = IC[e.dataset.ic]);
 
/* ---------- state ---------- */
let dev = { online:false, call:false, bed:"Bed 01", loc:"Ward A - Room 101" };
let callAt = null, muted = false, rows = [], rawLogs = "";
 
const elapsed = () => callAt ? Math.floor((Date.now() - callAt) / 1000) : 0;
function toast(msg){ const t = $("toast"); t.textContent = msg; t.classList.add("show"); clearTimeout(toast.id); toast.id = setTimeout(() => t.classList.remove("show"), 2600); }
function parseLoc(l){
  const w = /Ward\s+([^\s-]+)/i.exec(l || ""), r = /Room\s+([^\s-]+)/i.exec(l || "");
  return { ward: w ? w[1] : "-", room: r ? r[1] : "-" };
}
 
/* ---------- sound ---------- */
let actx = null, beepTimer = null;
function beep(){
  if(muted) return;
  try{
    actx = actx || new (window.AudioContext || window.webkitAudioContext)();
    const o = actx.createOscillator(), g = actx.createGain();
    o.type = "square"; o.frequency.value = 880; g.gain.value = .06;
    o.connect(g); g.connect(actx.destination); o.start(); o.stop(actx.currentTime + .25);
  }catch(e){}
}
function syncSound(){
  const on = dev.online && dev.call;
  if(on && !beepTimer){ beep(); beepTimer = setInterval(beep, 1500); }
  if(!on && beepTimer){ clearInterval(beepTimer); beepTimer = null; }
}
$("muteBtn").onclick = () => { muted = !muted; $("muteBtn").style.opacity = muted ? .45 : 1; toast(muted ? "Alert sound muted" : "Alert sound on"); };
 
/* ---------- parse ESP32 logs: "[12 sec] CALL ACTIVE - Bed 01 - Ward A - Room 101" ---------- */
function parseLogs(text){
  const out = [], base = parseLoc(dev.loc); let open = null;
  text.split("\n").forEach(line => {
    const m = /^\[(\d+) sec\] (.*)$/.exec(line.trim());
    if(!m) return;
    const s = +m[1], msg = m[2], p = msg.split(" - ");
    if(msg.indexOf("CALL ACTIVE") === 0){
      const loc = parseLoc(p.slice(2).join(" - "));
      open = { t:s, bed:p[1] || dev.bed, ward:loc.ward, room:loc.room, event:"Call", status:"Active", dur:0 };
      out.push(open);
    }else if(msg.indexOf("CALL RESET") === 0){
      const row = { t:s, bed:p[1] || dev.bed, ward:base.ward, room:base.room, event:"Reset", status:"Resolved", dur:0 };
      if(open){ open.status = "Resolved"; open.dur = s - open.t; row.dur = open.dur; row.ward = open.ward; row.room = open.room; open = null; }
      out.push(row);
    }
  });
  return out.reverse();
}
 
/* ---------- render ---------- */
function bedHTML(){
  const call = dev.online && dev.call, off = !dev.online, loc = parseLoc(dev.loc);
  return `<div class="bed ${call ? "call" : ""} ${off ? "off" : ""}">
    <span class="bi">${call ? IC.bell : IC.bed}</span>${call ? '<span class="badge">1</span>' : ""}
    <b>${dev.bed}</b><span class="pill ${call ? "active" : off ? "off" : ""}">${off ? "Offline" : call ? "Call Active" : "Normal"}</span>
    <small>Room ${loc.room} &bull; Ward ${loc.ward}</small></div>`;
}
function rowHTML(h, i){
  const live = h.status === "Active" && dev.call;
  const pill = h.status === "Active" ? "active" : "resolved";
  return `<tr><td>${i}</td><td>${fmtUp(h.t)}</td><td>${h.bed}</td><td>${h.ward}</td><td>${h.room}</td><td>${h.event}</td>
    <td><span class="pill ${pill}">${h.status}</span></td><td>${live ? '<span data-live>' + fmt(elapsed()) + '</span>' : fmt(h.dur)}</td></tr>`;
}
function render(){
  const call = dev.online && dev.call, loc = parseLoc(dev.loc), n = call ? 1 : 0;
 
  $("conDot").classList.toggle("off", !dev.online);
  $("conText").textContent = dev.online ? "ESP32 Connected" : "ESP32 Offline";
  $("wardLoc").textContent = "Ward " + loc.ward + " - Room " + loc.room;
  $("beds").innerHTML = bedHTML();
  $("sTotal").textContent = 1; $("sActive").textContent = n; $("sAvail").textContent = 1 - n;
  [$("navBadge"), $("hdrBadge")].forEach(e => { e.textContent = n || ""; e.dataset.n = n; });
 
  const card = $("alertCard");
  card.classList.toggle("idle", dev.online && !call);
  card.classList.toggle("lost", !dev.online);
  if(!dev.online){
    $("alBed").textContent = "Offline"; $("alName").textContent = "CONNECTION LOST";
    $("alLoc").textContent = "Trying to reconnect..."; $("alPill").textContent = "Offline"; $("alPill").className = "pill off";
    $("alTime").textContent = "--:--";
    document.title = "Connection Lost";
  }else if(call){
    $("alBed").textContent = dev.bed; $("alName").textContent = dev.bed;
    $("alLoc").textContent = "Room " + loc.room + " \u2022 Ward " + loc.ward;
    $("alPill").textContent = "Call Active"; $("alPill").className = "pill active";
    document.title = "Patient Call Active!";
  }else{
    $("alBed").textContent = "No call"; $("alName").textContent = "All beds normal";
    $("alLoc").textContent = "Waiting for calls"; $("alPill").textContent = "Normal"; $("alPill").className = "pill";
    $("alTime").textContent = "--:--";
    document.title = "Nursing Call Dashboard";
  }
  tick();
 
  const calls = rows.filter(h => h.event === "Call").slice(0, 3);
  $("quick").innerHTML = calls.map(h => `<div class="row ${h.status === "Active" ? "act" : ""}">
    <span><i class="dot" style="background:${h.status === "Active" ? "var(--red)" : "var(--green-500)"}"></i><div>${h.bed}<small>Ward ${h.ward} - Room ${h.room}</small></div></span>
    <b>${h.status === "Active" && dev.call ? '<span data-live>' + fmt(elapsed()) + '</span>' : fmt(h.dur)}</b></div>`).join("") || '<p class="hint">No calls yet.</p>';
 
  $("recentBody").innerHTML = rows.slice(0, 8).map((h, i) => rowHTML(h, i + 1)).join("");
  const hist = rows.slice(0, 50);
  $("histBody").innerHTML = hist.map((h, i) => rowHTML(h, i + 1)).join("");
  $("histCount").textContent = rows.length ? "Showing " + hist.length + " of " + rows.length + " records" : "No call activity recorded yet.";
 
  $("alertList").innerHTML = call
    ? `<div class="row act"><span><i class="dot" style="background:var(--red)"></i><div><b>${dev.bed}</b><small>Ward ${loc.ward} - Room ${loc.room}</small></div></span><b data-live>${fmt(elapsed())}</b></div>`
    : '<p class="hint">No active alerts. All beds are normal.</p>';
 
  $("logs").textContent = rawLogs || "No call activity recorded yet.";
}
function tick(){
  if(dev.online && dev.call) $("alTime").textContent = fmt(elapsed());
  document.querySelectorAll("[data-live]").forEach(e => e.textContent = fmt(elapsed()));
}
setInterval(tick, 1000);
 
/* ---------- navigation ---------- */
function show(page){
  document.querySelectorAll(".page").forEach(p => p.classList.toggle("active", p.id === "page-" + page));
  document.querySelectorAll("#nav button").forEach(b => b.classList.toggle("active", b.dataset.page === page));
}
document.querySelectorAll("#nav button").forEach(b => b.onclick = () => show(b.dataset.page));
document.addEventListener("click", e => { const g = e.target.closest("[data-go]"); if(g) show(g.dataset.go); });
 
/* ---------- ESP32 polling ---------- */
async function pollLogs(){
  try{
    const r = await fetch("/logs", { cache:"no-store" });
    if(!r.ok) throw new Error();
    rawLogs = (await r.text()).trim();
    rows = parseLogs(rawLogs);
  }catch(e){}
  render();
}
async function pollStatus(){
  try{
    const r = await fetch("/status", { cache:"no-store" });
    if(!r.ok) throw new Error();
    const d = await r.json();
    const was = dev.call;
    dev.online = true; dev.bed = d.bedNumber; dev.loc = d.bedLocation; dev.call = !!d.call;
    if(dev.call && !was){ callAt = Date.now(); toast("Call from " + dev.bed + " - " + dev.loc); pollLogs(); }
    if(!dev.call && was){ callAt = null; pollLogs(); }
    if(dev.call && !callAt) callAt = Date.now();
  }catch(e){ dev.online = false; }
  syncSound(); render();
}
 
render();
pollStatus(); pollLogs();
setInterval(pollStatus, 1000);
setInterval(pollLogs, 3000);
</script>
</body>
</html>
)rawliteral";
 
// ========== WEB ROUTES ==========

void handleRoot() {
  server.send_P(200, "text/html", dashboard);
}

void handleStatus() {
  String json = "{\"call\":";
  json += callActive ? "true" : "false";
  json += ",\"bedNumber\":\"";
  json += bedNumber;
  json += "\",\"bedLocation\":\"";
  json += bedLocation;
  json += "\"}";

  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", json);
}

void handleLogs() {
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "text/plain", logText);
}

// ========== SETUP ==========

void setup() {
  Serial.begin(115200);

  pinMode(CALL_BUTTON, INPUT_PULLUP);
  pinMode(RESET_BUTTON, INPUT_PULLUP);

  pinMode(RED_LED, OUTPUT);
  pinMode(GREEN_LED, OUTPUT);
  pinMode(RELAY_PIN, OUTPUT);

  // Set relay OFF immediately
  digitalWrite(RELAY_PIN, RELAY_OFF);

  // Normal status
  digitalWrite(RED_LED, LOW);
  digitalWrite(GREEN_LED, HIGH);

  addLog("System started");

  // Wi-Fi
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.begin(ssid, password);

  Serial.print("Connecting to Wi-Fi");

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println();
  Serial.println("Wi-Fi connected!");

  Serial.print("Dashboard URL: http://");
  Serial.println(WiFi.localIP());

  server.on("/", HTTP_GET, handleRoot);
  server.on("/status", HTTP_GET, handleStatus);
  server.on("/logs", HTTP_GET, handleLogs);

  server.begin();

  addLog("Dashboard server ready");
}

// ========== MAIN LOOP ==========

void loop() {
  server.handleClient();

  int callState = digitalRead(CALL_BUTTON);
  int resetState = digitalRead(RESET_BUTTON);

  // PATIENT CALL BUTTON
  if (lastCallState == HIGH &&
      callState == LOW &&
      !callActive) {

    callActive = true;

    resetGreenActive = false;
    buzzerState = false;
    lastBeepTime = millis();

    digitalWrite(RED_LED, HIGH);
    digitalWrite(GREEN_LED, LOW);

    // Relay initially OFF
    digitalWrite(RELAY_PIN, RELAY_OFF);

    addLog(String("CALL ACTIVE - ") +
           bedNumber + " - " + bedLocation);
  }

  lastCallState = callState;

  // RESET BUTTON
  if (lastResetState == HIGH &&
      resetState == LOW &&
      callActive) {

    callActive = false;
    buzzerState = false;

    resetGreenActive = true;
    greenStartTime = millis();

    digitalWrite(RED_LED, LOW);
    digitalWrite(GREEN_LED, HIGH);

    // Relay OFF immediately
    digitalWrite(RELAY_PIN, RELAY_OFF);

    addLog(String("CALL RESET - ") + bedNumber);
  }

  lastResetState = resetState;

  // BUZZER RELAY CONTROL
  if (callActive) {

    if (millis() - lastBeepTime >= BEEP_INTERVAL) {

      lastBeepTime = millis();
      buzzerState = !buzzerState;

      if (buzzerState) {
        digitalWrite(RELAY_PIN, RELAY_ON);
      } else {
        digitalWrite(RELAY_PIN, RELAY_OFF);
      }
    }

  } else {
    buzzerState = false;
    digitalWrite(RELAY_PIN, RELAY_OFF);
  }

  // GREEN LED AFTER RESET
  if (resetGreenActive &&
      millis() - greenStartTime >= GREEN_DURATION) {

    resetGreenActive = false;

    digitalWrite(GREEN_LED, LOW);

    addLog("Reset complete - LEDs OFF");
  }

  delay(10);
}