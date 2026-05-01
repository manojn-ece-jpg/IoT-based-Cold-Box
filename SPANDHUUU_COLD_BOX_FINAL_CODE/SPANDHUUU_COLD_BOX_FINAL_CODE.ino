/* SPANDHANA Cold Box - Final Clean Code
   - OLED1: SDA=23, SCL=22  (unlock + status + intro)
   - OLED2: SDA=32, SCL=27  (temperature vs time graph)
   - DHT11: GPIO12
   - Relay: GPIO5 (LOW = ON assumed)
   - Web PIN unlock (random 4-digit PIN each reboot)
   - No QR code
   - Requires: Adafruit_SSD1306, Adafruit_GFX, DHT
*/

#include <WiFi.h>#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <DHT.h>

#define W 128
#define H 64
#define RELAY_PIN 18

// DHT setup
#define DHTTYPE DHT11
#define INNER_PIN 4
#define OUTER_PIN 2

DHT dhtInner(INNER_PIN, DHTTYPE);
DHT dhtOuter(OUTER_PIN, DHTTYPE);

const char* ssid = "Unknown";
const char* password = "kavyaadur";

WebServer server(80);

// OLED I2C buses
TwoWire I2Cone = TwoWire(0);
TwoWire I2Ctwo = TwoWire(1);

Adafruit_SSD1306 oled1(W, H, &I2Cone, -1);
Adafruit_SSD1306 oled2(W, H, &I2Ctwo, -1);

bool relayState = false;

// ---------- OLED ----------
void showRelay(String msg) {
  oled1.clearDisplay();
  oled1.setCursor(0, 0);
  oled1.setTextSize(2);
  oled1.setTextColor(WHITE);
  oled1.println(msg);

  // Show temperatures also
  float t1 = dhtInner.readTemperature();
  float t2 = dhtOuter.readTemperature();

  oled1.setTextSize(1);
  oled1.setCursor(0, 40);
  oled1.print("In:");
  oled1.print(t1);
  oled1.print("C ");

  oled1.print("Out:");
  oled1.print(t2);
  oled1.print("C");

  oled1.display();
}

void showIP(String ip) {
  oled2.clearDisplay();
  oled2.setCursor(0, 0);
  oled2.setTextSize(1);
  oled2.setTextColor(WHITE);
  oled2.println("IP:");

  oled2.setTextSize(2);
  oled2.println(ip);

  float t1 = dhtInner.readTemperature();
  float t2 = dhtOuter.readTemperature();

  oled2.setTextSize(1);
  oled2.println("----------------");
  oled2.print("In: ");
  oled2.print(t1);
  oled2.println(" C");

  oled2.print("Out: ");
  oled2.print(t2);
  oled2.println(" C");

  oled2.display();
}

// ---------- WEB ----------
String webPage() {
  float t1 = dhtInner.readTemperature();
  float t2 = dhtOuter.readTemperature();

  String html = "<html><body style='text-align:center;font-size:25px'>";
  html += "<h2>ESP32 Smart Control</h2>";

  html += "<p>Relay: ";
  html += (relayState ? "ON" : "OFF");
  html += "</p>";

  html += "<p>Inner Temp: " + String(t1) + " C</p>";
  html += "<p>Outer Temp: " + String(t2) + " C</p>";

  html += "<a href='/on'><button style='font-size:25px;background:green;'>ON</button></a>";
  html += "<a href='/off'><button style='font-size:25px;background:red;'>OFF</button></a>";

  html += "</body></html>";
  return html;
}

// ---------- HANDLERS ----------
void handleRoot() {
  server.send(200, "text/html", webPage());
}

void handleOn() {
  relayState = true;
  digitalWrite(RELAY_PIN, LOW);
  showRelay("RELAY ON");
  server.sendHeader("Location", "/");
  server.send(302, "text/plain", "");
}

void handleOff() {
  relayState = false;
  digitalWrite(RELAY_PIN, HIGH);
  showRelay("RELAY OFF");
  server.sendHeader("Location", "/");
  server.send(302, "text/plain", "");
}

// ---------- SETUP ----------
void setup() {
  Serial.begin(115200);

  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, HIGH);

  dhtInner.begin();
  dhtOuter.begin();

  I2Cone.begin(21, 22);
  I2Ctwo.begin(32, 33);

  oled1.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  oled2.begin(SSD1306_SWITCHCAPVCC, 0x3C);

  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  String ip = WiFi.localIP().toString();
  Serial.println("IP: " + ip);

  showIP(ip);
  showRelay("RELAY OFF");

  server.on("/", handleRoot);
  server.on("/on", handleOn);
  server.on("/off", handleOff);

  server.begin();
}

