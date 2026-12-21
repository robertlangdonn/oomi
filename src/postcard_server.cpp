#include "postcard_server.h"
#include "postcard_page_gzip.h"
#include "embedded_web_page.h"
#include "release_updater.h"
#include "app_shell.h"

#include <ESPmDNS.h>
#include <Update.h>
#include <esp_arduino_version.h>
#include <esp_random.h>

#include <algorithm>
#include <new>
#include <utility>

#include "board_pins.h"

namespace oomi {
namespace {
const char kChangeWifiPage[] PROGMEM=R"WIFI(<!doctype html><html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>Change Wi-Fi · Oomi</title>
<style>body{max-width:360px;padding:20px;margin:28px auto;background:#e8f0f5;color:#133345;font:16px/1.5 system-ui}button{font:inherit;padding:10px 15px;min-height:44px;background:#133345;color:white;border:0;border-radius:7px}a{color:inherit}</style>
<link rel="icon" type="image/svg+xml" href="/oomi-mark.svg">
<strong><img src="/oomi-mark.svg" width="24" height="24" alt="" style="vertical-align:middle;margin-right:8px">Oomi</strong>
<h1>Change Wi-Fi</h1><p>Keep Oomi powered on. When you’re ready, hold its BOOT button and scan the setup QR code on the screen.</p>
<button id="start">Prepare setup</button><p id="status" role="status"></p><a href="/air">Back to dashboard</a>
<script>const button=document.getElementById('start'),status=document.getElementById('status');
button.onclick=async()=>{button.disabled=true;try{const r=await fetch('/api/wifi/change',{method:'POST',headers:{'X-Oomi-Action':'wifi'}});status.textContent=await r.text();}catch{status.textContent='Could not reach Oomi. Try again.';}finally{button.disabled=false;}};
</script></html>)WIFI";

constexpr std::size_t kAnimationFrames = 5;
constexpr std::uint8_t kAnimatedCardsBetweenCleans = 5;
struct BirthdaySlide {
  const char* word;
  std::size_t visibleCharacters;  // Zero displays the full word.
  std::uint32_t holdMs;
  bool lightCandle;
};
constexpr BirthdaySlide kBirthdaySlides[] = {
    {"HAPPY", 0, 1000, true}, {"BIRTHDAY", 0, 1300, true},
    {"BABY!", 1, 80, false}, {"BABY!", 2, 80, false},
    {"BABY!", 3, 80, false}, {"BABY!", 4, 80, false},
    {"BABY!", 5, 1200, true},
};
constexpr std::size_t kBirthdaySlideCount =
    sizeof(kBirthdaySlides) / sizeof(kBirthdaySlides[0]);
constexpr std::array<gpio_num_t, 3> kCandlePins = {
    pins::kCandleHappy, pins::kCandleBirthday, pins::kCandleBaby};
constexpr std::uint8_t kFirstCandleChannel = 0;
constexpr std::uint32_t kCandleTickMs = 40;
constexpr int kCandleMax = 255;
constexpr std::uint32_t kUpdateWindowMs = 120000;
constexpr std::uint32_t kBootHoldMs = 2000;
constexpr int kBootButton = 9;

const char kUpdatePage[] PROGMEM = R"OTA(<!doctype html>
<html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<meta name="theme-color" content="#e8f0f5">
<title>Update Oomi</title><style>
:root{color-scheme:light;--sky:#e8f0f5;--paper:#f8fcfd;--ink:#133345;--muted:#435e6e;--line:#a6bdca;--accent:#196d68}
*{box-sizing:border-box}body{margin:0;background:var(--sky);color:var(--ink);font:1rem/1.5 system-ui,sans-serif}
.shell{width:min(640px,100%);margin:auto;padding:0 clamp(16px,5vw,32px)}
header{display:flex;align-items:center;justify-content:space-between;gap:12px;flex-wrap:wrap;border-bottom:1px solid var(--line);padding:12px 0}
.brand{display:inline-flex;gap:8px;align-items:center;font-weight:750;font-size:1.15rem}
nav{display:flex;gap:2px;flex-wrap:wrap}a{color:var(--ink);text-underline-offset:4px}
nav a,.brand{display:inline-flex;align-items:center;min-height:44px;text-decoration:none}
nav a{padding:0 9px;border-radius:8px;font-size:.88rem}nav a[aria-current]{background:#d4e4ed;font-weight:700}
main{padding:clamp(22px,6vw,42px) 0 24px}h1{margin:0 0 3px;font-size:clamp(32px,8vw,48px);line-height:1.05;letter-spacing:-.045em}
p{margin:0}.version{color:var(--muted);font-size:.9rem}.panel{margin:20px 0;background:var(--paper);border:1px solid var(--line);border-radius:16px;padding:16px}
.status{display:flex;gap:10px;align-items:baseline;min-height:24px;margin-bottom:12px;font-weight:650}.status::before{content:"";width:8px;height:8px;background:var(--accent);border-radius:50%;flex:none}
.actions{display:flex;flex-wrap:wrap;gap:8px}.actions button{flex:1 1 auto}
.section-title{font-size:1.1rem;letter-spacing:-.015em;margin:0 0 8px}
.room-edit{display:flex;align-items:end;gap:8px;flex-wrap:wrap}.room-edit label{flex:1 1 180px;min-width:0}
.room-edit input{width:100%;min-width:0}.room-edit button{flex:none}
.room-notice:not(:empty){margin-top:8px;color:var(--muted);font-size:.9rem}
button,input{font:inherit;max-width:100%;min-height:44px}
button{padding:8px 13px;border:1px solid var(--line);border-radius:9px;background:var(--paper);color:var(--ink);cursor:pointer;font-weight:650}
button.primary{background:var(--ink);border-color:var(--ink);color:#fff}button:disabled{opacity:.6;cursor:default}
:focus-visible{outline:3px solid var(--accent);outline-offset:3px}[hidden]{display:none!important}
details{border-top:1px solid var(--line)}details:last-of-type{border-bottom:1px solid var(--line)}
summary{min-height:48px;align-content:center;font-weight:650;cursor:pointer}
details p{color:var(--muted);font-size:.9rem}details p:not(:empty){padding-bottom:10px}
details form{display:grid;justify-items:start;gap:10px;padding-bottom:12px}label{display:grid;gap:4px;font-size:.9rem;max-width:100%}
input{color:var(--ink)}input:not([type=file]){border:1px solid var(--line);border-radius:7px;background:var(--paper);padding:7px 10px}
input::file-selector-button{font:inherit;color:var(--ink);background:var(--paper);border:1px solid var(--line);border-radius:7px;min-height:40px;padding:4px 9px;margin-right:8px}
footer{color:var(--muted);display:flex;justify-content:space-between;align-items:center;gap:8px;flex-wrap:wrap;font-size:.85rem;padding:0 0 20px}
footer a{display:inline-flex;align-items:center;min-height:44px}
</style>
<link rel="icon" type="image/svg+xml" href="/oomi-mark.svg">
<link rel="stylesheet" href="/oomi-app.css">
<body class="oomi-app"><div class="app-shell">
<header class="app-header"><a class="brand" href="/air"><img src="/oomi-mark.svg" width="24" height="24" alt="">Oomi</a>
<nav aria-label="Oomi pages"><a href="/air">Room</a><a href="/">Postcard</a><a href="/update" aria-current="page">Settings</a></nav></header>
<main>
<h1 class="app-title">Settings</h1>
<section class="panel" aria-labelledby="room-settings-title">
<h2 id="room-settings-title" class="section-title">Room</h2>
<form id="roomForm" class="room-edit"><label>Room name<input id="roomInput" required disabled></label>
<button id="saveRoom" disabled>Save name</button><button type="button" id="reloadRoom" hidden>Try again</button></form>
<p id="roomNotice" class="room-notice" role="status"></p>
</section>
<section class="panel" aria-labelledby="wifi-settings-title">
<h2 id="wifi-settings-title" class="section-title">Wi-Fi</h2>
<p id="connectedWifi" class="status">Reading Wi-Fi status…</p>
<p class="version">To switch networks, prepare setup, then hold BOOT for two seconds and scan Oomi’s QR code.</p>
<button type="button" id="prepareWifi">Prepare Wi-Fi setup</button>
<p id="wifiNotice" class="room-notice" role="status"></p>
</section>
<section class="panel" aria-label="Updates over Wi-Fi">
<h2 class="section-title">Firmware</h2>
<p id="installedVersion" class="version">Reading installed version…</p>
<p id="officialStatus" class="status" role="status">Checking for updates…</p>
<progress id="updateProgress" class="oomi-progress" aria-label="Firmware update in progress" hidden></progress>
<div class="actions">
<button type="button" class="primary" id="installOfficial" hidden>Install update</button>
<button type="button" id="checkOfficial">Check for updates</button>
</div></section>
<details><summary>Install from a file</summary>
<form id="signed-update"><label>Signed Oomi update (.oomi)
<input required type="file"></label><button>Install signed update</button></form>
<p id="signed-status" role="status"></p></details>
<details><summary>Install a custom build</summary>
<p>While Oomi is running, hold its BOOT button for two seconds. Enter the eight-digit code on its screen. The code is valid for two minutes.</p>
<form id="update"><label>Code <input id="code" required inputmode="numeric" pattern="[0-9]{8}" maxlength="8" autocomplete="off"></label>
<label>Firmware (.bin) <input id="firmware" required type="file" accept=".bin"></label>
<button>Install firmware</button></form><p id="result" role="status"></p></details>
</main>
<footer class="app-footer"><span>Local Wi-Fi</span></footer>
</div>
<script>
const form=document.getElementById('update'),button=form.querySelector('button'),result=document.getElementById('result');
const check=document.getElementById('checkOfficial'),install=document.getElementById('installOfficial'),official=document.getElementById('officialStatus');
let release='';
const installed=document.getElementById('installedVersion');
const updateProgress=document.getElementById('updateProgress');
function busy(control,on){control.setAttribute('aria-busy',String(on));}
async function loadConnectedWifi(){
  const label=document.getElementById('connectedWifi');
  try{
    const reply=await fetch('/api/wifi/current',{cache:'no-store'});
    if(!reply.ok)throw Error();
    const name=await reply.text();
    label.textContent=name?'Connected to '+name:'Not connected';
  }catch{label.textContent='Wi-Fi status unavailable';}
}
const prepareWifi=document.getElementById('prepareWifi'),wifiNotice=document.getElementById('wifiNotice');
prepareWifi.onclick=async()=>{
  prepareWifi.disabled=true;
  busy(prepareWifi,true);
  wifiNotice.textContent='Preparing…';
  try{
    const response=await fetch('/api/wifi/change',{method:'POST',headers:{'X-Oomi-Action':'wifi'}});
    wifiNotice.textContent=await response.text();
  }catch{wifiNotice.textContent='Could not reach Oomi. Try again.';}
  finally{prepareWifi.disabled=false;busy(prepareWifi,false);}
};
const roomForm=document.getElementById('roomForm'),roomInput=document.getElementById('roomInput'),
      saveRoom=document.getElementById('saveRoom'),reloadRoom=document.getElementById('reloadRoom'),
      roomNotice=document.getElementById('roomNotice');
let savedRoom='';
async function loadRoom(){
  roomInput.disabled=saveRoom.disabled=true;reloadRoom.hidden=true;
  roomNotice.textContent='Loading room name…';
  try{
    const response=await fetch('/api/air/room',{cache:'no-store'});
    if(!response.ok)throw Error();
    roomInput.value=savedRoom=await response.text();
    roomInput.disabled=false;roomNotice.textContent='';
  }catch{roomNotice.textContent='Could not load the room name.';reloadRoom.hidden=false;}
}
reloadRoom.onclick=loadRoom;
roomInput.oninput=()=>{saveRoom.disabled=roomInput.value.trim()===savedRoom;roomNotice.textContent='';};
roomForm.onsubmit=async event=>{
  event.preventDefault();
  const name=roomInput.value.trim();
  if(name===savedRoom)return;
  if(!name||Array.from(name).length>30){roomNotice.textContent='Enter a room name of up to 30 characters.';return;}
  roomInput.disabled=saveRoom.disabled=true;
  busy(saveRoom,true);
  roomNotice.textContent='Saving…';
  try{
    const response=await fetch('/api/air/room',{method:'POST',headers:{'X-Oomi-Action':'rename-room'},body:name});
    const result=await response.text();
    if(response.ok)roomInput.value=savedRoom=result;
    roomNotice.textContent=response.ok?'Room name saved.':result;
  }catch{roomNotice.textContent='Could not reach Oomi. Try saving again.';}
  finally{roomInput.disabled=false;saveRoom.disabled=roomInput.value.trim()===savedRoom;busy(saveRoom,false);}
};
function showVersion(version){
  installed.textContent=version&&version!=='0'?'Installed: release '+version:'Installed version unavailable';
}
async function waitForRelease(expected){
  const deadline=Date.now()+90000;
  let lastVersion='';
  while(Date.now()<deadline){
    await new Promise(resolve=>setTimeout(resolve,1800));
    const controller=new AbortController();
    const timer=setTimeout(()=>controller.abort(),4000);
    try{
      const reply=await fetch('/api/release/installed',{cache:'no-store',signal:controller.signal});
      if(!reply.ok)continue;
      lastVersion=(await reply.text()).trim();
      if(lastVersion===expected){
        showVersion(lastVersion);
        official.textContent='Updated to release '+lastVersion+'.';
        loadConnectedWifi();
        return;
      }
    }catch{}finally{clearTimeout(timer);}
  }
  if(lastVersion)showVersion(lastVersion);
  official.textContent=lastVersion?'Oomi is reachable, but release '+expected+' wasn’t confirmed.':'Could not reconnect to Oomi. Keep it powered on and check Wi-Fi.';
}
const signed=document.getElementById('signed-update');
signed.onsubmit=async event=>{
  event.preventDefault();
  const data=new FormData();
  data.append('package',signed.querySelector('input').files[0]);
  const status=document.getElementById('signed-status'), submit=signed.querySelector('button');
  submit.disabled=true;
  busy(submit,true);
  status.textContent='Uploading and verifying. Keep Oomi powered on.';
  let restart=false;
  try{
    const response=await fetch('/api/signed-update',{method:'POST',headers:{'X-Oomi-Action':'signed-update'},body:data});
    restart=response.ok;status.textContent=await response.text();
  }catch{status.textContent='Connection lost. Wait for Oomi before retrying.';}
  finally{submit.disabled=restart;busy(submit,false);}
};
check.onclick=async()=>{
  check.disabled=true;install.hidden=true;install.textContent='Install update';release='';
  busy(check,true);
  check.textContent='Check for updates';
  official.textContent='Checking for updates…';
  try{
    const response=await fetch('/api/release',{cache:'no-store'});
    const data=await response.text();
    const version=response.headers?.get('X-Oomi-Release');
    showVersion(version);
    if(response.ok&&/^\d+$/.test(data)){
      release=data;install.disabled=false;install.hidden=false;official.textContent='Release '+data+' is available.';
    }else{official.textContent=data;if(!response.ok)check.textContent='Try again';}
  }catch{official.textContent='Could not reach Oomi.';check.textContent='Try again';showVersion('');}
  finally{check.disabled=false;busy(check,false);}
};
install.onclick=async()=>{
  if(!release)return;
  const expected=release;
  check.disabled=install.disabled=button.disabled=true;
  busy(install,true);updateProgress.hidden=false;
  official.textContent='Downloading and verifying. Keep Oomi powered on.';
  let retry=false;
  try{
    const response=await fetch('/api/release',{method:'POST',headers:{'X-Oomi-Action':'install-release'},body:expected});
    if(!response.ok){
      official.textContent=await response.text();
      retry=response.status===504;
      check.textContent=retry?'Check for updates':'Check again';
      return;
    }
    official.textContent='Restarting Oomi…';
    await waitForRelease(expected);
  }catch{official.textContent='Connection lost. Looking for Oomi…';await waitForRelease(expected);}
  finally{
    busy(install,false);updateProgress.hidden=true;
    install.hidden=!retry;
    install.disabled=false;
    install.textContent=retry?'Retry download':'Install update';
    check.disabled=button.disabled=false;
    if(!retry)release='';
  }
};
form.onsubmit=async event=>{
  event.preventDefault();
  const file=document.getElementById('firmware').files[0],code=document.getElementById('code').value;
  const data=new FormData();data.append('firmware',file);
  button.disabled=true;busy(button,true);result.textContent='Uploading. Keep Oomi plugged in.';
  try{
    const response=await fetch('/api/firmware',{method:'POST',headers:{'X-Oomi-Update':code,'X-Oomi-Size':String(file.size)},body:data});
    result.textContent=await response.text();button.disabled=response.ok;
  }catch{result.textContent='Connection lost. Wait for Oomi to return before retrying.';button.disabled=false;}
  finally{document.getElementById('code').value='';busy(button,false);}
};
check.onclick();
loadRoom();
loadConnectedWifi();
</script></body></html>)OTA";

void writeCandle(std::size_t candle, int brightness) {
  const auto channel = kFirstCandleChannel + candle;
  const auto duty = kCandlePins[candle] == pins::kCandleBaby
                        ? kCandleMax - brightness : brightness;
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWriteChannel(channel, duty);
#else
  ledcWrite(channel, duty);
#endif
}

struct ChangedRegion {
  std::int16_t x = 0;
  std::int16_t y = 0;
  std::int16_t width = 0;
  std::int16_t height = 0;
};

ChangedRegion findChangedRegion(const std::uint8_t* current,
                                const std::uint8_t* previous) {
  constexpr std::size_t kBytesPerRow = 296U / 8U;
  std::int16_t minByteX = static_cast<std::int16_t>(kBytesPerRow);
  std::int16_t maxByteX = -1;
  std::int16_t minY = 128;
  std::int16_t maxY = -1;
  for (std::int16_t y = 0; y < 128; ++y) {
    for (std::int16_t byteX = 0;
         byteX < static_cast<std::int16_t>(kBytesPerRow); ++byteX) {
      const std::size_t index =
          static_cast<std::size_t>(y) * kBytesPerRow + byteX;
      if (current[index] == previous[index]) continue;
      minByteX = std::min(minByteX, byteX);
      maxByteX = std::max(maxByteX, byteX);
      minY = std::min(minY, y);
      maxY = std::max(maxY, y);
    }
  }
  if (maxByteX < minByteX || maxY < minY) return {};
  return {static_cast<std::int16_t>(minByteX * 8), minY,
          static_cast<std::int16_t>((maxByteX - minByteX + 1) * 8),
          static_cast<std::int16_t>(maxY - minY + 1)};
}

const char kPostcardPage[] PROGMEM = R"HTML(<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1">
<title>Oomi Postcard</title>
<link rel="icon" type="image/svg+xml" href="/oomi-mark.svg">
<style>
:root{color-scheme:light}
*{box-sizing:border-box}
h1{font-size:clamp(22px,5vw,30px);line-height:1;margin:0;display:flex;align-items:center;gap:8px}h1 img{flex:none}.sub{font-size:13px;color:#68665f}
.app-header+h1{margin:22px 0 12px}
.card{background:#f8fcfd;border:1px solid #a6bdca;border-radius:15px;padding:clamp(12px,3vw,24px)}
.screen{padding:5px;border:0;background:repeating-linear-gradient(135deg,#b94b45 0 7px,#fffdf8 7px 14px,#315f7b 14px 21px,#fffdf8 21px 28px);line-height:0;overflow:hidden}
canvas{width:100%;aspect-ratio:296/128;image-rendering:pixelated;touch-action:none;cursor:crosshair}
textarea{width:100%;margin-top:14px;min-height:74px;resize:vertical;border:1px solid #bbb6aa;border-radius:12px;padding:12px;font:16px inherit;background:#fff}
.row{display:flex;gap:9px;flex-wrap:wrap;margin-top:10px}
button.primary{margin-left:auto}
#status{min-height:22px;margin:12px 2px 0;color:#56544e;font-size:14px}
.tip{font-size:12px;color:#77736a;margin:12px 2px 0}
@media(max-width:500px){button.primary{margin-left:0;width:100%}}
</style>
</head>
<link rel="stylesheet" href="/oomi-app.css">
<body class="oomi-app"><main class="app-shell">
<header class="app-header"><a class="brand" href="/air"><img src="/oomi-mark.svg" width="24" height="24" alt="">Oomi</a><nav aria-label="Oomi pages"><a href="/air">Room</a><a href="/" aria-current="page">Postcard</a><a href="/update">Settings</a></nav></header>
<h1 class="app-title">Postcard</h1>
<section class="card">
  <div class="screen"><canvas id="canvas" width="296" height="128"></canvas></div>
  <textarea id="message" maxlength="100" placeholder="Type something lovely…"></textarea>
  <div class="row">
    <button id="addText">Place text</button><button id="draw" class="active">Draw</button>
    <button id="erase">Erase</button><button id="undo">Undo stroke</button><button id="clear">Clear canvas</button>
    <button id="send" class="primary">Send to Oomi</button>
  </div>
  <div class="row"><button id="birthday">Play birthday</button></div>
  <div id="status" role="status">Write something. Oomi will replay your strokes.</div>
  <div class="row"><button id="clean">Clean display ghosting</button></div>
  <div class="tip">E-paper may leave faint shadows after several replays. Cleaning keeps the current postcard and redraws it crisply.</div>
</section></main>
<script>
const c=document.querySelector('#canvas'),x=c.getContext('2d',{willReadFrequently:true});
const status=document.querySelector('#status');let drawing=false,mode='draw',activeStroke=null,committedImage=null,committedStrokeCount=0;
const strokes=[];
function blank(){x.fillStyle='#fff';x.fillRect(0,0,c.width,c.height)}blank();
function point(e){const r=c.getBoundingClientRect();return[(e.clientX-r.left)*c.width/r.width,(e.clientY-r.top)*c.height/r.height]}
function start(e){if(birthdayPlaying)return;drawing=true;const p=point(e);activeStroke={mode,points:[p]};strokes.push(activeStroke);x.beginPath();x.moveTo(...p);c.setPointerCapture(e.pointerId)}
function move(e){if(!drawing)return;const p=point(e);activeStroke.points.push(p);x.lineCap='round';x.lineJoin='round';x.lineWidth=mode==='erase'?12:3;x.strokeStyle=mode==='erase'?'#fff':'#000';x.lineTo(...p);x.stroke()}
function stop(){drawing=false;activeStroke=null}c.addEventListener('pointerdown',start);c.addEventListener('pointermove',move);c.addEventListener('pointerup',stop);c.addEventListener('pointercancel',stop);
function select(next){mode=next;document.querySelector('#draw').classList.toggle('active',next==='draw');document.querySelector('#erase').classList.toggle('active',next==='erase')}
document.querySelector('#draw').onclick=()=>select('draw');document.querySelector('#erase').onclick=()=>select('erase');document.querySelector('#clear').onclick=()=>{blank();strokes.length=0;committedImage=null;committedStrokeCount=0;document.querySelector('#send').textContent='Send to Oomi';status.textContent='Fresh postcard started.'};
function drawText(ctx,s){ctx.fillStyle='#000';ctx.textAlign='center';ctx.textBaseline='middle';ctx.font='700 20px system-ui,sans-serif';s.lines.forEach((line,i)=>ctx.fillText(line,148,s.startY+i*s.gap))}
function redraw(){blank();for(const s of strokes){if(s.mode==='text'){drawText(x,s);continue}if(s.points.length<2)continue;x.beginPath();x.moveTo(...s.points[0]);x.lineCap='round';x.lineJoin='round';x.lineWidth=s.mode==='erase'?12:3;x.strokeStyle=s.mode==='erase'?'#fff':'#000';for(let i=1;i<s.points.length;i++)x.lineTo(...s.points[i]);x.stroke()}}
document.querySelector('#undo').onclick=()=>{if(strokes.length<=committedStrokeCount){status.textContent='Nothing new to undo.';return}strokes.pop();redraw();status.textContent='Last stroke removed.'};
function wrap(text,max){const words=text.trim().split(/\s+/),lines=[];let line='';for(const word of words){const test=line?line+' '+word:word;if(x.measureText(test).width>max&&line){lines.push(line);line=word}else line=test}if(line)lines.push(line);return lines.slice(0,4)}
document.querySelector('#addText').onclick=()=>{const text=document.querySelector('#message').value;if(!text.trim())return;x.fillStyle='#000';x.textAlign='center';x.textBaseline='middle';x.font='700 20px system-ui,sans-serif';const lines=wrap(text,276),gap=24,startY=64-(lines.length-1)*gap/2;lines.forEach((line,i)=>x.fillText(line,148,startY+i*gap));strokes.push({mode:'text',lines,gap,startY});status.textContent='Text placed. Add a doodle or send it.'};
function toHex(ctx=x){const data=ctx.getImageData(0,0,296,128).data;let out='';for(let y=0;y<128;y++){for(let bx=0;bx<37;bx++){let value=0;for(let bit=0;bit<8;bit++){const px=bx*8+bit,i=(y*296+px)*4;const dark=(data[i]+data[i+1]+data[i+2])/3<128;if(dark)value|=1<<(7-bit)}out+=value.toString(16).padStart(2,'0')}}return out}
function animationHex(fromStart=false){
  const pending=strokes.slice(fromStart ? 0 : committedStrokeCount);
  const hasInk=pending.some(s=>s.mode!=='text'&&s.points.length>1);if(!hasInk)return '';
  const total=pending.reduce((n,s)=>n+(s.mode==='text'?1:Math.max(0,s.points.length-1)),0);
  const f=document.createElement('canvas');f.width=296;f.height=128;const q=f.getContext('2d',{willReadFrequently:true});
  let payload='';for(let frame=1;frame<=5;frame++){
    if(!fromStart && committedImage)q.putImageData(committedImage,0,0);else{q.fillStyle='#fff';q.fillRect(0,0,296,128)}let remaining=Math.ceil(total*frame/5);
    for(const s of pending){if(remaining<=0)break;if(s.mode==='text'){drawText(q,s);remaining--;continue}const count=Math.min(remaining,Math.max(0,s.points.length-1));if(!count)continue;
      q.beginPath();q.moveTo(...s.points[0]);q.lineCap='round';q.lineJoin='round';q.lineWidth=s.mode==='erase'?12:3;q.strokeStyle=s.mode==='erase'?'#fff':'#000';
      for(let i=1;i<=count;i++)q.lineTo(...s.points[i]);q.stroke();remaining-=count;
    }payload+=frame===5?toHex(x):toHex(q);
  }return payload;
}
let birthdayPlaying = false;
const birthdayButton = document.querySelector('#birthday');
birthdayButton.onclick = async () => {
  const send = document.querySelector('#send');
  if (drawing || send.disabled || document.querySelector('#clean').disabled) return;
  const frames = animationHex(true);
  if (!frames || !/[1-9a-f]/.test(frames.slice(-9472))) {
    status.textContent = 'Draw a heart on the canvas first.';
    return;
  }

  const controls = document.querySelectorAll('main button, main textarea');
  birthdayPlaying = true;
  controls.forEach(control => { control.disabled = true; });
  status.textContent = 'Playing on Oomi. Keep recording through the heart.';
  try {
    const response = await fetch('/api/birthday', {
      method: 'POST', headers: {'Content-Type': 'text/plain'}, body: frames
    });
    if (!response.ok) throw new Error(await response.text());

    const deadline = Date.now() + 30000;
    while (Date.now() < deadline) {
      await new Promise(resolve => setTimeout(resolve, 750));
      // A poll can land during a panel refresh. Try the status again.
      const state = await fetch('/api/status', {cache: 'no-store'})
        .then(reply => reply.ok ? reply.json() : null)
        .catch(() => null);
      if (state?.playing === false && state.mode === 'postcard') {
        committedImage = x.getImageData(0, 0, c.width, c.height);
        committedStrokeCount = strokes.length;
        send.textContent = 'Add to Oomi';
        status.textContent = 'Finished. The heart stays on screen.';
        return;
      }
    }
    throw new Error('Check the e-paper before playing again.');
  } catch (error) {
    status.textContent = 'Could not confirm playback. ' + error.message;
  } finally {
    birthdayPlaying = false;
    controls.forEach(control => { control.disabled = false; });
  }
};
document.querySelector('#send').onclick=async()=>{const b=document.querySelector('#send');b.disabled=true;const appending=committedImage!==null,animated=animationHex(),endpoint=animated?(appending?'/api/append':'/api/animate'):'/api/card';status.textContent=animated?(appending?'Adding only your new strokes…':'Sending… watch Oomi write it out.'):'Sending… the e-paper refresh takes a few seconds.';try{const r=await fetch(endpoint,{method:'POST',headers:{'Content-Type':'text/plain'},body:animated||toHex()});if(!r.ok)throw new Error(await r.text());committedImage=x.getImageData(0,0,296,128);committedStrokeCount=strokes.length;b.textContent='Add to Oomi';status.textContent=appending?'New strokes added ♥':animated?'Delivered in your handwriting ♥':'Delivered to Oomi ♥'}catch(e){status.textContent='Could not deliver: '+e.message}finally{b.disabled=false}};
document.querySelector('#clean').onclick=async()=>{const b=document.querySelector('#clean');b.disabled=true;status.textContent='Cleaning the display… expect one full e-paper flash.';try{const r=await fetch('/api/clean',{method:'POST'});if(!r.ok)throw new Error(await r.text());status.textContent='Display cleaned. The postcard is still here.'}catch(e){status.textContent='Could not clean: '+e.message}finally{b.disabled=false}};
</script></body></html>)HTML";

}  // namespace

PostcardServer::PostcardServer(Renderer& renderer, AirDashboard& air)
    : renderer_(renderer), air_(air), server_(80) {}

bool PostcardServer::begin() {
  if (started_) return true;

  for (std::size_t i = 0; i < kCandlePins.size(); ++i) {
    const auto channel = kFirstCandleChannel + i;
#if ESP_ARDUINO_VERSION_MAJOR >= 3
    if (ledcAttachChannel(kCandlePins[i], 1000, 8, channel)) writeCandle(i, 0);
#else
    ledcSetup(channel, 1000, 8);
    writeCandle(i, 0);
    ledcAttachPin(kCandlePins[i], channel);
#endif
  }
  renderer_.setBusyCallback(duringDisplayRefresh, this);
  server_.on("/oomi-mark.svg", HTTP_GET, [this]() { serveOomiIcon(server_); });
  server_.on("/oomi-app.css", HTTP_GET, [this]() {
    server_.sendHeader("Cache-Control", "no-cache");
    server_.send_P(200, "text/css; charset=utf-8", kAppShellCss);
  });

  server_.on("/", HTTP_GET, [this]() {
    sendGzipPage(server_, kPageGzip, sizeof(kPageGzip));
  });
  server_.on("/api/status", HTTP_GET, [this]() {
    server_.sendHeader("Cache-Control", "no-store");
    server_.send(200, "application/json",
                 birthdayFrames_ ? "{\"mode\":\"postcard\",\"playing\":true}"
                 : active_ ? "{\"mode\":\"postcard\",\"playing\":false}"
                           : "{\"mode\":\"oomi\",\"playing\":false}");
  });
  server_.on("/api/birthday", HTTP_POST, [this]() { handleBirthday(); });
  server_.on("/api/card", HTTP_POST, [this]() { handleCard(); });
  server_.on("/api/animate", HTTP_POST,
             [this]() { handleAnimatedCard(false); });
  server_.on("/api/append", HTTP_POST,
             [this]() { handleAnimatedCard(true); });
  server_.on("/api/clean", HTTP_POST, [this]() { handleClean(); });
  server_.on("/api/oomi", HTTP_POST, [this]() { handleOomiMode(); });
  air_.route(server_);
  const char* headers[] = {"X-Oomi-Action", "X-Oomi-Update", "X-Oomi-Size", "Accept-Encoding"};
  server_.collectHeaders(headers, sizeof(headers) / sizeof(headers[0]));
  pinMode(kBootButton, INPUT_PULLUP);
  server_.on("/update", HTTP_GET, [this]() {
    server_.sendHeader("Cache-Control", "no-store");
    server_.send_P(200, "text/html; charset=utf-8", kUpdatePage);
  });
  server_.on("/api/release", HTTP_GET, [this]() {
    server_.sendHeader("Cache-Control", "no-store");
    server_.sendHeader("X-Oomi-Release", String(installedReleaseVersion()));
    unsigned long release;
    const auto result = checkOfficialRelease(release);
    server_.send(result.status, "text/plain", release ? String(release) : String(result.message));
  });
  server_.on("/api/release/installed", HTTP_GET, [this]() {
    server_.sendHeader("Cache-Control", "no-store");
    server_.send(200, "text/plain", String(installedReleaseVersion()));
  });
  server_.on("/api/release", HTTP_POST, [this]() {
    if (server_.header("X-Oomi-Action") != "install-release") { server_.send(403); return; }
    if (playingBirthday() || updateArmed() || updateWriting_ || rebootAt_ || wifiRequested_) {
      server_.send(409, "text/plain", "Wait for the current action to finish."); return;
    }
    const String body = server_.arg("plain");
    if (!body.length() || body.length() > 10) { server_.send(400); return; }
    for (const char c : body) if (c < '0' || c > '9') { server_.send(400); return; }
    const auto release = strtoull(body.c_str(), nullptr, 10);
    if (!release || release > UINT32_MAX) { server_.send(400); return; }
    const auto result = installOfficialRelease(release);
    server_.send(result.status, "text/plain", result.message);
    if (result.status == 200) rebootAt_ = millis();
  });
  server_.on("/wifi", HTTP_GET, [this]() {
    server_.sendHeader("Cache-Control","no-store");
    server_.sendHeader("Location","/update");
    server_.send(302);
  });
  server_.on("/api/wifi/change", HTTP_POST, [this]() {
    if (server_.header("X-Oomi-Action") != "wifi") { server_.send(403); return; }
    if (playingBirthday() || updateArmed() || rebootAt_) {
      server_.send(409,"text/plain","Wait for playback or the update to finish."); return;
    }
    wifiRequested_ = true;
    wifiRequestedAt_ = millis();
    server_.send(202,"text/plain","Hold BOOT for two seconds, then scan the QR code on Oomi.");
  });
  server_.on("/api/wifi/current", HTTP_GET, [this]() {
    server_.sendHeader("Cache-Control", "no-store");
    server_.send(200, "text/plain; charset=utf-8",
                 WiFi.status() == WL_CONNECTED ? WiFi.SSID() : String());
  });
  server_.on("/api/update/status", HTTP_GET, [this]() {
    char body[100];
    snprintf(body, sizeof(body), "{\"bootDown\":%s,\"armed\":%s,\"presses\":%lu}",
             digitalRead(kBootButton) == LOW ? "true" : "false",
             updateArmed() ? "true" : "false",
             static_cast<unsigned long>(bootPresses_));
    server_.sendHeader("Cache-Control", "no-store");
    server_.send(200, "application/json", body);
  });
  server_.on("/api/firmware", HTTP_POST, [this]() { finishUpdate(); },
             [this]() { receiveUpdate(); });
  server_.on("/api/signed-update", HTTP_POST, [this]() {
    const bool installed = signedComplete_ && finishSignedUpload();
    abortSignedUpload();
    signedWriting_ = signedComplete_ = false;
    server_.send(installed ? 200 : 400, "text/plain",
                 installed ? "Signed update verified. Oomi is restarting."
                           : "Update refused. Check the package version, signature, and Oomi's rollback status.");
    if (installed) rebootAt_ = millis();
  }, [this]() {
    const auto& upload = server_.upload();
    switch (upload.status) {
      case UPLOAD_FILE_START:
        if (signedWriting_ || signedComplete_) {
          abortSignedUpload();
          signedWriting_ = signedComplete_ = false;
          break;
        }
        if (!playingBirthday() && !updateArmed() && !updateWriting_ && !rebootAt_ &&
            !wifiRequested_ && upload.name == "package" &&
            server_.header("X-Oomi-Action") == "signed-update")
          signedWriting_ = beginSignedUpload();
        break;
      case UPLOAD_FILE_WRITE:
        if (signedWriting_ && !writeSignedUpload(upload.buf, upload.currentSize)) {
          abortSignedUpload();
          signedWriting_ = signedComplete_ = false;
        }
        break;
      case UPLOAD_FILE_END:
        signedComplete_ = signedWriting_;
        signedWriting_ = false;
        break;
      case UPLOAD_FILE_ABORTED:
        abortSignedUpload();
        signedWriting_ = signedComplete_ = false;
        break;
    }
  });
  server_.onNotFound([this]() { server_.send(404, "text/plain", "Not found"); });
  server_.begin();

  if (MDNS.begin("oomi")) {
    MDNS.addService("http", "tcp", 80);
  } else {
    Serial.println("Postcard: mDNS unavailable; use the printed IP address");
  }

  started_ = true;
  Serial.println("Postcard: open http://oomi.local/");
  return true;
}

void PostcardServer::stopForWifiSetup() {
  if (!started_) return;
  server_.stop();
  MDNS.end();
}

void PostcardServer::handleClient() {
  if (started_) {
    serviceUpdate();
    server_.handleClient();
    if (signedWriting_ || signedComplete_) {
      abortSignedUpload();
      signedWriting_ = signedComplete_ = false;
    }
    if (updateWriting_) {  // The parser returned without completing the request.
      Update.abort();
      closeUpdate();
    }
  }
  updateCandles();
  if (birthdayFrames_) advanceBirthday();
}

bool PostcardServer::updateArmed() const {
  return updateCode_[0] && millis() - updateOpened_ < kUpdateWindowMs;
}

void PostcardServer::closeUpdate() {
  updateCode_[0] = '\0';
  updateComplete_ = updateWriting_ = false;
  if (active_ && hasPostcard_) renderer_.showPostcard(bitmap_.data(), bitmap_.size());
  else renderer_.showStarting();
  active_ = hasPostcard_ && active_;
  needsAirRedraw_ = !active_;
}

void PostcardServer::serviceUpdate() {
  const auto now = millis();
  if (rebootAt_ && now - rebootAt_ >= 500) ESP.restart();
  if (updateCode_[0] && !updateArmed()) closeUpdate();
  if (digitalRead(kBootButton) != LOW) {
    bootButtonDown_ = bootButtonHandled_ = false;
    return;
  }
  if (!bootButtonDown_) {
    bootButtonDown_ = true;
    bootButtonSince_ = now;
    ++bootPresses_;
    Serial.println("OTA: BOOT pressed");
  }
  if (!bootButtonHandled_ && now - bootButtonSince_ >= kBootHoldMs &&
      !playingBirthday() && !rebootAt_) {
    bootButtonHandled_ = true;
    if (wifiRequested_ && now - wifiRequestedAt_ < 120000 && !updateArmed()) {
      wifiRequested_ = false;
      wifiChange_ = true;
      return;
    }
    snprintf(updateCode_, sizeof(updateCode_), "%08lu",
             static_cast<unsigned long>(esp_random() % 100000000U));
    renderer_.showUpdateCode(updateCode_);
    updateOpened_ = millis();
    Serial.println("OTA: update window armed");
  }
}

void PostcardServer::receiveUpdate() {
  const auto& upload = server_.upload();
  switch (upload.status) {
    case UPLOAD_FILE_START: {
      if (updateWriting_) {
        Update.abort();
        closeUpdate();
        return;
      }
      if (!updateArmed() || playingBirthday() || rebootAt_ ||
          server_.header("X-Oomi-Update") != updateCode_) return;
      updateCode_[0] = '\0';  // One authorized attempt per BOOT hold.
      const String size = server_.header("X-Oomi-Size");
      if (!size.length() || size.length() > 7) { closeUpdate(); return; }
      for (auto c : size) if (c < '0' || c > '9') { closeUpdate(); return; }
      if (upload.name != "firmware" || size.toInt() <= 0 ||
          !Update.begin(size.toInt(), U_FLASH)) {
        closeUpdate();
        return;
      }
      updateWriting_ = true;
      break;
    }
    case UPLOAD_FILE_WRITE:
      if (updateWriting_ &&
          Update.write(server_.upload().buf, upload.currentSize) != upload.currentSize) {
        Update.abort();
        closeUpdate();
      }
      break;
    case UPLOAD_FILE_END:
      if (updateWriting_) updateComplete_ = true;
      break;
    case UPLOAD_FILE_ABORTED:
      if (updateWriting_) {
        Update.abort();
        closeUpdate();
      }
      break;
  }
}

void PostcardServer::finishUpdate() {
  if (!updateWriting_ || !updateComplete_) {
    server_.send(403, "text/plain", "Update refused. Hold BOOT for a new code and choose an Oomi firmware file.");
    return;
  }
  updateWriting_ = updateComplete_ = false;
  if (!Update.end()) {
    Update.abort();
    closeUpdate();
    server_.send(400, "text/plain", "Firmware was incomplete or invalid. Oomi kept the previous firmware.");
    return;
  }
  server_.send(200, "text/plain", "Firmware installed. Oomi is restarting; reconnect in a moment.");
  rebootAt_ = millis();
}

void PostcardServer::extinguishCandles() {
  litCandles_ = 0;
  candleLevel_.fill(0);
  for (std::size_t i = 0; i < kCandlePins.size(); ++i) writeCandle(i, 0);
}

void PostcardServer::updateCandles() {
  const std::uint32_t now = millis();
  if (litCandles_ == 0 || now - lastCandleUpdate_ < kCandleTickMs) return;
  lastCandleUpdate_ = now;
  for (std::size_t i = 0; i < litCandles_; ++i) {
    const int target = random(85, 256);
    candleLevel_[i] = (candleLevel_[i] + target) / 2;
    writeCandle(i, candleLevel_[i]);
  }
}

void PostcardServer::duringDisplayRefresh(const void* context) {
  auto* server = const_cast<PostcardServer*>(
      static_cast<const PostcardServer*>(context));
  server->updateCandles();
  delay(1);  // Keep the original panel busy-wait cadence.
}

void PostcardServer::handleBirthday() {
  if (rejectDuringBirthday()) return;
  const String body = server_.arg("plain");
  if (body.length() != kAnimationFrames * postcard::kHexCharacters) {
    server_.send(400, "text/plain", "Expected five drawing frames.");
    return;
  }
  std::unique_ptr<std::uint8_t[]> frames(
      new (std::nothrow) std::uint8_t[kAnimationFrames * postcard::kBitmapBytes]);
  if (!frames) {
    server_.send(503, "text/plain", "Oomi is low on memory. Try again.");
    return;
  }
  for (std::size_t i = 0; i < kAnimationFrames; ++i) {
    if (!postcard::decodeHexBitmap(
            body.c_str() + i * postcard::kHexCharacters, postcard::kHexCharacters,
            frames.get() + i * postcard::kBitmapBytes, postcard::kBitmapBytes)) {
      server_.send(400, "text/plain", "Invalid drawing frame.");
      return;
    }
  }
  extinguishCandles();
  birthdayFrames_ = std::move(frames);
  birthdayStep_ = 0;
  birthdayHoldMs_ = 0;
  active_ = true;
  server_.send(202, "application/json", "{\"playing\":true}");
}

bool PostcardServer::rejectDuringBirthday() {
  if (updateArmed() || rebootAt_) {
    server_.send(409, "text/plain", "Wi-Fi update mode is active.");
    return true;
  }
  if (!birthdayFrames_) return false;
  server_.send(409, "text/plain", "Birthday playback is already running.");
  return true;
}

void PostcardServer::advanceBirthday() {
  if (millis() - birthdayStepStarted_ < birthdayHoldMs_) return;

  if (birthdayStep_ < kBirthdaySlideCount) {
    const auto& slide = kBirthdaySlides[birthdayStep_];
    renderer_.showBirthdayWord(slide.word, birthdayStep_ == 0,
                               slide.visibleCharacters);
    if (slide.lightCandle && litCandles_ < kCandlePins.size()) {
      candleLevel_[litCandles_] = kCandleMax;
      writeCandle(litCandles_, kCandleMax);
      ++litCandles_;
    }
    birthdayHoldMs_ = slide.holdMs;
  } else {
    const std::size_t frame = birthdayStep_ - kBirthdaySlideCount;
    const auto* image = birthdayFrames_.get() + frame * postcard::kBitmapBytes;
    if (frame == 0) {
      // Replace the last word with the first strokes in a single refresh.
      renderer_.showPostcard(image, postcard::kBitmapBytes, false);
    } else {
      const ChangedRegion changed = findChangedRegion(image, bitmap_.data());
      renderer_.showPostcardRegion(image, postcard::kBitmapBytes, changed.x,
                                   changed.y, changed.width, changed.height);
    }
    std::copy_n(image, bitmap_.size(), bitmap_.begin());
    birthdayHoldMs_ = 0;
    if (frame + 1 == kAnimationFrames) {
      birthdayFrames_.reset();
      hasPostcard_ = true;
      animatedDeliveriesSinceClean_ = 1;
    }
  }
  ++birthdayStep_;
  birthdayStepStarted_ = millis();
}

void PostcardServer::handleCard() {
  if (rejectDuringBirthday()) return;
  const String& body = server_.arg("plain");
  const String client = server_.client().remoteIP().toString();
  const std::uint32_t startedMs = millis();
  Serial.printf(
      "HTTP begin route=/api/card client=%s bytes=%u heap=%u ms=%lu\n",
      client.c_str(), static_cast<unsigned>(body.length()),
      static_cast<unsigned>(ESP.getFreeHeap()),
      static_cast<unsigned long>(startedMs));
  if (!postcard::decodeHexBitmap(body.c_str(), body.length(), bitmap_.data(),
                                 bitmap_.size())) {
    Serial.println("HTTP reject route=/api/card reason=invalid-payload");
    server_.send(400, "text/plain", "Expected one 296x128 monochrome card");
    return;
  }

  extinguishCandles();
  renderer_.showPostcard(bitmap_.data(), bitmap_.size());
  active_ = true;
  hasPostcard_ = true;
  animatedDeliveriesSinceClean_ = 0;
  Serial.printf("Postcard: displayed %u bytes\n",
                static_cast<unsigned>(bitmap_.size()));
  server_.send(200, "application/json", "{\"delivered\":true}");
  Serial.printf("HTTP end route=/api/card status=200 duration=%lu heap=%u\n",
                static_cast<unsigned long>(millis() - startedMs),
                static_cast<unsigned>(ESP.getFreeHeap()));
}

void PostcardServer::handleAnimatedCard(bool append) {
  if (rejectDuringBirthday()) return;
  const String& body = server_.arg("plain");
  const char* route = append ? "/api/append" : "/api/animate";
  const String client = server_.client().remoteIP().toString();
  const std::uint32_t startedMs = millis();
  Serial.printf(
      "HTTP begin route=%s client=%s bytes=%u heap=%u ms=%lu\n", route,
      client.c_str(), static_cast<unsigned>(body.length()),
      static_cast<unsigned>(ESP.getFreeHeap()),
      static_cast<unsigned long>(startedMs));
  constexpr std::size_t kExpectedCharacters =
      postcard::kHexCharacters * kAnimationFrames;
  if (body.length() != kExpectedCharacters) {
    Serial.printf("HTTP reject route=%s reason=invalid-length expected=%u\n",
                  route, static_cast<unsigned>(kExpectedCharacters));
    server_.send(400, "text/plain", "Expected five 296x128 animation frames");
    return;
  }

  extinguishCandles();
  // A fast partial clear makes the previous postcard disappear without the
  // long black-white flash of a full refresh. The final frame remains on the
  // panel without power.
  const bool canAppend = append && hasPostcard_;
  const bool needsFullClean = animatedDeliveriesSinceClean_ + 1 >=
                              kAnimatedCardsBetweenCleans;
  if (canAppend) {
    if (needsFullClean) {
      renderer_.showPostcard(bitmap_.data(), bitmap_.size(), true);
    }
    previousBitmap_ = bitmap_;
  } else {
    renderer_.clearPostcard(needsFullClean);
    previousBitmap_.fill(0);
  }
  for (std::size_t frame = 0; frame < kAnimationFrames; ++frame) {
    const char* encoded = body.c_str() + frame * postcard::kHexCharacters;
    if (!postcard::decodeHexBitmap(encoded, postcard::kHexCharacters,
                                   bitmap_.data(), bitmap_.size())) {
      Serial.printf("HTTP reject route=%s reason=invalid-frame frame=%u\n",
                    route, static_cast<unsigned>(frame + 1));
      server_.send(400, "text/plain", "Invalid animation frame");
      return;
    }
    const ChangedRegion changed =
        findChangedRegion(bitmap_.data(), previousBitmap_.data());
    Serial.printf("Postcard: frame %u changed x=%d y=%d w=%d h=%d\n",
                  static_cast<unsigned>(frame + 1), changed.x, changed.y,
                  changed.width, changed.height);
    renderer_.showPostcardRegion(bitmap_.data(), bitmap_.size(), changed.x,
                                 changed.y, changed.width, changed.height);
    previousBitmap_ = bitmap_;
  }

  active_ = true;
  hasPostcard_ = true;
  animatedDeliveriesSinceClean_ =
      needsFullClean ? 1 : animatedDeliveriesSinceClean_ + 1;
  Serial.println(canAppend ? "Postcard: appended five handwriting frames"
                           : "Postcard: replayed five handwriting frames");
  server_.send(200, "application/json",
               "{\"delivered\":true,\"animated\":true}");
  Serial.printf("HTTP end route=%s status=200 duration=%lu heap=%u\n", route,
                static_cast<unsigned long>(millis() - startedMs),
                static_cast<unsigned>(ESP.getFreeHeap()));
}

void PostcardServer::handleClean() {
  if (rejectDuringBirthday()) return;
  const std::uint32_t startedMs = millis();
  Serial.printf("HTTP begin route=/api/clean heap=%u ms=%lu\n",
                static_cast<unsigned>(ESP.getFreeHeap()),
                static_cast<unsigned long>(startedMs));
  if (hasPostcard_) {
    renderer_.showPostcard(bitmap_.data(), bitmap_.size(), true);
  } else {
    renderer_.clearPostcard(true);
  }
  animatedDeliveriesSinceClean_ = 0;
  server_.send(200, "application/json", "{\"cleaned\":true}");
  Serial.printf("HTTP end route=/api/clean status=200 duration=%lu heap=%u\n",
                static_cast<unsigned long>(millis() - startedMs),
                static_cast<unsigned>(ESP.getFreeHeap()));
}

void PostcardServer::handleOomiMode() {
  if (server_.header("X-Oomi-Action") != "show-room") {
    server_.send(403, "text/plain", "Use Show room readings on Oomi’s Room page.");
    return;
  }
  if (rejectDuringBirthday()) return;
  if (updateArmed() || updateWriting_ || rebootAt_ || wifiRequested_) {
    server_.send(409, "text/plain", "Wait for setup or the update to finish, then try again.");
    return;
  }
  if (!active_) {
    server_.send(200, "application/json", "{\"mode\":\"oomi\"}");
    return;
  }
  extinguishCandles();
  active_ = false;
  hasPostcard_ = false;
  animatedDeliveriesSinceClean_ = 0;
  needsAirRedraw_ = true;
  server_.send(200, "application/json", "{\"mode\":\"oomi\"}");
}

}  // namespace oomi
