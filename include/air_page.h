#pragma once
#include <Arduino.h>

namespace oomi {
const char kAirPage[] PROGMEM = R"AIR(<!doctype html>
<html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<meta name="theme-color" content="#e8f0f5"><title>Room · Oomi</title>
<link rel="icon" type="image/svg+xml" href="/oomi-mark.svg">
<style>
:root{color-scheme:light;--sky:#e8f0f5;--paper:#f8fcfd;--ink:#133345;--muted:#435e6e;--line:#a6bdca;--co:#196d68;--temp:#9a4a30;--rh:#3159a1}
*{box-sizing:border-box}body{margin:0;background:var(--sky);color:var(--ink);font:16px/1.45 system-ui,sans-serif}
main{width:min(860px,100%);margin:auto;padding:0 clamp(16px,4vw,38px) 40px}
header,.tools,footer{display:flex;gap:12px;align-items:center;justify-content:space-between;flex-wrap:wrap}
header{padding:18px 0;border-bottom:1px solid var(--line)}a{color:inherit;text-underline-offset:4px}header strong{font-size:21px;letter-spacing:.04em}
.brand{display:inline-flex;align-items:center;gap:9px}.brand img{display:block}
h1,h2,p{margin:0}h1{font-size:clamp(32px,7vw,52px);letter-spacing:-.06em;line-height:1.04}
h2{font-size:22px;letter-spacing:-.025em}.live{padding:25px 0 18px}.reading{font-variant-numeric:tabular-nums;font-size:clamp(62px,14vw,104px);font-weight:750;letter-spacing:-.075em;line-height:1.06}
.reading+span{margin-left:10px;font-weight:650;white-space:nowrap}.sub{color:var(--muted);font-size:.9rem}.secondary{display:flex;gap:14px 30px;flex-wrap:wrap;border-top:1px solid var(--line);padding:12px 0 0;margin-top:15px}
.secondary strong{display:block;font-size:19px;font-variant-numeric:tabular-nums}.history{background:var(--paper);border:1px solid var(--line);border-radius:22px 22px 6px 6px;padding:clamp(12px,3vw,24px)}
.ranges{display:flex;gap:4px;flex-wrap:wrap}button{font:inherit;font-size:.88rem;cursor:pointer;border:1px solid var(--line);background:var(--paper);color:var(--ink);padding:8px 11px;border-radius:6px;min-height:44px}button[aria-pressed=true]{background:var(--ink);color:white;border-color:var(--ink)}button:disabled{opacity:.58;cursor:default}a:focus-visible,button:focus-visible{outline:3px solid var(--rh);outline-offset:3px}
.plots{margin:12px 0}.plot{border-top:1px solid var(--line);padding:10px 0 0}.plot strong{font-size:.9rem}.plot svg{width:100%;height:113px;display:block}.plot svg text{font:11px system-ui,sans-serif;fill:var(--muted)}footer{margin-top:16px}.dot{color:var(--co)}[hidden]{display:none!important}
main{width:min(800px,100%)}header span{display:flex;gap:16px;font-size:.87rem}header span a{text-decoration:none}header span a:hover{text-decoration:underline}
.live{padding:29px 0 20px}h1{font-size:clamp(26px,5vw,42px);letter-spacing:-.045em}
.reading{font-size:clamp(56px,12vw,88px);letter-spacing:-.065em}
.secondary{gap:12px 28px}.secondary>div{display:flex;gap:9px;align-items:center}
.secondary svg,.window svg{width:20px;height:20px;stroke:currentColor;fill:none;stroke-width:1.7;flex:none}
.live-status{display:flex;align-items:center;gap:9px;min-height:24px}.dot{width:8px;height:8px;border-radius:50%;background:#84978e;flex:none}
.dot.on{background:var(--co);animation:pulse 2s ease-out infinite}
@keyframes pulse{0%,100%{box-shadow:0 0 0 0 #146b5700}30%{box-shadow:0 0 0 5px #146b5733}65%{box-shadow:0 0 0 8px #146b5700}}
@media(prefers-reduced-motion:reduce){.dot.on{animation:none}}
.history{border-radius:15px}.plot svg{height:132px}.plot{padding-top:10px}.plot svg text{font-size:12px}
.plot svg{touch-action:pan-y;cursor:crosshair}.plot svg:focus-visible{outline:2px solid var(--rh);outline-offset:2px}
.clock{display:block;margin-top:6px;color:var(--muted);font-size:.85rem;font-variant-numeric:tabular-nums}
.plots{position:relative}.inspect{position:absolute;z-index:1;pointer-events:none;width:max-content;max-width:100%;padding:7px 10px;background:var(--paper);border:1px solid var(--line);border-radius:7px;font-size:.8rem;box-shadow:0 2px 8px #1333451a}
.inspect strong{display:block}.inspect span{color:var(--muted);display:block;font-variant-numeric:tabular-nums}
#historyStatus{padding:5px 0}#historyStatus.empty{padding:21px 0 13px}
footer.history-tools{border-top:1px solid var(--line);padding-top:8px;gap:4px 12px}
.oomi-app button.window-toggle{display:inline-flex;align-items:center;gap:8px;max-width:100%;padding:4px 3px;background:transparent;border-color:transparent;font-size:.9rem}
.window-state{color:var(--muted);font-size:.85rem}
.window-track{position:relative;flex:none;width:38px;height:22px;border:1px solid #67808f;border-radius:99px;background:#dbe6ec}
.window-track::after{content:"";position:absolute;top:3px;left:3px;width:14px;height:14px;border-radius:50%;background:#435e6e}
.window-toggle[aria-checked=true] .window-track{background:var(--co);border-color:var(--co)}
.window-toggle[aria-checked=true] .window-track::after{left:19px;background:white}
.export-link{display:inline-flex;align-items:center;min-height:44px;font-size:.85rem}
#notice:not(:empty){padding-top:8px}.nerds{margin-top:16px;color:var(--muted);font-size:.85rem}.nerds summary{cursor:pointer;width:fit-content;padding:8px 0}.nerds dl{display:grid;grid-template-columns:repeat(auto-fit,minmax(132px,1fr));gap:12px;margin:6px 0;padding:13px;border:1px solid var(--line);border-radius:8px}.nerds dd{margin:0;font-weight:650;color:var(--ink)}
.room-heading{display:flex;justify-content:space-between;align-items:center;gap:12px}.room-heading h1{overflow-wrap:anywhere}.live-status{flex:none}.live-status .sub{font-size:.8rem}
.secondary{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:12px}.secondary strong{font-size:clamp(20px,5vw,26px)}.secondary>div+div{border-left:1px solid var(--line);padding-left:clamp(10px,3vw,24px)}
.display-action{display:flex;align-items:center;flex-wrap:wrap;gap:8px 14px;margin-top:12px}
#displayNotice:not(:empty){margin-top:6px}
</style><link rel="stylesheet" href="/oomi-app.css"></head>
<body class="oomi-app"><main class="app-shell">
<header class="app-header"><a class="brand" href="/air"><img src="/oomi-mark.svg" width="24" height="24" alt="">Oomi</a><nav aria-label="Oomi pages"><a href="/air" aria-current="page">Room</a><a href="/">Postcard</a><a href="/update">Settings</a></nav></header>
<section class="live" aria-label="Live readings">
<div class="room-heading"><h1 id="roomName">Room</h1><div class="live-status"><span class="dot" id="pulse" aria-hidden="true"></span><span class="sub" id="live" role="status">Waiting</span></div></div>
<time class="clock" id="roomClock" aria-label="India Standard Time"></time>
<p><strong id="co2" class="reading">—</strong><span>ppm CO₂</span></p>
<div class="secondary">
<div><svg viewBox="0 0 24 24" aria-hidden="true"><path d="M10 14V5a2 2 0 0 1 4 0v9a4 4 0 1 1-4 0Z"/><path d="M12 10v7"/></svg><span><span class="sub">Temperature</span><strong id="temperature">—</strong></span></div>
<div><svg viewBox="0 0 24 24" aria-hidden="true"><path d="M12 3c3 5 6 8 6 12a6 6 0 0 1-12 0c0-4 3-7 6-12Z"/></svg><span><span class="sub">Humidity</span><strong id="humidity">—</strong></span></div>
</div>
<div class="display-action" id="displayAction" hidden><span id="displayMode" class="sub">Postcard on display</span><button type="button" id="showRoomReadings">Show room readings</button></div>
<p class="sub" id="displayNotice" role="status"></p>
</section>
<section class="history" aria-labelledby="history-label">
<div class="tools"><h2 id="history-label">History</h2><div class="ranges" aria-label="History range">
<button data-range="1h" aria-pressed="true">1 hour</button><button data-range="8h" aria-pressed="false">8 hours</button><button data-range="24h" aria-pressed="false">24 hours</button><button data-range="7d" aria-pressed="false">7 days</button>
</div></div>
<p class="sub" id="historyStatus" role="status">Loading saved readings…</p>
<div class="plots" id="plots" hidden>
<div class="inspect" id="inspect" aria-live="off" hidden><strong id="inspectTime"></strong><span id="inspectValues"></span></div>
<div class="plot"><strong>CO₂ (ppm)</strong><svg id="chartCo2" tabindex="0" role="img" aria-describedby="inspectValues" aria-label="CO₂ over time"></svg></div>
<div class="plot"><strong>Temperature (°C)</strong><svg id="chartTemp" tabindex="0" role="img" aria-describedby="inspectValues" aria-label="Temperature over time"></svg></div>
<div class="plot"><strong>Relative humidity (%)</strong><svg id="chartRh" tabindex="0" role="img" aria-describedby="inspectValues" aria-label="Relative humidity over time"></svg></div>
</div>
<footer class="history-tools">
<button class="window-toggle" id="windowToggle" type="button" role="switch" aria-label="Window open" aria-checked="false" aria-describedby="windowState" disabled><span>Window</span><span id="windowState" class="window-state">Not logged</span><span class="window-track" aria-hidden="true"></span></button>
<a class="export-link" href="/api/air/export.csv" download>Download CSV</a></footer>
<p id="notice" class="sub" role="status"></p>
</section>
<details class="nerds"><summary>Stats for nerds</summary><dl>
<div><dt>Last sample</dt><dd id="statAge">—</dd></div><div><dt>Samples since boot</dt><dd id="statSamples">—</dd></div>
<div><dt>Device uptime</dt><dd id="statUptime">—</dd></div><div><dt>Free RAM</dt><dd id="statHeap">—</dd></div>
<div><dt>Clock sync</dt><dd id="statClock">—</dd></div><div><dt>Storage</dt><dd id="statStorage">—</dd></div>
</dl></details>
</main>
<script>
'use strict';
const el=id=>document.getElementById(id), spans={'1h':3600,'8h':28800,'24h':86400,'7d':604800};
const metrics={co2:['chartCo2','#196d68',100],temp:['chartTemp','#9a4a30',1],rh:['chartRh','#3159a1',5]};
let range='1h', now=0, rows=[], events=[], request=0, ready=false, marking=false, windowState=null;
let selected=null, pinned=null, selectedPlot=null, pinnedPlot=null;
const plots={};
const zone='Asia/Kolkata', windowToggle=el('windowToggle');
const dateFormat=new Intl.DateTimeFormat('en-IN',{timeZone:zone,day:'numeric',month:'short',year:'numeric'});
const timeFormat=new Intl.DateTimeFormat('en-IN',{timeZone:zone,hour:'numeric',minute:'2-digit',hour12:true});
function formatRoomTime(date){
  return dateFormat.format(date)+' · '+timeFormat.format(date)+' IST';
}
function updateClock(){
  const date=new Date();
  el('roomClock').dateTime=date.toISOString();
  el('roomClock').textContent=formatRoomTime(date);
}
function syncWindow(){
  windowToggle.disabled=!ready||marking;
  windowToggle.setAttribute('aria-checked',String(windowState==='opened'));
  el('windowState').textContent=marking?'Saving…':windowState==='opened'?'Open':windowState==='closed'?'Closed':'Not logged';
}
const ns='http://www.w3.org/2000/svg';
function add(svg,name,attrs,value){
  const node=document.createElementNS(ns,name);
  for(const [key,item] of Object.entries(attrs))node.setAttribute(key,item);
  if(value!==undefined)node.textContent=value;
  svg.append(node);return node;
}
function trace(id,key,color){
  const svg=el(id), w=Math.max(240,Math.round(svg.clientWidth)), h=132;
  const left=44,right=w-14,top=14,bottom=106,start=now-spans[range];
  const visible=rows.filter(r=>r.t>=start && r.t<=now && r[key]!==null);
  svg.replaceChildren();svg.setAttribute('viewBox',`0 0 ${w} ${h}`);
  if(!visible.length)return;
  const vals=visible.map(r=>r[key]);
  const step=metrics[key][2], lo=Math.floor(Math.min(...vals)/step)*step;
  const hi=Math.max(lo+step,Math.ceil(Math.max(...vals)/step)*step);
  const xp=t=>left+(t-start)/spans[range]*(right-left);
  const yp=v=>bottom-(v-lo)/(hi-lo)*(bottom-top);
  for(const v of [lo,hi]){
    const y=yp(v);add(svg,'line',{x1:left,x2:right,y1:y,y2:y,stroke:'#c9d9e1'});
    add(svg,'text',{x:left-5,y:y+4,'text-anchor':'end'},v);
  }
  if(key==='co2'){
    for(const event of events.filter(e=>e.t>=start && e.t<=now)){
      const x=xp(event.t);
      const marker=add(svg,'g',{});
      add(marker,'line',{x1:x,x2:x,y1:top,y2:bottom,stroke:'#83788a','stroke-dasharray':'3 4'});
      add(marker,'title',{},'Window '+(event.open?'opened':'closed')+' at '+formatRoomTime(new Date(event.t*1000)));
    }
  }
  {
    let d='',previous=0;
    for(const r of visible){
      const x=xp(r.t).toFixed(1),y=yp(r[key]).toFixed(1);
      if(!previous || r.t-previous>90) d+=`M${x},${y}l0,.1`;
      else d+=`L${x},${y}`;
      previous=r.t;
    }
    add(svg,'path',{d,fill:'none',stroke:color,'stroke-width':2.2,'stroke-linecap':'round'});
  }
  const label=t=>new Date(t*1000).toLocaleString([],range==='7d'?
    {timeZone:zone,month:'short',day:'numeric'}:{timeZone:zone,hour:'numeric',minute:'2-digit'});
  add(svg,'text',{x:left,y:126},label(start));
  add(svg,'text',{x:right,y:126,'text-anchor':'end'},label(now));
  const cursor=add(svg,'g',{visibility:'hidden','pointer-events':'none','aria-hidden':'true'});
  const line=add(cursor,'line',{y1:top,y2:bottom,stroke:'#526f80','stroke-dasharray':'3 3'});
  const dot=add(cursor,'circle',{r:4,fill:color,stroke:'#fff','stroke-width':1.5});
  plots[key]={start,end:now,left,right,w,h,xp,yp,cursor,line,dot};
}
function select(time, key=selectedPlot){
  const row=time===null?null:rows.find(r=>r.t===time);
  const tip=el('inspect');
  const anchor=plots[key];
  const showTip=row&&anchor&&row.t>=anchor.start&&row.t<=anchor.end;
  selected=row?row.t:null;
  selectedPlot=row?key:null;
  tip.hidden=!showTip;
  if(showTip){
    el('inspectTime').textContent=formatRoomTime(new Date(row.t*1000));
    el('inspectValues').textContent=`${row.co2.toLocaleString()} ppm CO₂  /  ${row.temp.toFixed(1)} °C  /  ${row.rh.toFixed(1)}% RH`;
    const area=el('plots').getBoundingClientRect();
    const svg=el(metrics[key][0]), matrix=svg.getScreenCTM();
    if(matrix){
      const point=new DOMPoint(anchor.xp(row.t),anchor.yp(row[key])).matrixTransform(matrix);
      const x=point.x-area.left, width=tip.offsetWidth;
      const left=x+12+width<=area.width?x+12:Math.max(0,x-width-12);
      const top=Math.max(0,Math.min(point.y-area.top-22,area.height-tip.offsetHeight));
      tip.style.left=left+'px';tip.style.top=top+'px';
    }
  }
  for(const [key,p] of Object.entries(plots)){
    const show=row&&row.t>=p.start&&row.t<=p.end;
    p.cursor.setAttribute('visibility',show?'visible':'hidden');
    if(!show)continue;
    const x=p.xp(row.t);
    p.line.setAttribute('x1',x);p.line.setAttribute('x2',x);
    p.dot.setAttribute('cx',x);p.dot.setAttribute('cy',p.yp(row[key]));
  }
}
function nearest(t){
  let lo=0,hi=rows.length;
  while(lo<hi){
    const mid=(lo+hi)>>1;
    if(rows[mid].t<t)lo=mid+1;else hi=mid;
  }
  const a=rows[lo-1],b=rows[lo];
  return a&&(!b||t-a.t<=b.t-t)?a:b;
}
for(const [key,[id]] of Object.entries(metrics)){
  const svg=el(id);
  function point(e,pin){
    const p=plots[key], matrix=svg.getScreenCTM();
    if(!p||!matrix)return;
    const x=new DOMPoint(e.clientX,e.clientY).matrixTransform(matrix.inverse()).x;
    const fraction=Math.max(0,Math.min(1,(x-p.left)/(p.right-p.left)));
    const row=nearest(p.start+fraction*(p.end-p.start));
    if(!row)return;
    if(pin){pinned=row.t;pinnedPlot=key;}
    if(selected!==row.t||selectedPlot!==key)select(row.t,key);
  }
  svg.addEventListener('pointermove',e=>{if(e.pointerType==='mouse')point(e,false);});
  svg.addEventListener('pointerleave',()=>select(pinned,pinnedPlot));
  svg.addEventListener('click',e=>{if(e.detail)point(e,true);});
  svg.addEventListener('keydown',e=>{
    if(e.key==='Escape'){pinned=null;select(null);return;}
    if(e.key!=='ArrowLeft'&&e.key!=='ArrowRight')return;
    if(!rows.length)return;
    e.preventDefault();
    const i=rows.findIndex(r=>r.t===selected);
    const next=i<0?rows.length-1:Math.max(0,Math.min(rows.length-1,i+(e.key==='ArrowLeft'?-1:1)));
    el('inspect').setAttribute('aria-live','polite');
    pinned=rows[next].t;pinnedPlot=key;select(pinned,key);
  });
  svg.addEventListener('blur',()=>el('inspect').setAttribute('aria-live','off'));
}
function draw(){
  const hasData=rows.length>=2;
  el('plots').hidden=!hasData;
  if(!hasData)return;
  for(const [key,[id,color]] of Object.entries(metrics))trace(id,key,color);
  if(pinned!==null&&!rows.some(r=>r.t===pinned))pinned=null;
  select(selected??pinned,selected!==null?selectedPlot:pinnedPlot);
}
async function loadRoom(){
  try{
    const reply=await fetch('/api/air/room',{cache:'no-store'});
    if(!reply.ok)return;
    const name=await reply.text();
    el('roomName').textContent=name;
    document.title=name+' · Oomi';
  }catch{}
}
let switchingDisplay=false;
async function refreshDisplayMode(){
  if(switchingDisplay)return;
  try{
    const reply=await fetch('/api/status',{cache:'no-store'});
    if(!reply.ok||switchingDisplay)return;
    const state=await reply.json();
    if(switchingDisplay)return;
    el('displayAction').hidden=state.mode!=='postcard';
    el('displayMode').textContent=state.playing?'Birthday animation playing':'Postcard on display';
    el('showRoomReadings').disabled=Boolean(state.playing);
  }catch{}
}
el('showRoomReadings').onclick=async()=>{
  if(switchingDisplay)return;
  switchingDisplay=true;
  el('showRoomReadings').disabled=true;
  el('displayNotice').textContent='Switching the display…';
  try{
    const reply=await fetch('/api/oomi',{method:'POST',headers:{'X-Oomi-Action':'show-room'}});
    if(!reply.ok){el('displayNotice').textContent=await reply.text();return;}
    el('displayAction').hidden=true;
    el('displayNotice').textContent='Room readings will be back on the next sensor reading.';
  }catch{el('displayNotice').textContent='Could not reach Oomi. Try again.';}
  finally{switchingDisplay=false;el('showRoomReadings').disabled=false;refreshDisplayMode();}
};
async function refreshLive(){
  try{
    const reply=await fetch('/api/air/now',{cache:'no-store'});if(!reply.ok)throw Error();
    const state=await reply.json(),s=state.sample;
    const wasReady=ready;
    now=state.time;ready=Boolean(now&&state.storage);
    el('co2').textContent=s?s.co2.toLocaleString():'—';
    el('temperature').textContent=s?s.temperature.toFixed(1)+' °C':'—';
    el('humidity').textContent=s?s.humidity.toFixed(0)+'%':'—';
    windowState=state.windowAt?(state.windowOpen?'opened':'closed'):null;
    syncWindow();
    el('pulse').classList.toggle('on',Boolean(s&&s.age<=20));
    el('statAge').textContent=s?s.age+' s ago':'—';
    el('statSamples').textContent=state.samples.toLocaleString();
    el('statUptime').textContent=Math.floor(state.uptime/60)+' min '+state.uptime%60+' s';
    el('statHeap').textContent=(state.heap/1024).toFixed(1)+' KiB';
    el('statClock').textContent=now?'Synced':'Waiting';
    el('statStorage').textContent=state.storage?'Ready':'Unavailable';
    el('live').textContent=!s?'Waiting':s.age>20?'Stale':'Live';
    if(!now)el('historyStatus').textContent='Waiting for the clock to sync. Live readings still work.';
    else if(!state.storage)el('historyStatus').textContent='Could not write to local storage. Live readings still work.';
    if(ready&&!wasReady)refreshHistory();
  }catch{
    ready=false;syncWindow();
    el('pulse').classList.remove('on');
    el('live').textContent='Offline';
  }
}
async function refreshHistory(){
  const token=++request;
  try{
    const reply=await fetch('/api/air/history?range='+range,{cache:'no-store'});
    if(!reply.ok)throw Error();
    const data=(await reply.text()).trim().split('\n').slice(1).map(line=>line.split(','));
    if(token!==request)return;
    rows=data.filter(r=>Number(r[5])>0).map(r=>({t:+r[0],co2:+r[1],temp:+r[3],rh:+r[4]})).sort((a,b)=>a.t-b.t);
    events=data.filter(r=>r[6]==='window_opened'||r[6]==='window_closed').map(r=>({t:+r[0],open:r[6]==='window_opened'}));
    el('historyStatus').classList.toggle('empty',rows.length<2);
    el('historyStatus').textContent=rows.length>=2?`${rows.length.toLocaleString()} minutes recorded`:
      rows.length?'First minute saved. The chart starts with the next reading.':'No saved minutes in this range yet.';
    draw();
  }catch{
    if(token===request&&ready)el('historyStatus').textContent='Could not load history. Oomi will try again.';
  }
}
document.querySelectorAll('[data-range]').forEach(button=>button.onclick=()=>{
  range=button.dataset.range;
  document.querySelectorAll('[data-range]').forEach(b=>b.setAttribute('aria-pressed',String(b===button)));
  rows=[];events=[];selected=pinned=null;draw();el('historyStatus').textContent='Loading saved readings…';refreshHistory();
});
windowToggle.onclick=async()=>{
  if(!ready||marking)return;
  const action=windowState==='opened'?'closed':'opened';
  marking=true;syncWindow();
  try{
    const reply=await fetch('/api/air/window',{method:'POST',headers:{'X-Oomi-Action':'window'},body:action});
    el('notice').textContent=reply.ok?'':await reply.text();
    if(reply.ok){await refreshLive();await refreshHistory();}
  }catch{el('notice').textContent='Could not confirm the window setting. Check Wi-Fi and try again.';await refreshLive();}
  finally{marking=false;syncWindow();}
};
window.addEventListener('resize',draw);
refreshLive();
refreshDisplayMode();
loadRoom();
updateClock();setInterval(updateClock,1000);
setInterval(refreshLive,5000);setInterval(refreshDisplayMode,5000);setInterval(refreshHistory,60000);
</script></body></html>)AIR";
}  // namespace oomi
