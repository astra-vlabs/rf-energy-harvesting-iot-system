#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <WiFiUdp.h>

// =========================================================
//  WiFi Chat - RECEIVER (Station)
//  Joins the transmitter's password-protected hotspot and
//  listens for its UDP broadcast messages, showing them as
//  a live system log on a web page.
//
//  Join hotspot RFChat_WIFI (password rfchat2026) with your
//  phone/laptop too, then browse:  http://192.168.4.2
// =========================================================

const char* AP_SSID = "RFChat_WIFI";
const char* AP_PASS = "rfchat2026";

const int UDP_PORT = 4210;

// Signal LED: ON while messages keep arriving, OFF after LED_HOLD_MS
// with no signal. Wiring: D2 -> resistor (220R..1k) -> LED long leg,
// LED short leg -> GND.
const int LED_PIN = D2;                     // GPIO4
const unsigned long LED_HOLD_MS = 20000;    // how long LED stays on after last message

// Fixed address so the log page is always at http://192.168.4.2
IPAddress staticIP(192, 168, 4, 2);
IPAddress gateway(192, 168, 4, 1);
IPAddress subnet(255, 255, 255, 0);

WiFiUDP udp;
ESP8266WebServer server(80);

#define MAX_LOG 20
String msgLog[MAX_LOG];
int logCount = 0;

String sanitize(String s) {
  s.replace("&", "&amp;");
  s.replace("<", "&lt;");
  s.replace(">", "&gt;");
  return s;
}

void addToLog(String text) {
  for (int i = MAX_LOG - 1; i > 0; i--) msgLog[i] = msgLog[i-1];
  msgLog[0] = "[" + String(millis()/1000) + "s] " + sanitize(text);
  if (logCount < MAX_LOG) logCount++;
}

void handleLog() {
  String html;
  for (int i = 0; i < logCount; i++) html += "<li>" + msgLog[i] + "</li>";
  server.send(200, "text/html", html);
}

void handleRoot() {
  String html =
    "<html><head><meta charset='utf-8'>"
    "<meta name='viewport' content='width=device-width, initial-scale=1'>"
    "<title>Receiver Log</title>"
    "<style>"
    "body{font-family:sans-serif;max-width:480px;margin:20px auto;padding:0 10px}"
    "ul{list-style:none;padding:0}"
    "li{padding:6px 8px;border-bottom:1px solid #ddd;font-family:monospace}"
    "</style></head><body>"
    "<h2>RECEIVER &mdash; system log</h2>"
    "<p>Listening for transmitter broadcasts on WiFi (signal: <span id='rssi'>?</span> dBm)</p>"
    "<ul id='log'></ul>"
    "<script>"
    "function upd(){fetch('/log').then(r=>r.text()).then(t=>{document.getElementById('log').innerHTML=t});"
    "fetch('/rssi').then(r=>r.text()).then(t=>{document.getElementById('rssi').innerHTML=t});}"
    "setInterval(upd,2000);upd();"
    "</script></body></html>";
  server.send(200, "text/html", html);
}

void handleRssi() {
  server.send(200, "text/plain", String(WiFi.RSSI()));
}

void setup() {
  Serial.begin(9600);
  delay(300);
  Serial.println();
  Serial.println("RECEIVER booting");

  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);   // LED off until a signal is received

  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.config(staticIP, gateway, subnet);
  WiFi.begin(AP_SSID, AP_PASS);

  Serial.print("Joining '" + String(AP_SSID) + "'");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();
  Serial.print("Connected, IP: ");
  Serial.println(WiFi.localIP());   // 192.168.4.2

  udp.begin(UDP_PORT);

  server.on("/", handleRoot);
  server.on("/log", handleLog);
  server.on("/rssi", handleRssi);
  server.begin();

  addToLog("SYSTEM: receiver started, connected to " + String(AP_SSID));
}

unsigned long lastMsgTime = 0;

void loop() {
  server.handleClient();

  // Receive UDP broadcasts from the transmitter
  int packetSize = udp.parsePacket();
  if (packetSize > 0) {
    char buf[128];
    int len = udp.read(buf, sizeof(buf) - 1);
    if (len > 0) {
      buf[len] = '\0';
      addToLog(String(buf));
      Serial.println("Got: " + String(buf));
      lastMsgTime = millis();
      digitalWrite(LED_PIN, HIGH);   // signal present
    }
  }

  // LED off once no signal has arrived for LED_HOLD_MS
  if (lastMsgTime != 0 && millis() - lastMsgTime > LED_HOLD_MS) {
    digitalWrite(LED_PIN, LOW);
  }

  // If the hotspot goes away, keep the log honest
  static unsigned long lastCheck = 0;
  if (millis() - lastCheck > 5000) {
    if (WiFi.status() != WL_CONNECTED) {
      addToLog("SYSTEM: WiFi lost, reconnecting...");
      Serial.println("WiFi lost, reconnecting...");
    }
    lastCheck = millis();
  }
}
