#pragma once
#include <Arduino.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <WiFi.h>
#include "lyrics/LyricsModule.h"
#include "wifi/WifiModule.h"
#include "battery/Battery.h"
#include "eyes.h"

// ============================================================================
// Built-in Local Web Companion (http://miniagent.local)
//
// Lean PROGMEM-resident local control panel sharing port 80 with the wifi/
// captive portal. Zero external lyrics fetching, zero TLS, zero render-loop
// heap allocations.
//
// Endpoints:
//   - GET /              [Local Animation, Lyrics DJ & Battery Control WebUI]
//   - GET /api/status    [Local State, Lyrics DJ, Wi-Fi, BLE & Battery JSON]
//   - GET /api/sample    [Built-in Lyrics DJ Presets: 0=Arabic, 1=English, 2=Inst]
//   - GET /api/tune      [Transition Style / Speed / Sync Offset Tuning]
//   - GET /api/mode      [pet | lyrics | music | clock | battery]
//   - GET /api/emo       [All 14 Expressive Faces: e=0..13]
//   - GET /api/scene     [All 18 Cute Scenes: s=1..18]
//   - GET /api/tool      [Visual Tools on Main Screen: starfield|matrix|breathe|jukebox]
//   - GET /api/showcase  [Main Screen Cycle: a=next | a=toggle]
//   - GET /api/battery   [Local UI Preview: p=charge|full|low|normal|live]
//   - GET /wifi, /api/wifi/* [Modular Wi-Fi Captive Portal & Controls]
// ============================================================================

