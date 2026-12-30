#pragma once
#include <Arduino.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <WiFi.h>
#include "WifiTypes.h"
#include "WifiStorage.h"

// ============================================================================
// wifi/WifiPortal.h
// Lightweight AP Captive Portal ("MiniAgent-Setup" @ 192.168.4.1) + REST API.
// Lets the user scan 2.4 GHz networks, pick one, enter/update a password, or
// forget a saved network from their phone without re-flashing!
// SECURITY: Never returns or prints saved passwords!
// ============================================================================

namespace WifiMod {

static const char WIFI_PORTAL_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Mini Agent Wi-Fi Setup</title>
<style>
  body{font-family:system-ui,-apple-system,sans-serif;background:#090e17;color:#e6f7ff;margin:0;padding:16px;max-width:440px;margin:auto}
  h1{color:#00eaff;font-size:1.3rem;margin:0 0 8px}
  .card{background:#121b2b;border:1px solid #1e324d;border-radius:14px;padding:14px;margin:10px 0}
  input{width:100%;box-sizing:border-box;background:#080d16;color:#fff;border:1px solid #29466a;border-radius:10px;padding:10px;font-size:15px;margin:6px 0}
  button{background:#00d4ff;color:#05101a;border:none;border-radius:10px;padding:10px 14px;font-weight:700;font-size:14px;cursor:pointer;margin:4px 4px 0 0}
  button.sec{background:#1e324d;color:#cdefff}
  button.del{background:#4d1e2b;color:#ffb8c8;padding:6px 10px;font-size:12px}
  .net{display:flex;justify-content:space-between;align-items:center;background:#0c1422;padding:9px 10px;border-radius:8px;margin:5px 0;cursor:pointer;border:1px solid #1d314a}
  .net:hover{border-color:#00eaff}
  .meta{font-size:12px;color:#7ee8ff}
  #st{font-size:13px;color:#7ee8ff;min-height:18px;margin:6px 0}
</style>
</head>
<body>
  <h1>Mini Agent Wi-Fi Setup</h1>
  <div id="st">Loading Wi-Fi status...</div>

  <div class="card">
    <b>Connect / Save Network (2.4 GHz)</b>
    <input id="ssid" placeholder="Wi-Fi Network Name (SSID)">
    <input id="pass" type="password" placeholder="Wi-Fi Password (never logged)">
    <button onclick="saveNet()">Save &amp; Connect</button>
    <button class="sec" onclick="triggerScan()">Rescan 2.4GHz</button>
  </div>

  <div class="card">
    <b>Nearby 2.4 GHz Networks</b>
    <div id="scanList" class="meta">Tap Rescan to discover networks...</div>
  </div>

  <div class="card">
    <b>Saved Networks (Priority Order)</b>
    <div id="savedList" class="meta">Loading...</div>
  </div>

<script>
const st = t => document.getElementById('st').textContent = t;
async function refresh(){
  try{
    const r = await fetch('/api/wifi/status');
    const j = await r.json();
    let msg = 'State: ' + j.state + (j.ssid ? ' | ' + j.ssid : '') + (j.ip ? ' (' + j.ip + ')' : '') + ' | RSSI: ' + j.rssi + 'dBm';
    if (j.provState === 'TESTING') msg = 'Testing "' + j.provSsid + '" before saving...';
    else if (j.provState === 'SUCCESS') msg = 'Connected & saved "' + j.provSsid + '" (' + j.ip + ')! Setup AP closing shortly.';
    else if (j.provState === 'FAILED') msg = 'Failed to join "' + j.provSsid + '" (reason ' + j.provReason + '). Prior saved Wi-Fi preserved!';
    st(msg);
    const sl = document.getElementById('savedList');
    sl.innerHTML = '';
    (j.saved || []).forEach((s, i) => {
      const d = document.createElement('div'); d.className = 'net';
      d.innerHTML = '<span>#'+(i+1)+' '+s+'</span>';
      const b = document.createElement('button'); b.className='del'; b.textContent='Forget';
      b.onclick = async (e) => { e.stopPropagation(); await fetch('/api/wifi/forget?ssid='+encodeURIComponent(s), {method:'POST'}); refresh(); };
      d.onclick = () => { document.getElementById('ssid').value = s; };
      d.appendChild(b); sl.appendChild(d);
    });
    const sc = document.getElementById('scanList');
    sc.innerHTML = '';
    (j.scan || []).forEach(n => {
      const d = document.createElement('div'); d.className = 'net';
      d.innerHTML = '<span>'+n.ssid+(n.saved?' *':'')+'</span><span class="meta">'+n.rssi+'dBm ch'+n.ch+'</span>';
      d.onclick = () => { document.getElementById('ssid').value = n.ssid; document.getElementById('pass').focus(); };
      sc.appendChild(d);
    });
    if(!(j.scan||[]).length) sc.textContent = 'No scan results yet. Tap Rescan.';
  }catch(e){ st('Waiting for robot...'); }
}
async function triggerScan(){
  st('Scanning nearby 2.4 GHz networks...');
  await fetch('/api/wifi/scan', {method:'POST'});
  setTimeout(refresh, 2400);
}
async function saveNet(){
  const s = document.getElementById('ssid').value.trim();
  const p = document.getElementById('pass').value;
  if(!s){ st('Enter an SSID first!'); return; }
  st('Saving "' + s + '" and connecting...');
  const body = 'ssid=' + encodeURIComponent(s) + '&pass=' + encodeURIComponent(p);
  const r = await fetch('/api/wifi/connect', {method:'POST', headers:{'Content-Type':'application/x-www-form-urlencoded'}, body});
  st(await r.text());
  setTimeout(refresh, 3500);
}
refresh();
setInterval(refresh, 4500);
</script>
</body>
</html>
)rawliteral";

class WifiPortal {
public:
  static constexpr const char* AP_SSID = "MiniAgent-Setup";

  void startAP() {
    if (apActive_) return;
    WiFi.mode(WIFI_AP_STA);
    WiFi.softAP(AP_SSID); // Open setup AP at 192.168.4.1
    if (!dns_) dns_ = new DNSServer();
    if (dns_) dns_->start(53, "*", WiFi.softAPIP());
    apActive_ = true;
    Serial.printf("[WIFI-AP] Captive portal started: SSID='%s' IP=%s\n",
                  AP_SSID, WiFi.softAPIP().toString().c_str());
  }

  void stopAP() {
    if (!apActive_) return;
    if (dns_) {
      dns_->stop();
      delete dns_;
      dns_ = nullptr;
    }
    WiFi.softAPdisconnect(true);
    WiFi.mode(WIFI_STA);
    apActive_ = false;
    Serial.println(F("[WIFI-AP] Captive portal stopped"));
  }

  void update() {
    if (apActive_ && dns_) dns_->processNextRequest();
  }

  bool isActive() const { return apActive_; }
  IPAddress apIP() const { return WiFi.softAPIP(); }

private:
  DNSServer* dns_     = nullptr;
  bool       apActive_ = false;
};

} // namespace WifiMod