// ---------- LOOP ----------
void loop() {
  server.handleClient();
}
#include <WebServer.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "DHT.h"

// ---------- USER CONFIG ----------
const char* MY_STA_SSID = "ECE_3";   // fill if you want STA mode
const char* MY_STA_PASS = "ECE@159.com";
const char* AP_SSID = "SPANDHANA_BOX";
const char* AP_PASS = "12345678";
const unsigned long STA_TIMEOUT_MS = 8000UL;

// Pins & hardware
#define DHTPIN 4
#define DHTTYPE DHT11
#define RELAY_PIN 19

// I2C pins (final)
#define SDA1 23
#define SCL1 22
#define SDA2 32
#define SCL2 27

// OLED defs
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_ADDR 0x3C

// TwoWire instances
TwoWire I2Cone = TwoWire(0);
TwoWire I2Ctwo = TwoWire(1);

Adafruit_SSD1306 oled1(SCREEN_WIDTH, SCREEN_HEIGHT, &I2Cone, -1);
Adafruit_SSD1306 oled2(SCREEN_WIDTH, SCREEN_HEIGHT, &I2Ctwo, -1);

DHT dht(DHTPIN, DHTTYPE);
WebServer server(80);

// Sampling & history
const unsigned long SAMPLE_INTERVAL_MS = 1000UL;
const int HISTORY_SIZE = 600;
const int GRAPH_POINTS = 120;
float tempHistory[HISTORY_SIZE];
unsigned long timeHistory[HISTORY_SIZE];
int histIndex = 0, histCount = 0;
unsigned long lastSample = 0;
float currentTemp = NAN;

// Control
enum Mode_t { AUTO, MANUAL };
Mode_t currentMode = AUTO;
bool peltierState = false;
const int RELAY_ON_LEVEL = LOW;
const int RELAY_OFF_LEVEL = HIGH;

// Hysteresis thresholds
float TH_ON = 12.0;
float TH_OFF = 8.0;

// Door detection
const float DOOR_DELTA = 2.0;
const unsigned long DOOR_WINDOW_S = 5UL;

// Network state
bool staConnected = false;
bool apStarted = false;

// PIN & session
String systemPIN = "";
String sessionToken = "";

// ---------- Forward declarations ----------
void addSample(float t, unsigned long ts);
float computePrediction();
float getTempSecondsAgo(unsigned long now_ms, unsigned long secAgo);
bool detectDoorOpen(unsigned long now_ms);
void oled1_introNoButterfly();
void oled1_showPIN(const String &pin);
void oled1_showProcedure(const char* line1, const char* line2);
void oled1_showStatus(float temp, float pred, bool doorOpen, bool showButterfly);
void oled2_drawGraph();
String webpageLogin();
String webpageDashboard();
String genRandomPIN();
String genSessionToken();
bool isRequestAuthenticated();
void handleRoot();
void handleLogin();
void handleHome();
void handleData();
void handleSetMode();
void handleManual();
void handleSetThreshold();

// ---------- Implementations ----------
void addSample(float t, unsigned long ts) {
  tempHistory[histIndex] = t;
  timeHistory[histIndex] = ts;
  histIndex = (histIndex + 1) % HISTORY_SIZE;
  if (histCount < HISTORY_SIZE) histCount++;
}

float getTempSecondsAgo(unsigned long now_ms, unsigned long secAgo) {
  if (histCount == 0) return NAN;
  unsigned long target = now_ms - secAgo * 1000UL;
  int idx = -1;
  for (int i=0;i<histCount;i++){
    int pos = (histIndex - 1 - i + HISTORY_SIZE) % HISTORY_SIZE;
    if (timeHistory[pos] <= target) { idx = pos; break; }
  }
  if (idx == -1) {
    int oldest = (histIndex - histCount + HISTORY_SIZE) % HISTORY_SIZE;
    return tempHistory[oldest];
  }
  return tempHistory[idx];
}

float computePrediction() {
  int found = 0; float sum = 0;
  for (int i = 1; i <= HISTORY_SIZE && found < 3; ++i) {
    int pos = (histIndex - i + HISTORY_SIZE) % HISTORY_SIZE;
    if (histCount >= i && !isnan(tempHistory[pos])) { sum += tempHistory[pos]; found++; }
  }
  if (found == 0) return NAN;
  return sum / found;
}

