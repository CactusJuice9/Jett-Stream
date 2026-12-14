#pragma once
// The whole web interface: one small page that talks to the /api/* endpoints in net.cpp.
// JETT_ICON is used both as the browser tab icon and as the logo.
#define JETT_ICON "<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 40 32'>" \
  "<g fill='%237cc4ec'><path d='M3 14.5H22c3.6 0 5.8.7 6.6 1.5-.8.8-3 1.5-6.6 1.5H3z'/>" \
  "<path d='M11 14.5h6.5L12.6 5H9.8zM11 17.5h6.5L12.6 27H9.8zM3 14.5h3L4.2 9.5H2.6zM3 17.5h3l-1.8 5H2.6z'/></g>" \
  "<g fill='none' stroke='%23f2a65a' stroke-width='2' stroke-linecap='round' stroke-linejoin='round'>" \
  "<path d='M31.2 10q2.4 1.5 0 3t0 3t0 3t0 3'/>" \
  "<path d='M36 7q2.4 1.5 0 3t0 3t0 3t0 3t0 3t0 3'/></g></svg>"

static const char WEB_PAGE[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Jett-Stream</title>
<link rel="icon" href="data:image/svg+xml,)HTML" JETT_ICON R"HTML(">
<style>
:root{color-scheme:dark;--bg:#121314;--card:#1c1e20;--card2:#24272a;--fg:#e8e9ea;--mut:#9a9ea3;--line:#33373b;--acc:#7cc4ec;--warm:#f2a65a;--ok:#7bd88f}
*{box-sizing:border-box}body{margin:0;font:15px/1.45 system-ui,sans-serif;background:var(--bg);color:var(--fg)}
main{max-width:660px;margin:0 auto;padding:14px 14px 40px}
header{display:flex;align-items:center;gap:10px;margin:4px 0 12px}header img{width:44px;height:35px}
header h1{font-size:21px;margin:0;flex:1}.pill{display:inline-block;padding:2px 9px;border-radius:99px;border:1px solid var(--line);font-size:12.5px;color:var(--mut);margin-left:4px}
.pill.on{color:var(--ok);border-color:var(--ok)}
nav{display:flex;gap:6px;margin-bottom:12px}nav button{flex:1;background:var(--card);color:var(--mut);border:1px solid var(--line);padding:9px 4px;border-radius:8px;font-weight:600}
nav button.sel{color:var(--fg);border-color:var(--acc);background:var(--card2)}
section{background:var(--card);border:1px solid var(--line);border-radius:10px;padding:14px;margin-bottom:12px}
h2{font-size:15px;margin:0 0 10px}.row{display:flex;align-items:center;gap:10px;margin:7px 0}.row label{flex:0 0 105px;color:var(--mut)}
.toys{display:flex;gap:8px;flex-wrap:wrap}.toys button{flex:1;min-width:120px;text-align:left;padding:10px}.toys small{display:block;color:var(--mut);font-weight:400}
button{padding:7px 13px;border:1px solid var(--line);border-radius:7px;background:var(--card2);color:var(--fg);cursor:pointer;font:inherit}
button.pri{background:var(--acc);border-color:var(--acc);color:#0d1a22;font-weight:600}button.sel{border-color:var(--acc);box-shadow:inset 0 0 0 1px var(--acc)}
input[type=range]{flex:1;accent-color:var(--warm)}input[type=text],input[type=number],input[type=password]{flex:1;min-width:0;padding:6px 8px;border:1px solid var(--line);border-radius:6px;background:var(--bg);color:var(--fg)}
.bar{flex:1;height:10px;background:var(--bg);border:1px solid var(--line);border-radius:6px;overflow:hidden}.bar i{display:block;height:100%;width:0;background:var(--warm);transition:width .15s}
.val{min-width:150px;text-align:right;font-variant-numeric:tabular-nums;color:var(--mut);font-size:13px}
.help{font-size:12px;color:var(--mut);margin:-3px 0 9px 115px}.msg{font-size:13px;min-height:18px;color:var(--mut);margin-top:6px}
.note{color:var(--mut);font-size:13.5px;margin:0 0 8px}code{background:var(--bg);border:1px solid var(--line);border-radius:4px;padding:1px 5px;color:var(--acc)}
details summary{cursor:pointer;color:var(--mut);margin:6px 0}.hide{display:none}
h3{font-size:13.5px;color:var(--acc);margin:12px 0 2px}
.dual{position:relative;flex:1;height:22px}.dual .trk,.dual .fil{position:absolute;top:9px;height:4px;border-radius:2px}
.dual .trk{left:0;right:0;background:var(--line)}.dual .fil{background:var(--warm)}
.dual input{position:absolute;left:0;top:0;width:100%;height:22px;margin:0;background:none;pointer-events:none;-webkit-appearance:none;appearance:none}
.dual input::-webkit-slider-runnable-track{background:none}.dual input::-moz-range-track{background:none}
.dual input::-webkit-slider-thumb{pointer-events:auto;-webkit-appearance:none;width:17px;height:17px;border-radius:50%;background:var(--warm);border:2px solid var(--bg);cursor:pointer}
.dual input::-moz-range-thumb{pointer-events:auto;width:15px;height:15px;border-radius:50%;background:var(--warm);border:2px solid var(--bg);cursor:pointer}
</style></head><body><main>
<header><img src="data:image/svg+xml,)HTML" JETT_ICON R"HTML(" alt=""><h1>Jett-Stream</h1>
<span id="pApp" class="pill">Lovense</span><span id="pTc" class="pill">TCode</span></header>
<nav><button data-t="lv">Lovense</button><button data-t="tc">TCode (MFP)</button><button data-t="sys">System</button></nav>

<div id="tab-lv">
<section><h2>Toy</h2><div class="toys">
<button data-toy="0">Edge<small>2 motors, separate</small></button>
<button data-toy="1">Diamo<small>both motors together</small></button></div>
<div class="msg">Switching disconnects the app and restarts. Each toy has its own Bluetooth address, so add it in the Lovense app once.</div></section>
<section><h2>Motors</h2><div id="lvBars"></div>
<details><summary>Test with the settings below</summary>
<div class="row"><label>Motor 1</label><input type="range" id="t0" min="0" max="100" value="0"><span class="val" id="v0" style="min-width:40px">0</span></div>
<div class="row"><label>Motor 2</label><input type="range" id="t1" min="0" max="100" value="0"><span class="val" id="v1" style="min-width:40px">0</span></div>
<div class="row"><label></label><button onclick="stopAll()">Stop</button></div></details></section>
<section><h2>Feel</h2><p class="note">How Lovense levels turn into motor power: scale, then offset, then the power range (its low end skips the dead zone where the motor doesn't spin). Changes save when you let go of a slider.</p>
<div id="feel"></div></section>
<section><h2>Lovense advanced</h2><div data-g="Lovense"></div></section>
</div>

<div id="tab-tc" class="hide">
<section><h2>Connection</h2>
<p class="note">MultiFunPlayer: WebSocket <code id="wsUrl"></code> or UDP <code id="udpUrl"></code>.</p>
<p class="note">TCode is passed through raw: <code>V0</code> → motor 1, <code>V1</code> → motor 2, 0–100 % power. Set range, scale and offset in MultiFunPlayer — the Lovense feel settings don't apply here.</p>
<div class="row"><label>Status</label><span id="tcState">-</span></div></section>
<section><h2>Output</h2><div id="tcBars"></div></section>
<section><h2>Settings</h2><div data-g="TCode"></div></section>
</div>

<div id="tab-sys" class="hide">
<section><h2>Sources</h2><p class="note" id="lockNote"></p><div data-g="Sources"></div></section>
<section><h2>WiFi</h2><p class="note" id="wifiNote"></p><div data-g="WiFi"></div></section>
<section><h2>Hardware</h2><div data-g="Hardware"></div><div data-g="System"></div></section>
<section><h2>Firmware</h2><p class="note">Version <span id="ver"></span>. Upload <code>JettStream.ino.bin</code> from the build folder.</p>
<form id="fw"><div class="row"><input type="file" id="file" accept=".bin"><button class="pri">Upload</button></div></form>
<div class="msg" id="fmsg"></div>
<div class="row"><button onclick="reboot()">Restart Jett-Stream</button></div></section>
</div>
<div class="msg" id="smsg"></div>
</main><script>
const $=id=>document.getElementById(id);let tab=null,first=true;
async function api(p,o){const r=await fetch(p,o);return (r.headers.get('content-type')||'').includes('json')?r.json():r.text()}
function show(t){tab=t;for(const x of ['lv','tc','sys'])$('tab-'+x).classList.toggle('hide',x!=t);
document.querySelectorAll('nav button').forEach(b=>b.classList.toggle('sel',b.dataset.t==t))}
document.querySelectorAll('nav button').forEach(b=>b.onclick=()=>show(b.dataset.t));
function bars(id){$(id).innerHTML=[1,2].map(i=>'<div class="row"><label>Motor '+i+'</label><div class="bar"><i></i></div><span class="val"></span></div>').join('')}
bars('lvBars');bars('tcBars');
function fill(id,s){$(id).querySelectorAll('.row').forEach((r,i)=>{r.querySelector('i').style.width=s.p[i]+'%';
r.querySelector('.val').textContent=(s.o[i]=='tcode'?'':'level '+Math.round(s.m[i]*100)+' % → ')+'power '+s.p[i]+' %'+(s.o[i]!='-'?' ('+s.o[i]+')':'')})}
async function poll(){try{const s=await api('/api/status');const tcOn=s.tcAge>=0&&s.tcAge<3000;
$('pApp').className='pill'+(s.app?' on':'');$('pApp').textContent=s.app?'Lovense ✓':'Lovense';
$('pTc').className='pill'+(tcOn?' on':'');$('pTc').textContent=tcOn?'TCode ✓':'TCode';
if(first){first=false;show(s.app?'lv':'tc')}
document.querySelectorAll('[data-toy]').forEach(b=>b.classList.toggle('sel',b.dataset.toy==s.toy));
fill('lvBars',s);fill('tcBars',s);
$('tcState').textContent=s.tcAge<0?'nothing received yet':tcOn?'receiving':'idle for '+Math.round(s.tcAge/1000)+' s';
$('wsUrl').textContent='ws://'+s.host+'.local/ws';$('udpUrl').textContent=s.host+'.local:'+s.udp;
$('lockNote').textContent='Now: '+['both inputs (last command wins)','Lovense only','TCode only'][s.lock]+(s.switch?' — set by the switch':'');
$('wifiNote').textContent=s.wifi;$('ver').textContent=s.version}catch(e){}}
setInterval(poll,600);poll();
for(const i of [0,1]){const t=$('t'+i);t.oninput=()=>{$('v'+i).textContent=t.value;fetch('/api/motor?m='+i+'&v='+(t.value/100))}}
function stopAll(){fetch('/api/stop');for(const i of [0,1]){$('t'+i).value=0;$('v'+i).textContent=0}}
document.querySelectorAll('[data-toy]').forEach(b=>b.onclick=async()=>{
await api('/api/set',{method:'POST',body:new URLSearchParams({key:'toy',value:b.dataset.toy})});reboot()});
function save(k,v){return api('/api/set',{method:'POST',body:new URLSearchParams({key:k,value:v})}).then(r=>$('smsg').textContent=r)}
function slider(box,label,key,min,max,val,unit){const r=document.createElement('div');r.className='row';
r.innerHTML='<label>'+label+'</label><input type="range" min="'+min+'" max="'+max+'" value="'+val+'"><span class="val" style="min-width:64px"></span>';
const i=r.querySelector('input'),o=r.querySelector('.val');const upd=()=>o.textContent=(key.includes('Offset')&&i.value>0?'+':'')+i.value+unit;upd();
i.oninput=upd;i.onchange=()=>save(key,i.value);box.appendChild(r)}
function dual(box,label,kLo,kHi,lo,hi){const r=document.createElement('div');r.className='row';
r.innerHTML='<label>'+label+'</label><div class="dual"><div class="trk"></div><div class="fil"></div><input type="range" min="0" max="100" value="'+lo+'"><input type="range" min="0" max="100" value="'+hi+'"></div><span class="val" style="min-width:64px"></span>';
const [a,b]=r.querySelectorAll('input'),f=r.querySelector('.fil'),o=r.querySelector('.val');
const upd=e=>{let x=+a.value,y=+b.value;if(x>y){if(e&&e.target==a)a.value=x=y;else b.value=y=x}
f.style.left=x+'%';f.style.width=(y-x)+'%';o.textContent=x+'–'+y+' %'};upd();
a.oninput=b.oninput=upd;a.onchange=()=>save(kLo,a.value);b.onchange=()=>save(kHi,b.value);box.appendChild(r)}
function feel(v){const box=$('feel');box.innerHTML='';
for(const m of [1,2]){const h=document.createElement('h3');h.textContent='Motor '+m;box.appendChild(h);
dual(box,'Power range','m'+m+'Min','m'+m+'Max',v['m'+m+'Min'],v['m'+m+'Max']);
slider(box,'Scale','m'+m+'Scale',0,200,v['m'+m+'Scale'],' %');slider(box,'Offset','m'+m+'Offset',-100,100,v['m'+m+'Offset'],' %')}
const h=document.createElement('h3');h.textContent='Both motors';box.appendChild(h);
slider(box,'Kick-start','kickMs',0,500,v.kickMs,' ms');
const n=document.createElement('div');n.className='help';n.style.marginLeft='0';n.textContent='Kick-start: full power for this long when a motor starts from off (helps stiff motors). 0 = off.';box.appendChild(n)}
async function load(){const list=await api('/api/settings');const v={};for(const s of list)v[s.key]=s.value;feel(v);
for(const s of list){if(s.key=='toy'||s.group=='Feel')continue;const box=document.querySelector('[data-g="'+s.group+'"]');if(!box)continue;
const row=document.createElement('div');row.className='row';const type=s.secret?'password':s.type=='str'?'text':'number';
row.innerHTML='<label>'+s.key+'</label><input type="'+type+'"><button>Save</button>';
const inp=row.querySelector('input');inp.value=s.value;if(s.secret)inp.placeholder='(unchanged)';
row.querySelector('button').onclick=async()=>{if(s.secret&&!inp.value){$('smsg').textContent='type a new value first';return}
const r=await api('/api/set',{method:'POST',body:new URLSearchParams({key:s.key,value:inp.value})});$('smsg').textContent=r};
box.appendChild(row);const h=document.createElement('div');h.className='help';h.textContent=s.help+(s.reboot?' (restart to apply)':'');box.appendChild(h)}}
load();
async function reboot(){await fetch('/api/reboot');$('smsg').textContent='restarting…';setTimeout(()=>location.reload(),7000)}
$('fw').onsubmit=e=>{e.preventDefault();const f=$('file').files[0];if(!f)return;const x=new XMLHttpRequest();
x.upload.onprogress=p=>$('fmsg').textContent='uploading '+Math.round(p.loaded/p.total*100)+' %';
x.onload=()=>{$('fmsg').textContent=x.responseText;if(x.status==200)setTimeout(()=>location.reload(),9000)};
const d=new FormData();d.append('fw',f);x.open('POST','/update');x.send(d)};
</script></body></html>)HTML";