static const char WEB_UI_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>DeskBuddy Local Control</title>
<style>
  body{font-family:system-ui,-apple-system,sans-serif;background:#090e17;color:#e6f7ff;margin:0;padding:14px;max-width:500px;margin:auto}
  h1{color:#00eaff;font-size:1.25rem;margin:0 0 8px;display:flex;justify-content:space-between;align-items:center}
  .pill{font-size:12px;padding:9px 11px;border-radius:11px;margin:6px 0;line-height:1.5;border:1px solid #26456b;background:#0d1e33;color:#c7f1ff}
  .pill.chg{background:#0b2a1e;border-color:#1dd188;color:#a8fad6}
  .pill.low{background:#2d1613;border-color:#ff6b57;color:#ffd0c7}
  .card{background:#121b2b;border:1px solid #1e324d;border-radius:13px;padding:12px;margin:10px 0}
  .card b{display:block;margin-bottom:6px;font-size:13px;color:#8eeeff}
  button,a.btn{display:inline-block;text-decoration:none;background:#00d4ff;color:#05101a;border:none;border-radius:9px;padding:7px 10px;font-weight:700;font-size:12px;cursor:pointer;margin:3px 3px 3px 0}
  button.sec,a.sec{background:#1b2d45;color:#cdefff}
  button.warn{background:#47251d;color:#ffc4b8}
  button.ok{background:#123e2c;color:#9ef7cf}
  .grid{display:flex;flex-wrap:wrap;gap:3px}
  .kv{font-family:ui-monospace,monospace;font-size:11.5px;color:#bdeeff}
  .bars{display:inline-flex;gap:2px;vertical-align:middle;margin:0 4px}
  .bars i{display:inline-block;width:5px;height:10px;border-radius:1px;background:#1e3552}
  .bars i.on{background:#00eaff}
  .bars i.chg{background:#1dd188}
  .bars i.low{background:#ff6b57}
  #st{font-size:12px;color:#7ee8ff;min-height:16px;margin:4px 2px}
  .sub{font-size:11px;color:#7ea0bd;margin:-3px 0 6px}
</style>
</head>
<body>
  <h1>DeskBuddy <a class="btn sec" href="/wifi">Wi-Fi Setup</a></h1>

  <div id="info" class="pill">Loading local status...</div>
  <div id="st">Local companion ready.</div>

  <div class="card">
    <b>Main Screen Showcase &amp; Modes</b>
    <div class="grid">
      <button onclick="cmd('/api/showcase?a=next')">Next Animation &raquo;</button>
      <button id="cycBtn" class="sec" onclick="cmd('/api/showcase?a=toggle')">Auto-Cycle</button>
      <button class="sec" onclick="cmd('/api/mode?m=pet')">Pet Eyes</button>
      <button class="sec" onclick="cmd('/api/mode?m=lyrics')">Lyrics DJ</button>
      <button class="sec" onclick="cmd('/api/mode?m=battery')">Battery Deck</button>
      <button class="sec" onclick="cmd('/api/mode?m=music')">Music Remote</button>
      <button class="sec" onclick="cmd('/api/mode?m=clock')">Desk Clock</button>
    </div>
  </div>

  <div class="card">
    <b>Lyrics DJ &amp; Circular Audio Visualizer (Built-in)</b>
    <div class="grid">
      <button onclick="cmd('/api/sample?i=0')">Arabic DJ (Tamally Maak)</button>
      <button onclick="cmd('/api/sample?i=1')">English DJ (Blinding Lights)</button>
      <button class="sec" onclick="cmd('/api/sample?i=2')">Instrumental (Pet Mode)</button>
      <button class="sec" onclick="cmd('/api/tune?style=0')">Morph</button>
      <button class="sec" onclick="cmd('/api/tune?style=1')">Slide</button>
      <button class="sec" onclick="cmd('/api/tune?style=2')">Fade</button>
      <button class="sec" onclick="cmd('/api/tune?speed=350')">Fast</button>
      <button class="sec" onclick="cmd('/api/tune?speed=520')">Smooth</button>
    </div>
  </div>

  <div class="card">
    <b>Fun &amp; Tools (Opens Section)</b>
    <div class="grid">
      <button class="sec" onclick="cmd('/api/tool?t=starfield')">3D Starfield</button>
      <button class="sec" onclick="cmd('/api/tool?t=matrix')">Matrix Rain</button>
      <button class="sec" onclick="cmd('/api/tool?t=breathe')">Breathing Zen</button>
      <button class="sec" onclick="cmd('/api/tool?t=jukebox')">Jukebox EQ Dance</button>
    </div>
  </div>

  <div class="card">
    <b>Battery &amp; Charging — Local UI Preview</b>
    <div class="sub">Previews local OLED DJ animations without hardware changes</div>
    <div class="grid">
      <button class="ok" onclick="cmd('/api/battery?p=charge')">Preview Charging</button>
      <button class="ok" onclick="cmd('/api/battery?p=full')">Preview Full</button>
      <button class="warn" onclick="cmd('/api/battery?p=low')">Preview Low Batt</button>
      <button class="sec" onclick="cmd('/api/battery?p=normal')">Preview Normal</button>
      <button onclick="cmd('/api/battery?p=live')">Live ADC</button>
    </div>
  </div>

  <div class="card">
    <b>All 14 Faces &amp; Expressions</b>
    <div id="emos" class="grid"></div>
  </div>

  <div class="card">
    <b>All 18 Cute Activity Scenes</b>
    <div id="scenes" class="grid"></div>
  </div>

<script>
const EMOS=['Normal','Happy','Love','Annoyed','Angry','Sad','Surprised','Sleepy','Suspicious','Dizzy','Wink','Starry','Cool','Shy'];
const SCENES=['Reading','Workout','Coffee','Music Vibe','Night Sleep','Gamer','Hacker','Chef','Pizza','Rainy','Sunny Cool','Rocket','Heartbeat','Meditate','Party','Ghost','Power Charge','DJ Party'];
const st=t=>document.getElementById('st').textContent=t;

function mkGrid(id,arr,url,off){
  const el=document.getElementById(id);
  arr.forEach((n,i)=>{
    const b=document.createElement('button');
    b.className='sec'; b.textContent=n;
    b.onclick=()=>cmd(url+(i+off));
    el.appendChild(b);
  });
}
mkGrid('emos',EMOS,'/api/emo?e=',0);
mkGrid('scenes',SCENES,'/api/scene?s=',1);

async function cmd(u){
  try{ const r=await fetch(u); st(await r.text()); poll(); }
  catch(e){ st('Connection error'); }
}

async function poll(){
  try{
    const r=await fetch('/api/status');
    const j=await r.json();
    const box=document.getElementById('info');
    const bs=j.batteryState||'NORMAL';
    const isChg=(bs==='CHARGING'||bs==='FULL');
    const isLow=(bs==='LOW_WARNING'||bs==='CRITICAL_SHUTDOWN');
    box.className='pill'+(isChg?' chg':isLow?' low':'');
    let segs='<span class="bars">';
    for(let i=0;i<10;i++){
      const c=i<(j.batteryBars||0)?(isChg?'chg':isLow?'low':'on'):'';
      segs+='<i class="'+c+'"></i>';
    }
    segs+='</span>';
    box.innerHTML=
      '<b>Screen: '+(j.activeAnim||'Pet')+'</b><br>'+
      '<span class="kv">Battery: '+bs+segs+(j.batteryVolts||'--')+'V ('+(j.batteryBars||0)+'/10 '+(j.batterySource||'USB')+')</span><br>'+
      '<span class="kv">Lyrics : '+(j.title||'--')+' ('+(j.cues||0)+' cues, '+(j.style||'Morph')+')</span><br>'+
      '<span class="kv">Wi-Fi  : '+(j.wifiState||'--')+(j.wifiSsid?' ['+j.wifiSsid+' '+j.rssi+'dBm]':'')+' | BLE: '+(j.bleConnected?'CONNECTED':'READY')+'</span>';
    document.getElementById('cycBtn').textContent='Auto-Cycle: '+(j.autoCycle?'ON':'OFF');
  }catch(e){}
}
poll();
setInterval(poll,3500);
</script>
</body>
</html>
)rawliteral";

class WebCompanion {
public:
  using ModeCallback       = void (*)(const char* mode);
  using EmoCallback        = void (*)(uint8_t emo);
  using SceneCallback      = void (*)(uint8_t scene);
  using ToolCallback       = void (*)(const char* tool);
  using ShowcaseCallback   = const char* (*)(const char* action);
  using BleQueryCallback   = bool (*)();
  using StatusTextCallback = const char* (*)();
  using BoolQueryCallback  = bool (*)();

  struct Hooks {
    ModeCallback       onMode        = nullptr;
    EmoCallback        onEmo         = nullptr;
    SceneCallback      onScene       = nullptr;
    ToolCallback       onTool        = nullptr;
    ShowcaseCallback   onShowcase    = nullptr;
    BleQueryCallback   isBleOnline   = nullptr;
    StatusTextCallback getActiveAnim = nullptr;
    BoolQueryCallback  isAutoCycle   = nullptr;
  };

  void begin(Lyrics::LyricsModule* lyrics, WifiMod::WifiManager* wifi,
             BatteryMod::BatteryModule* battery, const Hooks& hooks) {
    lyrics_  = lyrics;
    wifi_    = wifi;
    battery_ = battery;
    hooks_   = hooks;

    if (wifi_) wifi_->registerWebRoutes(server_);

    server_.on("/", HTTP_GET, [this]() {
      if (wifi_ && wifi_->isPortalOpen() && !wifi_->isOnline()) {
        server_.send_P(200, "text/html; charset=utf-8", WifiMod::WIFI_PORTAL_HTML);
      } else {
        server_.send_P(200, "text/html; charset=utf-8", WEB_UI_HTML);
      }
    });

    // Compact local-only status JSON (Lyrics DJ + Wi-Fi + BLE + Battery + Active Animation)
    server_.on("/api/status", HTTP_GET, [this]() {
      char buf[384];
      const char* lTitle = lyrics_ ? lyrics_->metadata().title : "";
      const char* lStyle = lyrics_ ? lyrics_->transitionStyleName() : "Morph";
      uint8_t     lCues  = lyrics_ ? lyrics_->cueCount() : 0;
      bool        lAct   = lyrics_ && lyrics_->shouldActivate();
      const char* aAnim  = hooks_.getActiveAnim ? hooks_.getActiveAnim() : "Pet";
      bool        autoC  = hooks_.isAutoCycle ? hooks_.isAutoCycle() : true;
      bool        bleOn  = hooks_.isBleOnline ? hooks_.isBleOnline() : false;

      WifiMod::WifiStatusInfo wi = wifi_ ? wifi_->getInfo() : WifiMod::WifiStatusInfo{};
      const BatteryMod::BatteryTelemetry bt = battery_ ? battery_->telemetry() : BatteryMod::BatteryTelemetry{};
      const char* bSrc = bt.mockActive ? "PREVIEW" : (bt.sensorValid ? "LIVE" : "USB");

      snprintf(buf, sizeof(buf),
        "{\"activeAnim\":\"%s\",\"autoCycle\":%s,"
        "\"title\":\"%s\",\"cues\":%u,\"lyricsActive\":%s,\"style\":\"%s\","
        "\"wifiState\":\"%s\",\"wifiSsid\":\"%s\",\"wifiIp\":\"%s\",\"rssi\":%d,"
        "\"bleConnected\":%s,"
        "\"batteryState\":\"%s\",\"batteryVolts\":%.2f,\"batteryBars\":%u,\"batterySource\":\"%s\"}",
        aAnim, autoC ? "true" : "false",
        lTitle, (unsigned)lCues, lAct ? "true" : "false", lStyle,
        WifiMod::stateName(wi.state), wi.activeSsid, wi.ipStr, (int)wi.rssi,
        bleOn ? "true" : "false",
        BatteryMod::stateName(bt.state), (double)bt.filteredVolts, (unsigned)bt.segments, bSrc
      );
      server_.send(200, "application/json", buf);
    });

    // Built-in Lyrics DJ Presets (0=Arabic, 1=English, 2=Instrumental -> Pet Mode)
    server_.on("/api/sample", HTTP_GET, [this]() {
      uint8_t idx = (uint8_t)server_.arg("i").toInt();
      if (!lyrics_) { server_.send(500, "text/plain", "ERR"); return; }
      bool hasLrc = lyrics_->loadSampleTrack(idx);
      if (hasLrc) {
        if (hooks_.onMode) hooks_.onMode("lyrics");
        server_.send(200, "text/plain", String("DJ Preset: ") + lyrics_->metadata().title);
      } else {
        if (hooks_.onMode) hooks_.onMode("pet");
        server_.send(200, "text/plain", "Instrumental -> Standard Pet Mode");
      }
    });

    // Transition & Sync Tuning for Built-in Lyrics DJ
    server_.on("/api/tune", HTTP_GET, [this]() {
      if (!lyrics_) { server_.send(500, "text/plain", "ERR"); return; }
      if (server_.hasArg("style"))  lyrics_->setTransitionStyle((Lyrics::TransitionStyle)server_.arg("style").toInt());
      if (server_.hasArg("speed"))  lyrics_->setTransitionDurationMs((uint16_t)server_.arg("speed").toInt());
      if (server_.hasArg("offset")) lyrics_->setSyncOffsetMs(lyrics_->config().syncOffsetMs + server_.arg("offset").toInt());
      server_.send(200, "text/plain", String("Style=") + lyrics_->transitionStyleName() +
                   " Dur=" + String(lyrics_->config().transitionDurationMs) +
                   "ms Off=" + String(lyrics_->config().syncOffsetMs) + "ms");
    });

    // Screen Modes: pet | lyrics | music | clock | battery
    server_.on("/api/mode", HTTP_GET, [this]() {
      String m = server_.arg("m");
      if (hooks_.onMode) hooks_.onMode(m.c_str());
      server_.send(200, "text/plain", "Mode -> " + m);
    });

    // All 14 Faces / Expressions (e=0..13)
    server_.on("/api/emo", HTTP_GET, [this]() {
      uint8_t e = (uint8_t)server_.arg("e").toInt();
      if (hooks_.onEmo) hooks_.onEmo(e);
      server_.send(200, "text/plain", String("Face -> ") + emotionName((Emotion)(e % EMO_COUNT)));
    });

    // All 18 Cute Activity Scenes (s=1..18)
    server_.on("/api/scene", HTTP_GET, [this]() {
      uint8_t s = (uint8_t)server_.arg("s").toInt();
      if (hooks_.onScene) hooks_.onScene(s);
      server_.send(200, "text/plain", String("Scene -> ") + sceneName((ActivityScene)(s % SCENE_COUNT)));
    });

    // Visual Tools directly on Main Screen (starfield | matrix | breathe | jukebox)
    server_.on("/api/tool", HTTP_GET, [this]() {
      String t = server_.arg("t");
      if (hooks_.onTool) hooks_.onTool(t.c_str());
      server_.send(200, "text/plain", "Visual -> " + t);
    });

    // Showcase Cycle / Auto-Cycle Toggle (a=next | a=toggle)
    server_.on("/api/showcase", HTTP_GET, [this]() {
      String a = server_.arg("a");
      const char* msg = hooks_.onShowcase ? hooks_.onShowcase(a.c_str()) : "OK";
      server_.send(200, "text/plain", msg);
    });

    // Local Battery UI Preview Controls (p=charge | full | low | normal | live)
    server_.on("/api/battery", HTTP_GET, [this]() {
      if (!battery_) { server_.send(500, "text/plain", "ERR"); return; }
      String p = server_.arg("p");
      p.toLowerCase();
      if      (p == "charge") { battery_->setMockState(BatteryMod::BATT_CHARGING);    if (hooks_.onMode) hooks_.onMode("battery"); }
      else if (p == "full")   { battery_->setMockState(BatteryMod::BATT_FULL);        if (hooks_.onMode) hooks_.onMode("battery"); }
      else if (p == "low")    { battery_->setMockState(BatteryMod::BATT_LOW_WARNING); if (hooks_.onMode) hooks_.onMode("battery"); }
      else if (p == "normal") { battery_->setMockState(BatteryMod::BATT_NORMAL);      if (hooks_.onMode) hooks_.onMode("battery"); }
      else                    { battery_->clearMock();                                if (hooks_.onMode) hooks_.onMode("battery"); }
      server_.send(200, "text/plain", String("Battery Preview -> ") + BatteryMod::stateName(battery_->state()));
    });

    server_.onNotFound([this]() {
      if (wifi_ && wifi_->isPortalOpen()) {
        server_.sendHeader("Location", "http://192.168.4.1/wifi", true);
        server_.send(302, "text/plain", "");
      } else {
        server_.send(404, "text/plain", "Not found");
      }
    });

    server_.begin();
    started_ = true;
  }

  // Non-blocking main loop poll (services local HTTP server & mDNS)
  void update() {
    if (!started_) return;
    if (wifi_ && wifi_->isOnline() && !mdnsStarted_) {
      if (MDNS.begin("miniagent")) {
        MDNS.addService("http", "tcp", 80);
        mdnsStarted_ = true;
        Serial.printf("[WEB] Companion ready at http://miniagent.local (heap=%lu, maxBlk=%lu)\n",
                      (unsigned long)ESP.getFreeHeap(), (unsigned long)ESP.getMaxAllocHeap());
      }
    }
    server_.handleClient();
  }

private:
  WebServer                  server_{80};
  Lyrics::LyricsModule*      lyrics_      = nullptr;
  WifiMod::WifiManager*      wifi_        = nullptr;
  BatteryMod::BatteryModule* battery_     = nullptr;
  Hooks                      hooks_;
  bool                       started_     = false;
  bool                       mdnsStarted_ = false;
};
