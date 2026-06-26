#include <Arduino.h>
#include <Wire.h>
#include <SoftwareSerial.h>
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#ifndef WIFI_SSID
#define WIFI_SSID "ORBI00"
#endif

#ifndef WIFI_PASSWORD
#define WIFI_PASSWORD "calmmango970"
#endif

namespace {
constexpr uint8_t ScreenWidth = 128;
constexpr uint8_t ScreenHeight = 64;

constexpr uint8_t OledSdaPin = D6;
constexpr uint8_t OledSclPin = D5;
constexpr uint8_t RpRxPin = D7;
constexpr uint8_t RpTxPin = D8;

constexpr uint32_t RpBaud = 57600;
constexpr uint32_t LinkTimeoutMs = 5000;
constexpr uint32_t PingIntervalMs = 1000;
constexpr uint32_t OledIntervalMs = 250;
constexpr uint32_t LoadingScreenMs = 3500;
constexpr uint32_t WifiConnectTimeoutMs = 15000;
constexpr uint32_t WifiRetryIntervalMs = 30000;

const char* ApSsid = "Cyberdeck-Bridge";
const char* ApPassword = "cyberdeck";

Adafruit_SSD1306 display(ScreenWidth, ScreenHeight, &Wire, -1);
SoftwareSerial rpSerial(RpRxPin, RpTxPin);
ESP8266WebServer server(80);

char lineBuffer[64];
size_t lineLength = 0;

unsigned long lastRpSeenMs = 0;
unsigned long lastPingSentMs = 0;
unsigned long lastOledDrawMs = 0;
unsigned long wifiStartedMs = 0;
unsigned long lastWifiRetryMs = 0;
unsigned long bootStartedMs = 0;

bool oledReady = false;
bool serverReady = false;
bool apStarted = false;
String ipAddress = "0.0.0.0";
String lastRpMessage = "booting";

const char IndexHtml[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<title>Cyberdeck</title>
<style>
  *{margin:0;padding:0;box-sizing:border-box}
  html,body{height:100%;overflow:hidden}
  body{background:#080a0d;color:#d7fbe8;font-family:ui-monospace,SFMono-Regular,Consolas,"Liberation Mono",monospace;display:grid;place-items:center;padding:24px;touch-action:manipulation;-webkit-user-select:none;user-select:none}
  main{width:min(1200px,100%);border:1px solid #245245;background:#10151a;padding:18px;border-radius:8px;box-shadow:0 20px 70px #0008}
  h1{font-size:clamp(2rem,10vw,3.6rem);line-height:.9;letter-spacing:0;text-transform:uppercase;color:#76f7b1;margin-bottom:12px}
  .sub{color:#7d9b91;margin-bottom:22px}
  .grid{display:grid;grid-template-columns:1fr 1fr;gap:10px;margin-bottom:18px}
  .stat{border:1px solid #263b40;padding:10px;border-radius:6px;background:#0b1014}
  .label{display:block;color:#7d9b91;font-size:.78rem;margin-bottom:5px;text-transform:uppercase}
  .value{font-size:1rem;word-break:break-word}
  #rp.linked{color:#76f7b1}
  #rp.offline{color:#ff758f}
  .keyboard{display:grid;gap:8px}
  .key-row{display:grid;grid-template-columns:repeat(24,minmax(0,1fr));gap:6px}
  .gap{visibility:hidden}
  button{min-height:46px;border:1px solid #76f7b1;background:#0b1014;color:#d7fbe8;font:700 .82rem ui-monospace,SFMono-Regular,Consolas,monospace;border-radius:6px;cursor:pointer;touch-action:manipulation;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
  button:hover{background:#173527}
  button:active,button.down{transform:translateY(1px);filter:brightness(1.35)}
  button.jump{border-color:#f8d66d}
  button.jump:hover{background:#3a3116}
  button.action{border-color:#6dc7ff}
  button.action:hover{background:#102d42}
  .w2{grid-column:span 2}.w3{grid-column:span 3}.w4{grid-column:span 4}.w5{grid-column:span 5}.w6{grid-column:span 6}
  .fs{position:fixed;right:10px;top:10px;z-index:2;min-height:34px;padding:0 12px;border-color:#6dc7ff;font-size:.8rem}
  .rotate{display:none}
  @media (max-width:920px) and (orientation:landscape) {
    body{display:block;padding:0;background:#080a0d}
    main{width:100vw;height:100vh;height:100dvh;border:0;border-radius:0;box-shadow:none;padding:8px;padding-left:max(8px,env(safe-area-inset-left));padding-right:max(8px,env(safe-area-inset-right));padding-bottom:max(18px,calc(env(safe-area-inset-bottom) + 12px));display:grid;grid-template-rows:auto minmax(0,1fr);gap:8px}
    h1,.sub{display:none}
    .grid{grid-template-columns:repeat(4,1fr);gap:6px;margin:0}
    .stat{min-height:34px;padding:5px 7px;border-radius:5px}
    .label{font-size:.58rem;margin-bottom:2px}
    .value{font-size:.72rem;line-height:1.1}
    .keyboard{height:100%;min-height:0;grid-template-rows:repeat(6,minmax(0,1fr));gap:5px}
    .key-row{gap:4px}
    button{height:100%;min-height:0;border-width:1px;border-radius:5px;font-size:clamp(.48rem,1.85vw,.95rem)}
    .fs{position:fixed;right:8px;top:8px;min-height:28px;height:auto;border-width:1px;font-size:.68rem}
  }
  @media (max-width:620px) and (orientation:portrait) {
    body{padding:18px}
    main{display:none}
    .rotate{display:grid;place-items:center;text-align:center;min-height:100vh;color:#d7fbe8}
    .rotate strong{display:block;color:#76f7b1;font-size:1.35rem;margin-bottom:8px}
  }
</style>
</head>
<body>
<main>
  <h1>Cyberdeck</h1>
  <p class="sub">ESP8266 to RP2040 Zero bridge</p>
  <section class="grid">
    <div class="stat"><span class="label">RP2040</span><span id="rp" class="value offline">offline</span></div>
    <div class="stat"><span class="label">Wi-Fi</span><span id="wifi" class="value">starting</span></div>
    <div class="stat"><span class="label">Address</span><span id="ip" class="value">0.0.0.0</span></div>
    <div class="stat"><span class="label">Last message</span><span id="msg" class="value">booting</span></div>
  </section>
  <button id="fullscreen" class="fs" type="button">FULL</button>
  <section class="keyboard">
    <div class="key-row">
      <button data-command="KEY:ESC">ESC</button><span class="gap"></span><button data-command="KEY:F1">F1</button><button data-command="KEY:F2">F2</button><button data-command="KEY:F3">F3</button><button data-command="KEY:F4">F4</button><span class="gap"></span><button data-command="KEY:F5">F5</button><button data-command="KEY:F6">F6</button><button data-command="KEY:F7">F7</button><button data-command="KEY:F8">F8</button><span class="gap"></span><button data-command="KEY:F9">F9</button><button data-command="KEY:F10">F10</button><button data-command="KEY:F11">F11</button><button data-command="KEY:F12">F12</button><span class="gap"></span><button data-command="KEY:PRINTSCREEN">PRT</button><button data-command="KEY:SCROLLLOCK">SCR</button><button data-command="KEY:PAUSE">PAU</button><span class="gap"></span><button data-command="KEY:NUMLOCK">NUM</button><button data-command="KEY:NUM_SLASH">/</button><button data-command="KEY:NUM_ASTERISK">*</button>
    </div>
    <div class="key-row">
      <button data-command="KEY:GRAVE">`</button><button data-command="KEY:1">1</button><button data-command="KEY:2">2</button><button data-command="KEY:3">3</button><button data-command="KEY:4">4</button><button data-command="KEY:5">5</button><button data-command="KEY:6">6</button><button data-command="KEY:7">7</button><button data-command="KEY:8">8</button><button data-command="KEY:9">9</button><button data-command="KEY:0">0</button><button data-command="KEY:MINUS">-</button><button data-command="KEY:EQUALS">=</button><button class="w2" data-command="KEY:BACKSPACE">BACK</button><span class="gap"></span><button data-command="KEY:INSERT">INS</button><button data-command="KEY:HOME_KEY">HOME</button><button data-command="KEY:PAGEUP">PGUP</button><span class="gap"></span><button data-command="KEY:NUM7">7</button><button data-command="KEY:NUM8">8</button><button data-command="KEY:NUM9">9</button><button data-command="KEY:NUM_MINUS">-</button>
    </div>
    <div class="key-row">
      <button class="w2" data-command="KEY:TAB">TAB</button><button data-command="KEY:Q">Q</button><button data-command="KEY:W">W</button><button data-command="KEY:E">E</button><button data-command="KEY:R">R</button><button data-command="KEY:T">T</button><button data-command="KEY:Y">Y</button><button data-command="KEY:U">U</button><button data-command="KEY:I">I</button><button data-command="KEY:O">O</button><button data-command="KEY:P">P</button><button data-command="KEY:LEFT_BRACKET">[</button><button data-command="KEY:RIGHT_BRACKET">]</button><button data-command="KEY:BACKSLASH">\</button><span class="gap"></span><button data-command="KEY:DELETE">DEL</button><button data-command="KEY:END">END</button><button data-command="KEY:PAGEDOWN">PGDN</button><span class="gap"></span><button data-command="KEY:NUM4">4</button><button data-command="KEY:NUM5">5</button><button data-command="KEY:NUM6">6</button><button data-command="KEY:NUM_PLUS">+</button>
    </div>
    <div class="key-row">
      <button class="w2" data-command="KEY:CAPSLOCK">CAPS</button><button data-command="KEY:A">A</button><button data-command="KEY:S">S</button><button data-command="KEY:D">D</button><button data-command="KEY:F">F</button><button data-command="KEY:G">G</button><button data-command="KEY:H">H</button><button data-command="KEY:J">J</button><button data-command="KEY:K">K</button><button data-command="KEY:L">L</button><button data-command="KEY:SEMICOLON">;</button><button data-command="KEY:QUOTE">'</button><button class="w2" data-command="KEY:ENTER">ENTER</button><span class="gap"></span><button class="action" data-command="HOME">/HOME</button><button class="jump" data-command="JUMP">JUMP</button><button data-command="KEY:UP">UP</button><span class="gap"></span><button data-command="KEY:NUM1">1</button><button data-command="KEY:NUM2">2</button><button data-command="KEY:NUM3">3</button><button data-command="KEY:NUM_ENTER">ENT</button>
    </div>
    <div class="key-row controls">
      <button class="w3 action" data-hold="SHIFT">SHIFT</button><button data-command="KEY:Z">Z</button><button data-command="KEY:X">X</button><button data-command="KEY:C">C</button><button data-command="KEY:V">V</button><button data-command="KEY:B">B</button><button data-command="KEY:N">N</button><button data-command="KEY:M">M</button><button data-command="KEY:COMMA">,</button><button data-command="KEY:PERIOD">.</button><button data-command="KEY:SLASH">/</button><button class="w3 action" data-hold="SHIFT">SHIFT</button><span class="gap"></span><button data-command="KEY:LEFT">LEFT</button><button data-command="KEY:DOWN">DOWN</button><button data-command="KEY:RIGHT">RIGHT</button><span class="gap"></span><button class="w2" data-command="KEY:NUM0">0</button><button data-command="KEY:NUM_PERIOD">.</button>
    </div>
    <div class="key-row">
      <button class="w2 action" data-hold="CTRL">CTRL</button><button class="w2 action" data-hold="ALT">ALT</button><button class="w6" data-command="KEY:SPACE">SPACE</button><button class="w2 action" data-hold="ALT">ALT</button><button class="w2 action" data-hold="CTRL">CTRL</button><span class="gap"></span><span class="gap"></span><span class="gap"></span><span class="gap"></span><span class="gap"></span><span class="gap"></span><button class="w2" data-command="KEY:ESC">ESC</button><button class="w2" data-command="KEY:ENTER">ENTER</button>
    </div>
  </section>
</main>
<div class="rotate"><div><strong>Rotate phone</strong>Landscape keyboard is ready.</div></div>
<script>
const rp=document.getElementById('rp');
const wifi=document.getElementById('wifi');
const ip=document.getElementById('ip');
const msg=document.getElementById('msg');
const fullscreen=document.getElementById('fullscreen');
const keys=document.querySelectorAll('button[data-command],button[data-hold]');
function poll(){
  fetch('/status',{cache:'no-store'}).then(r=>r.json()).then(d=>{
    rp.textContent=d.rp2040;
    rp.className='value '+(d.rp2040==='linked'?'linked':'offline');
    wifi.textContent=d.wifi;
    ip.textContent=d.ip;
    msg.textContent=d.lastMessage;
  }).catch(()=>{rp.textContent='offline';rp.className='value offline'});
}
function cmd(name){
  const img=new Image();
  img.src='/command?name='+encodeURIComponent(name)+'&t='+Date.now();
}
function syncFullscreen(){
  fullscreen.textContent=document.fullscreenElement?'EXIT':'FULL';
}
fullscreen.addEventListener('click',event=>{
  event.preventDefault();
  if(!document.fullscreenEnabled){return;}
  if(document.fullscreenElement){document.exitFullscreen().catch(()=>{});}
  else{document.documentElement.requestFullscreen().catch(()=>{});}
});
document.addEventListener('fullscreenchange',syncFullscreen);
keys.forEach(key=>{
  let active=false;
  const fire=event=>{
    event.preventDefault();
    if(active){return;}
    active=true;
    key.classList.add('down');
    if(key.dataset.hold){cmd('DOWN:'+key.dataset.hold);}
    else{cmd(key.dataset.command);}
  };
  const lift=event=>{
    if(event){event.preventDefault();}
    if(!active){return;}
    active=false;
    key.classList.remove('down');
    if(key.dataset.hold){cmd('UP:'+key.dataset.hold);}
  };
  if(window.PointerEvent){
    key.addEventListener('pointerdown',fire);
    key.addEventListener('pointerup',lift);
    key.addEventListener('pointercancel',lift);
    key.addEventListener('pointerleave',lift);
  }else{
    key.addEventListener('touchstart',fire,{passive:false});
    key.addEventListener('touchend',lift,{passive:false});
    key.addEventListener('touchcancel',lift,{passive:false});
    key.addEventListener('mousedown',fire);
    key.addEventListener('mouseup',lift);
    key.addEventListener('mouseleave',lift);
  }
});
setInterval(poll,1000);
poll();
</script>
</body>
</html>
)rawliteral";

bool rpLinked() {
  return lastRpSeenMs != 0 && millis() - lastRpSeenMs < LinkTimeoutMs;
}

String wifiState() {
  if (WiFi.status() == WL_CONNECTED) {
    return "station";
  }
  return apStarted ? "access point" : "connecting";
}

void updateIpAddress() {
  if (WiFi.status() == WL_CONNECTED) {
    ipAddress = WiFi.localIP().toString();
  } else if (apStarted) {
    ipAddress = WiFi.softAPIP().toString();
  } else {
    ipAddress = "0.0.0.0";
  }
}

void startWifi() {
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  wifiStartedMs = millis();
  lastWifiRetryMs = wifiStartedMs;
}

void maintainWifi() {
  updateIpAddress();

  if (WiFi.status() == WL_CONNECTED) {
    return;
  }

  const unsigned long now = millis();
  if (!apStarted && now - wifiStartedMs > WifiConnectTimeoutMs) {
    WiFi.mode(WIFI_AP_STA);
    WiFi.softAP(ApSsid, ApPassword);
    apStarted = true;
    updateIpAddress();
  }

  if (now - lastWifiRetryMs > WifiRetryIntervalMs) {
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    lastWifiRetryMs = now;
  }
}

void sendRpLine(const char* line) {
  rpSerial.print(line);
  rpSerial.print('\n');
}

void handleRpLine(const char* line) {
  if (strcmp(line, "ERR:UNKNOWN") == 0) {
    return;
  }

  if (strcmp(line, "PONG") == 0 || strcmp(line, "READY") == 0 || strncmp(line, "OK:", 3) == 0) {
    lastRpSeenMs = millis();
  }

  lastRpMessage = line;
}

void readRpSerial() {
  while (rpSerial.available()) {
    const char c = static_cast<char>(rpSerial.read());
    if (c == '\n' || c == '\r') {
      if (lineLength == 0) {
        continue;
      }
      lineBuffer[lineLength] = '\0';
      handleRpLine(lineBuffer);
      lineLength = 0;
    } else if (lineLength < sizeof(lineBuffer) - 1) {
      lineBuffer[lineLength++] = c;
    } else {
      lineLength = 0;
      lastRpMessage = "line overflow";
    }
  }
}

void pingRp2040() {
  const unsigned long now = millis();
  if (now - lastPingSentMs >= PingIntervalMs) {
    sendRpLine("PING");
    lastPingSentMs = now;
  }
}

void drawProgressBar(uint8_t x, uint8_t y, uint8_t width, uint8_t height, uint8_t percent) {
  display.drawRect(x, y, width, height, SSD1306_WHITE);
  const uint8_t fillWidth = ((width - 2) * min<uint8_t>(percent, 100)) / 100;
  if (fillWidth > 0) {
    display.fillRect(x + 1, y + 1, fillWidth, height - 2, SSD1306_WHITE);
  }
}

void drawLoadingScreen() {
  if (!oledReady) {
    return;
  }

  const unsigned long elapsed = millis() - bootStartedMs;
  uint8_t progress = min<uint32_t>((elapsed * 100UL) / LoadingScreenMs, 100);

  if (oledReady && progress < 25) {
    progress = 25;
  }
  if (wifiStartedMs != 0 && progress < 45) {
    progress = 45;
  }
  if (serverReady && progress < 70) {
    progress = 70;
  }
  if (rpLinked() && progress < 90) {
    progress = 90;
  }

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println(F("CYBERDECK BOOT"));
  display.println(F("----------------"));
  display.println(oledReady ? F("[OK] OLED") : F("[..] OLED"));
  display.println(wifiStartedMs != 0 ? F("[OK] WIFI START") : F("[..] WIFI START"));
  display.println(serverReady ? F("[OK] WEB SERVER") : F("[..] WEB SERVER"));
  display.println(rpLinked() ? F("[OK] RP2040 LINK") : F("[..] RP2040 LINK"));
  drawProgressBar(0, 54, ScreenWidth, 9, progress);
  display.display();
}

void drawOled() {
  if (!oledReady || millis() - lastOledDrawMs < OledIntervalMs) {
    return;
  }
  lastOledDrawMs = millis();

  if (millis() - bootStartedMs < LoadingScreenMs) {
    drawLoadingScreen();
    return;
  }

  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println(F("CYBERDECK"));
  display.println(rpLinked() ? F("RP2040: LINKED") : F("RP2040: OFFLINE"));
  display.println(WiFi.status() == WL_CONNECTED ? F("WIFI: STA") : (apStarted ? F("WIFI: AP") : F("WIFI: WAIT")));
  display.println(F("----------------"));
  display.print(F("UART D7/D8 "));
  display.println(RpBaud);
  display.println(lastRpMessage.substring(0, 20));
  display.setCursor(0, ScreenHeight - 8);
  display.print(ipAddress);
  display.display();
}

void sendStatus() {
  String json;
  json.reserve(160);
  json += F("{\"rp2040\":\"");
  json += rpLinked() ? F("linked") : F("offline");
  json += F("\",\"wifi\":\"");
  json += wifiState();
  json += F("\",\"ip\":\"");
  json += ipAddress;
  json += F("\",\"lastMessage\":\"");
  json += lastRpMessage;
  json += F("\",\"uptimeMs\":");
  json += millis();
  json += '}';
  server.sendHeader(F("Cache-Control"), F("no-store"));
  server.send(200, F("application/json"), json);
}

bool isAllowedCommand(const String& command) {
  if (command == F("HOME") || command == F("JUMP")) {
    return true;
  }

  uint8_t prefixLength = 0;
  if (command.startsWith("KEY:")) {
    prefixLength = 4;
  } else if (command.startsWith("DOWN:")) {
    prefixLength = 5;
  } else if (command.startsWith("UP:")) {
    prefixLength = 3;
  } else {
    return false;
  }

  if (command.length() <= prefixLength || command.length() > 24) {
    return false;
  }

  for (uint8_t i = prefixLength; i < command.length(); ++i) {
    const char c = command.charAt(i);
    if (!((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_')) {
      return false;
    }
  }
  return true;
}

void handleCommand() {
  if (!server.hasArg("name")) {
    server.send(400, F("text/plain"), F("missing command name"));
    return;
  }

  String command = server.arg("name");
  command.trim();
  command.toUpperCase();

  if (!isAllowedCommand(command)) {
    server.send(400, F("text/plain"), F("unknown command"));
    return;
  }

  sendRpLine(command.c_str());
  server.send(200, F("text/plain"), command);
}

void setupServer() {
  server.on("/", HTTP_GET, []() {
    server.sendHeader(F("Cache-Control"), F("no-store"));
    server.send_P(200, PSTR("text/html"), IndexHtml);
  });
  server.on("/status", HTTP_GET, sendStatus);
  server.on("/command", HTTP_ANY, handleCommand);
  server.on("/home", HTTP_ANY, []() {
    sendRpLine("HOME");
    server.send(200, F("text/plain"), F("HOME"));
  });
  server.on("/jump", HTTP_ANY, []() {
    sendRpLine("JUMP");
    server.send(200, F("text/plain"), F("JUMP"));
  });
  server.onNotFound([]() {
    server.send(404, F("text/plain"), F("not found"));
  });
  server.begin();
  serverReady = true;
}
}  // namespace

void setup() {
  bootStartedMs = millis();
  Serial.begin(115200);
  rpSerial.begin(RpBaud);

  Wire.begin(OledSdaPin, OledSclPin);
  oledReady = display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  drawLoadingScreen();

  startWifi();
  drawLoadingScreen();
  setupServer();
  drawLoadingScreen();
}

void loop() {
  maintainWifi();
  server.handleClient();
  readRpSerial();
  pingRp2040();
  drawOled();
  yield();
}