bool detectDoorOpen(unsigned long now_ms) {
  if (histCount < 2) return false;
  float t_then = getTempSecondsAgo(now_ms, DOOR_WINDOW_S);
  if (isnan(t_then) || isnan(currentTemp)) return false;
  return ((currentTemp - t_then) > DOOR_DELTA);
}

// ---------- OLED helpers ----------
void oled1_introNoButterfly() {
  oled1.clearDisplay();
  oled1.setTextColor(SSD1306_WHITE);
  String name = "SPANDHANA";
  for (int x = -40; x <= 10; x += 6) {
    oled1.clearDisplay();
    oled1.setTextSize(2);
    oled1.setCursor(x, 10);
    oled1.print(name);
    oled1.display();
    delay(80);
  }
  delay(200);
  oled1.clearDisplay();
  oled1.setTextSize(1);
  oled1.setCursor(0,6);
  oled1.print("SPANDHANA - Cold Box");
  oled1.drawLine(0,16,127,16,SSD1306_WHITE);
  oled1.setCursor(0,22);
  oled1.print("Unlock: Enter PIN on Webpage");
  oled1.display();
}

void oled1_showPIN(const String &pin) {
  oled1.clearDisplay();
  oled1.setTextSize(2);
  oled1.setCursor(0,0);
  oled1.print("SPANDHANA");
  oled1.setTextSize(1);
  oled1.setCursor(0, 24);
  oled1.print("ACCESS KEY (enter on web):");
  oled1.setTextSize(2);
  oled1.setCursor(18,40);
  oled1.print(pin);
  oled1.display();
}

// two-line procedure / status messages (missing earlier)
void oled1_showProcedure(const char* line1, const char* line2) {
  oled1.clearDisplay();
  oled1.setTextSize(1);
  oled1.setTextColor(SSD1306_WHITE);
  oled1.setCursor(0, 10);
  oled1.print(line1);
  oled1.setCursor(0, 30);
  oled1.print(line2);
  oled1.display();
}

void oled1_showStatus(float temp, float pred, bool doorOpen, bool showButterfly) {
  oled1.clearDisplay();
  oled1.setTextSize(1);
  oled1.setCursor(0,0); oled1.print("SPANDHANA - Cold Box");
  oled1.drawLine(0,10,127,10,SSD1306_WHITE);
  oled1.setTextSize(2);
  oled1.setCursor(0,14);
  if (!isnan(temp)) oled1.printf("T: %.1fC", temp); else oled1.print("T: --.-C");
  oled1.setTextSize(1);
  oled1.setCursor(0,42); oled1.print("Pred: ");
  if (!isnan(pred)) oled1.printf("%.1fC", pred); else oled1.print("--.-C");
  oled1.setCursor(80,42); oled1.print("Door:");
  oled1.setCursor(110,42); oled1.print(doorOpen ? "OPEN" : "CLOSE");
  if (showButterfly) {
    // tiny decorative butterfly at top-right
    int cx = 100, cy = 6;
    oled1.fillCircle(cx, cy, 3, SSD1306_WHITE);
    oled1.drawTriangle(cx+2, cy-1, cx+8, cy-4, cx+8, cy+3, SSD1306_WHITE);
    oled1.drawLine(cx, cy, cx+12, cy+6, SSD1306_WHITE);
  }
  oled1.display();
}

