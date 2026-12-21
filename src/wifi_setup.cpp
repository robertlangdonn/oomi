#include "wifi_setup.h"
#include "embedded_web_page.h"
#include "app_shell.h"
#include <WiFi.h>
#include <Preferences.h>
#include <ArduinoJson.h>
#include <esp_random.h>

namespace oomi {
namespace {
const char page[] PROGMEM = R"SET(<!doctype html><html lang="en"><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1"><title>Set up Oomi</title>
<style>
*{box-sizing:border-box}.setup{width:min(100%,480px);margin:auto;padding:0 20px 24px}
.setup h1{margin:24px 0 6px}.setup p{margin:0 0 12px;color:#435e6e}
.setup-card{background:#f8fcfd;border:1px solid #a6bdca;border-radius:15px;padding:16px;margin:16px 0}
.setup label{display:block;font-weight:650;margin:0 0 12px}
.setup input,.setup select{box-sizing:border-box;font:inherit;width:100%;min-height:44px;padding:8px 10px;border:1px solid #a6bdca;border-radius:8px;background:white;color:#133345}
.field{display:grid;gap:4px}.password-row{display:flex;gap:6px}.password-row input{min-width:0}.password-row button{flex:none}
#connect{width:100%}#status:empty{display:none}
.setup #dashboard{display:inline-flex;align-items:center;min-height:44px;color:#133345;text-underline-offset:4px;font-weight:650}
</style>
<link rel="icon" type="image/svg+xml" href="/oomi-mark.svg">
<link rel="stylesheet" href="/oomi-app.css">
<body class="oomi-app"><main class="setup">
<header class="app-header"><span class="brand"><img src="/oomi-mark.svg" width="24" height="24" alt="">Oomi</span></header>
<h1 class="app-title">Connect to Wi-Fi</h1><p>Choose your 2.4 GHz home network.</p>
<form id="form" class="setup-card"><label class="field">Network<select id="net"><option value="">Looking for networks…</option></select></label>
<label class="field" id="manualWrap" hidden>Network name<input id="manual" maxlength="32" autocapitalize="none"></label>
<label for="password">Wi-Fi password</label><div class="password-row"><input id="password" maxlength="64" type="password" autocomplete="off" autocapitalize="none" spellcheck="false"><button id="reveal" type="button" aria-controls="password" aria-label="Show password">Show</button></div>
<progress id="setupProgress" class="oomi-progress" aria-label="Connecting to Wi-Fi" hidden></progress>
<button id="connect" class="primary" style="margin-top:12px">Connect</button></form><p id="status" role="status"></p><a id="dashboard" hidden>Open Room</a></main>
<script>
const el=id=>document.getElementById(id),net=el('net'),form=el('form'),status=el('status');
const headers={'X-Oomi-Setup':'1'},manual=el('manual'),connect=el('connect');
const password=el('password'),reveal=el('reveal');
function showPassword(on){
  password.type=on?'text':'password';
  reveal.textContent=on?'Hide':'Show';
  reveal.setAttribute('aria-label',on?'Hide password':'Show password');
}
reveal.onclick=()=>showPassword(password.type==='password');
function connecting(on){
  connect.disabled=on;
  connect.setAttribute('aria-busy',String(on));
  el('setupProgress').hidden=!on;
}
const wait=ms=>new Promise(resolve=>setTimeout(resolve,ms));
async function networks(){
  let names=[];
  try{for(let i=0;i<12;i++){
    const r=await fetch('/setup/networks',{cache:'no-store'});
    if(r.ok){names=await r.json();break;}await wait(750);
  }}catch{}
  const first=new Option('Choose a network','');first.disabled=true;first.selected=true;
  net.replaceChildren(first);
  for(const name of names){const option=new Option(name);option.dataset.ssid=name;net.add(option);}
  net.add(new Option('Enter network name','manual'));
  if(!names.length){net.value='manual';net.onchange();}
}
net.onchange=()=>{el('manualWrap').hidden=net.value!=='manual'||Boolean(net.selectedOptions[0]?.dataset.ssid);};
form.onsubmit=async event=>{
  event.preventDefault();
  const ssid=net.selectedOptions[0]?.dataset.ssid||(net.value==='manual'?manual.value:'');
  if(!ssid){status.textContent='Choose a network first.';return;}
  if(connect.disabled)return;
  connecting(true);showPassword(false);status.textContent='Connecting…';
  try{
    const response=await fetch('/setup/connect',{method:'POST',headers,body:new URLSearchParams({ssid,password:password.value})});
    if(!response.ok)throw Error(await response.text());
    for(let i=0;i<28;i++){
      await wait(900);
      let state;
      try{state=await fetch('/setup/status',{cache:'no-store'}).then(r=>r.json());}catch{continue;}
      if(state.state==='failed')throw Error('Could not join. Check the password and try again.');
      if(state.state==='connected'){
        password.value='';
        const link=el('dashboard');link.href='http://'+state.ip+'/air';link.hidden=false;
        status.textContent='Connected. Switch your phone back to home Wi-Fi, then open the dashboard.';
        form.hidden=true;return;
      }
    }
    throw Error('Check Oomi’s screen. If it shows an address, switch back to home Wi-Fi and open it.');
  }catch(error){status.textContent=error.message;}
  finally{connecting(false);}
};
networks();
</script></body></html>)SET";
}

void WifiSetup::begin(const char* legacySsid,const char* legacyPassword){
  Preferences prefs;
  if(prefs.begin("oomi-wifi",true)){
    if(prefs.getBytesLength("network")==sizeof(saved_))prefs.getBytes("network",&saved_,sizeof(saved_));
    prefs.end();
  }
  saved_.ssid[32]=saved_.password[64]='\0';
  if(!saved_.ssid[0]){
    snprintf(saved_.ssid,sizeof(saved_.ssid),"%s",legacySsid);
    snprintf(saved_.password,sizeof(saved_.password),"%s",legacyPassword);
  }
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  if(saved_.ssid[0])WiFi.begin(saved_.ssid,saved_.password);
  offlineSince_=millis();
}

bool WifiSetup::needsSetup() const {
  return !active_ && WiFi.status()!=WL_CONNECTED &&
         (!saved_.ssid[0] || millis()-offlineSince_>=45000);
}

bool WifiSetup::fromSetupNetwork(){
  return active_ && portal_.client().localIP()==portalIp_;
}

bool WifiSetup::start(){
  if(active_)return true;
  WiFi.setAutoReconnect(false);
  WiFi.disconnect();
  WiFi.mode(WIFI_AP_STA);
  snprintf(ssid_,sizeof(ssid_),"Oomi-%04X",static_cast<unsigned>(ESP.getEfuseMac()&0xffff));
  constexpr char alphabet[]="ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
  for(auto& c:key_)c=alphabet[esp_random()&31];
  key_[sizeof(key_)-1]='\0';
  if(!WiFi.softAPConfig(portalIp_,portalIp_,IPAddress(255,255,255,0))||
     !WiFi.softAP(ssid_,key_,1,false,2)){
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    if(saved_.ssid[0])WiFi.begin(saved_.ssid,saved_.password);
    offlineSince_=millis();
    Serial.println("Wi-Fi setup: could not start access point");
    return false;
  }
  if(!routesReady_){
    const char* keys[]={"X-Oomi-Setup"};
    portal_.collectHeaders(keys,1);
    portal_.on("/oomi-mark.svg",HTTP_GET,[this](){
      if(!fromSetupNetwork()){portal_.send(403);return;}
      serveOomiIcon(portal_);
    });
    portal_.on("/oomi-app.css",HTTP_GET,[this](){
      if(!fromSetupNetwork()){portal_.send(403);return;}
      portal_.sendHeader("Cache-Control","no-store");
      portal_.send_P(200,"text/css; charset=utf-8",kAppShellCss);
    });
    portal_.on("/",HTTP_GET,[this](){
      if(!fromSetupNetwork()){portal_.send(403);return;}
      portal_.sendHeader("Cache-Control","no-store");
      portal_.send_P(200,"text/html; charset=utf-8",page);
    });
    portal_.on("/setup/networks",HTTP_GET,[this](){scan();});
    portal_.on("/setup/connect",HTTP_POST,[this](){join();});
    portal_.on("/setup/status",HTTP_GET,[this](){
      if(!fromSetupNetwork()){portal_.send(403);return;}
      portal_.sendHeader("Cache-Control","no-store");
      portal_.send(200,"application/json",joined_?String("{\"state\":\"connected\",\"ip\":\"")+WiFi.localIP().toString()+"\"}":
        failed_?"{\"state\":\"failed\"}":"{\"state\":\"joining\"}");
    });
    portal_.onNotFound([this](){
      if(!fromSetupNetwork()||portal_.method()!=HTTP_GET){portal_.send(404);return;}
      portal_.sendHeader("Location","http://192.168.4.1/");
      portal_.send(302,"text/plain","");
    });
    routesReady_=true;
  }
  active_=true;
  started_=millis();
  dns_.start(53,"*",portalIp_);
  portal_.begin();
  WiFi.scanNetworks(true);
  renderer_.showWifiSetup(ssid_,key_);
  return true;
}

void WifiSetup::scan(){
  if(!fromSetupNetwork()){portal_.send(403);return;}
  const auto count=WiFi.scanComplete();
  portal_.sendHeader("Cache-Control","no-store");
  if(count==WIFI_SCAN_RUNNING){portal_.send(503,"text/plain","Scanning");return;}
  JsonDocument result;
  auto networks=result.to<JsonArray>();
  for(int i=0;i<count&&networks.size()<32;++i){
    const auto name=WiFi.SSID(i);
    if(name.isEmpty())continue;
    bool duplicate=false;
    for(auto item:networks)if(item.as<String>()==name){duplicate=true;break;}
    if(!duplicate)networks.add(name);
  }
  String json;serializeJson(result,json);
  portal_.send(200,"application/json",json);
}

void WifiSetup::join(){
  if(!fromSetupNetwork()||portal_.header("X-Oomi-Setup")!="1"){
    portal_.send(403,"text/plain","Use Oomi’s setup Wi-Fi.");return;
  }
  if(joined_||joining_||pending_){portal_.send(409,"text/plain","A connection is already in progress.");return;}
  const auto name=portal_.arg("ssid"), password=portal_.arg("password");
  if(name.isEmpty()||name.length()>32||password.length()>64||
     strlen(name.c_str())!=name.length()||strlen(password.c_str())!=password.length()){
    portal_.send(400,"text/plain","Check the Wi-Fi name and password.");return;
  }
  candidate_={};
  name.toCharArray(candidate_.ssid,sizeof(candidate_.ssid));
  password.toCharArray(candidate_.password,sizeof(candidate_.password));
  pending_=true;failed_=false;
  portal_.send(202,"text/plain","Connecting");
}

bool WifiSetup::save(){
  Preferences prefs;
  if(!prefs.begin("oomi-wifi",false))return false;
  const bool ok=prefs.putBytes("network",&candidate_,sizeof(candidate_))==sizeof(candidate_);
  prefs.end();
  return ok;
}

void WifiSetup::tick(){
  if(!active_){
    if(WiFi.status()==WL_CONNECTED)offlineSince_=millis();
    return;
  }
  dns_.processNextRequest();
  portal_.handleClient();
  if(pending_&&WiFi.scanComplete()!=WIFI_SCAN_RUNNING){
    pending_=false;joining_=true;attempt_=millis();
    WiFi.scanDelete();
    WiFi.begin(candidate_.ssid,candidate_.password);
  }
  if(joining_){
    if(WiFi.status()==WL_CONNECTED&&WiFi.SSID()==candidate_.ssid&&WiFi.localIP()!=IPAddress()){
      joining_=false;
      if(save()){
        joined_=true;connectedAt_=millis();
        renderer_.showWifiConnected(WiFi.localIP().toString().c_str());
      }else{failed_=true;WiFi.disconnect();}
      candidate_={};
    }else if(millis()-attempt_>=22000){
      joining_=false;failed_=true;candidate_={};WiFi.disconnect();
    }
  }
  // Leave time for the phone to read the success screen before removing the AP.
  if((joined_&&millis()-connectedAt_>=25000)||
     (!joined_&&millis()-started_>=600000))ESP.restart();
}
}