void oled2_drawGraph() {
  oled2.clearDisplay();
  oled2.drawRect(0,0,127,63,SSD1306_WHITE);
  if (histCount == 0) {
    oled2.setTextSize(1);
    oled2.setCursor(36,28); oled2.print("No Data");
    oled2.display();
    return;
  }
  int left = 28, top = 8, right = 124, bottom = 54;
  int width = right - left;
  int points = min(histCount, width);
  float minT = 1e6, maxT = -1e6;
  for (int i = histCount - points; i < histCount; ++i) {
    int pos = (histIndex - histCount + i + HISTORY_SIZE) % HISTORY_SIZE;
    float v = tempHistory[pos];
    if (!isnan(v)) { if (v < minT) minT = v; if (v > maxT) maxT = v; }
  }
  if (minT > maxT) { oled2.display(); return; }
  float pad = 0.4; minT -= pad; maxT += pad; if (fabs(maxT - minT) < 0.5) maxT = minT + 0.5;
  for (int i=0;i<=4;i++){
    float yval = minT + (maxT - minT) * (4 - i) / 4.0;
    int y = top + (bottom - top) * i / 4;
    char buf[8]; dtostrf(yval,4,1,buf);
    oled2.setTextSize(1);
    oled2.setCursor(0, y - 4);
    oled2.print(buf);
    oled2.drawFastHLine(left - 2, y, 2, SSD1306_WHITE);
  }
  int idxStart = histCount - points;
  int x = left;
  int prevX = -1, prevY = -1;
  for (int i=0;i<points;i++){
    int pos = (histIndex - histCount + idxStart + i + HISTORY_SIZE) % HISTORY_SIZE;
    float v = tempHistory[pos];
    if (isnan(v)) { x++; continue; }
    float frac = (v - minT) / (maxT - minT);
    int ypix = top + (int)((1.0 - frac) * (bottom - top));
    oled2.drawPixel(x, ypix, SSD1306_WHITE);
    if (prevX >= 0) oled2.drawLine(prevX, prevY, x, ypix, SSD1306_WHITE);
    prevX = x; prevY = ypix; x++;
  }
  oled2.setTextSize(1);
  oled2.setCursor(left, bottom + 1); oled2.print("Time(s)");
  if (!isnan(currentTemp)) { oled2.setCursor(78, bottom + 1); char tbuf[10]; dtostrf(currentTemp,5,1,tbuf); oled2.print("Now:"); oled2.print(tbuf); oled2.print("C"); }
  oled2.display();
}

// ---------- Web pages ----------
String webpageLogin() {
  return R"rawliteral(
<!DOCTYPE html><html><head><meta name="viewport" content="width=device-width,initial-scale=1">
<title>SPANDHANA Login</title>
<style>body{font-family:Arial;text-align:center;padding:14px;} input{font-size:20px;padding:8px;width:150px;} button{padding:10px 20px;font-size:18px;}</style>
</head><body>
<h2>SPANDHANA Cold Box</h2>
<p>Enter the 4-digit PIN shown on the device OLED</p>
<form method="POST" action="/login">
<input type="number" name="pin" maxlength="4" required>
<br><br>
<button>Unlock</button>
</form>
</body></html>
)rawliteral";
}

String webpageDashboard() {
  return R"rawliteral(
<!DOCTYPE html><html><head><meta name="viewport" content="width=device-width,initial-scale=1">
<title>SPANDHANA Dashboard</title>
<script src="https://cdn.jsdelivr.net/npm/chart.js"></script>
<style>body{margin:0;font-family:Arial;background:linear-gradient(135deg,#ff7b00,#ffb347);color:#000}
.container{width:360px;margin:12px auto;background:rgba(255,255,255,0.95);padding:12px;border-radius:10px}
h2{color:#d35400;text-align:center} .btn{padding:8px 10px;border-radius:8px;border:none;margin:4px;font-weight:bold}
.btn-on{background:#43a047;color:#fff} .btn-off{background:#e53935;color:#fff}
.row{display:flex;justify-content:space-between;align-items:center;margin-top:8px} input[type=number]{width:100px;padding:6px;border-radius:6px;border:1px solid #ccc}
</style></head><body>
<div class="container">
<h2 id="title">SPANDHANA</h2>
<div id="temp" style="font-size:28px;text-align:center">--.- °C</div>
<div style="text-align:center">Pred: <span id="pred">--.-</span> °C</div>
<canvas id="chart" width="320" height="140"></canvas>
<div class="row">
  <div><div>Hysteresis ON</div><input id="th_on" type="number" step="0.1" value="12.0"></div>
  <div><div>Hysteresis OFF</div><input id="th_off" type="number" step="0.1" value="8.0"></div>
  <div><button onclick="updateThresholds()">Set</button></div>
</div>
<div style="text-align:center;margin-top:8px">
  <button class="btn btn-on" onclick="manual('on')">Manual ON</button>
  <button class="btn btn-off" onclick="manual('off')">Manual OFF</button>
</div>
<div style="text-align:center;margin-top:6px">
  <button class="btn" onclick="setMode('auto')">AUTO</button>
  <button class="btn" onclick="setMode('manual')">MANUAL</button>
</div>
<div style="text-align:center;margin-top:8px">Door: <span id="door">--</span></div>
</div>

<script>
// typing animation
let titleEl = document.getElementById('title');
let txt = 'SPANDHANA';
let idx=0;
function typeTitle(){ if(idx<txt.length){ titleEl.innerText = txt.substring(0, idx+1); idx++; setTimeout(typeTitle,80);} }
typeTitle();

let ctx = document.getElementById('chart').getContext('2d');
let chart = new Chart(ctx,{type:'line',data:{labels:Array(60).fill(''),datasets:[{label:'Temp (°C)',data:Array(60).fill(null),borderColor:'rgb(255,99,71)',tension:0.2,pointRadius:0}]},options:{animation:false,scales:{x:{display:false}}}});

async function update(){
  try {
    let r = await fetch('/data'); let d = await r.json();
    document.getElementById('temp').innerText = d.temp===null? '--.- °C' : d.temp.toFixed(1) + ' °C';
    document.getElementById('pred').innerText = d.pred===null? '--.-' : d.pred.toFixed(1);
    document.getElementById('door').innerText = d.door? 'OPEN' : 'CLOSED';
    let arr = d.history || []; if (arr.length < 60) arr = Array(60-arr.length).fill(null).concat(arr);
    chart.data.datasets[0].data = arr.slice(-60);
    chart.update();
  } catch(e) { console.log(e); }
}
setInterval(update,1000); update();
function updateThresholds(){ let on = document.getElementById('th_on').value; let off = document.getElementById('th_off').value; fetch('/setThreshold?on='+on+'&off='+off).then(()=>alert('Updated')); }
function setMode(m){ fetch('/set?mode='+m); }
function manual(d){ fetch('/manual?do='+d); }
</script></body></html>
)rawliteral";
}

// ---------- Session & PIN helpers ----------
String genRandomPIN() {
  String s = "";
  for (int i=0;i<4;i++) s += String(random(0,10));
  return s;
}
String genSessionToken() {
  const char *chars = "0123456789abcdef";
  String t = "";
  for (int i=0;i<16;i++) t += chars[random(0,16)];
  return t;
}
bool isRequestAuthenticated() {
  if (sessionToken.length() == 0) return false;
  String cookie = server.header("Cookie");
  if (cookie.length() == 0) return false;
  int idx = cookie.indexOf("session=");
  if (idx == -1) return false;
  String val = cookie.substring(idx + 8);
  int semi = val.indexOf(';');
  if (semi != -1) val = val.substring(0, semi);
  return (val == sessionToken);
}

// ---------- Web handlers ----------
void handleRoot() {
  if (!isRequestAuthenticated()) server.send(200, "text/html", webpageLogin());
  else server.sendHeader("Location", "/home"), server.send(302, "text/plain", "");
}

void handleLogin() {
  if (!server.hasArg("pin")) { server.send(400, "text/plain", "PIN missing"); return; }
  String pin = server.arg("pin");
  if (pin == systemPIN) {
    sessionToken = genSessionToken();
    server.sendHeader("Set-Cookie", "session=" + sessionToken + "; Path=/");
    server.sendHeader("Location", "/home");
    server.send(302, "text/plain", "");
  } else {
    server.send(200, "text/html", "<h3>Wrong PIN</h3><a href='/'>Try again</a>");
  }
}

void handleHome() {
  if (!isRequestAuthenticated()) { server.sendHeader("Location", "/"); server.send(302, "text/plain", ""); return; }
  server.send(200, "text/html", webpageDashboard());
}

void handleData() {
  String json = "{";
  if (isnan(currentTemp)) json += "\"temp\":null,"; else json += "\"temp\":" + String(currentTemp,1) + ",";
  float pred = computePrediction();
  if (isnan(pred)) json += "\"pred\":null,"; else json += "\"pred\":" + String(pred,1) + ",";
  bool door = detectDoorOpen(millis());
  json += "\"door\":" + String(door ? "true":"false") + ",";
  json += "\"history\":[";
  int toSend = min(histCount, GRAPH_POINTS);
  for (int i = toSend; i > 0; --i) {
    int pos = (histIndex - i + HISTORY_SIZE) % HISTORY_SIZE;
    if (!isnan(tempHistory[pos])) json += String(tempHistory[pos],2); else json += "null";
    if (i>1) json += ",";
  }
  json += "]}";
  server.send(200, "application/json", json);
}

void handleSetMode() {
  if (server.hasArg("mode")) currentMode = (server.arg("mode") == "auto") ? AUTO : MANUAL;
  server.sendHeader("Location", "/"); server.send(302, "text/plain", "");
}

void handleManual() {
  if (server.hasArg("do") && currentMode == MANUAL) {
    String d = server.arg("do");
    if (d == "on") peltierState = true;
    else if (d == "off") peltierState = false;
  }
  server.sendHeader("Location", "/"); server.send(302, "text/plain", "");
}

void handleSetThreshold() {
  if (server.hasArg("on")) TH_ON = server.arg("on").toFloat();
  if (server.hasArg("off")) TH_OFF = server.arg("off").toFloat();
  server.send(200, "text/plain", "OK");
}

// ---------- setup & loop ----------
void setup() {
  Serial.begin(115200);
  delay(50);
  randomSeed(analogRead(0));

  // init I2C busses
  I2Cone.begin(SDA1, SCL1, 400000);
  I2Ctwo.begin(SDA2, SCL2, 400000);

  if (!oled1.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) { Serial.println("OLED1 init failed"); while (true); }
  if (!oled2.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) { Serial.println("OLED2 init failed"); while (true); }
  oled1.clearDisplay(); oled1.display();
  oled2.clearDisplay(); oled2.display();

  // prepare PIN & session
  systemPIN = genRandomPIN();
  sessionToken = "";

  // show intro (no butterfly) then PIN
  oled1_introNoButterfly();
  delay(300);
  oled1_showPIN(systemPIN);

  // init sensor & relay
  dht.begin();
  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, RELAY_OFF_LEVEL);

  // web handlers
  server.on("/", handleRoot);
  server.on("/login", HTTP_POST, handleLogin);
  server.on("/home", handleHome);
  server.on("/data", handleData);
  server.on("/set", handleSetMode);
  server.on("/manual", handleManual);
  server.on("/setThreshold", handleSetThreshold);

  // try STA connect if configured
  if (strlen(MY_STA_SSID) > 0) {
    oled1_showProcedure("Checking WiFi...", MY_STA_SSID);
    WiFi.mode(WIFI_STA);
    WiFi.begin(MY_STA_SSID, MY_STA_PASS);
    unsigned long start = millis();
    while (millis() - start < STA_TIMEOUT_MS) {
      if (WiFi.status() == WL_CONNECTED) break;
      delay(200);
    }
    if (WiFi.status() == WL_CONNECTED) {
      staConnected = true;
      server.begin();
      IPAddress ip = WiFi.localIP();
      oled1_showProcedure("WiFi Connected", ip.toString().c_str());
      delay(800);
      Serial.print("STA IP: "); Serial.println(ip);
    } else {
      Serial.println("STA failed/timed out");
    }
  }

  // fallback AP
  if (!staConnected) {
    oled1_showProcedure("Starting AP mode", AP_SSID);
    WiFi.mode(WIFI_AP);
    WiFi.softAP(AP_SSID, AP_PASS);
    IPAddress apIP = WiFi.softAPIP();
    server.begin();
    apStarted = true;
    Serial.print("AP IP: "); Serial.println(apIP);
    delay(800);
    oled1_showPIN(systemPIN);
  }

  oled1_showProcedure("System Ready", staConnected ? "Mode: ONLINE" : "Mode: OFFLINE");
  delay(600);
}

void loop() {
  server.handleClient();

  unsigned long now = millis();
  if (now - lastSample >= SAMPLE_INTERVAL_MS) {
    lastSample = now;
    float t = dht.readTemperature();
    if (!isnan(t)) {
      currentTemp = t;
      addSample(t, now / 1000UL);
    } else {
      Serial.println("DHT read failed");
    }

    // Auto control
    if (currentMode == AUTO) {
      if (!isnan(currentTemp)) {
        if (currentTemp > TH_ON) peltierState = true;
        else if (currentTemp < TH_OFF) peltierState = false;
      }
    }

    // apply relay
    digitalWrite(RELAY_PIN, peltierState ? RELAY_ON_LEVEL : RELAY_OFF_LEVEL);

    float pred = computePrediction();
    bool door = detectDoorOpen(now);

    // choose OLED1 screen: if authenticated or client connected show status+butterfly else show PIN
    if (isRequestAuthenticated() || staConnected || WiFi.softAPgetStationNum() > 0) {
      oled1_showStatus(currentTemp, pred, door, true);
    } else {
      oled1_showPIN(systemPIN);
    }

    // update graph OLED2
    oled2_drawGraph();
  }
}