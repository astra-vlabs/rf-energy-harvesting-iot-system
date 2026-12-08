#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <WiFiUdp.h>

// =========================================================
//  WiFi Chat - TRANSMITTER (Access Point)
//  This board creates a password-protected WiFi hotspot and
//  broadcasts an automatic message every 5 seconds over UDP.
//
//  Hotspot:  RFChat_WIFI   password: rfchat2026
//  Status page:   http://192.168.4.1
//  Receiver page: http://192.168.4.2  (once receiver joins)
// =========================================================

const char* AP_SSID = "RFChat_WIFI";
const char* AP_PASS = "rfchat2026";     // WPA2 requires at least 8 characters

const int UDP_PORT = 4210;
IPAddress broadcastIP(192, 168, 4, 255);

WiFiUDP udp;
ESP8266WebServer server(80);

#define MAX_LOG 15
String msgLog[MAX_LOG];
int logCount = 0;
unsigned long msgCounter = 0;

void addToLog(String text) {
  for (int i = MAX_LOG - 1; i > 0; i--) msgLog[i] = msgLog[i-1];
  msgLog[0] = "[" + String(millis()/1000) + "s] " + text;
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
    "<title>Transmitter Status</title>"
    "<style>"
    "body{font-family:sans-serif;max-width:480px;margin:20px auto;padding:0 10px}"
    "ul{list-style:none;padding:0}"
    "li{padding:6px 8px;border-bottom:1px solid #ddd;font-family:monospace}"
    "</style></head><body>"
    "<h2>TRANSMITTER &mdash; broadcast log</h2>"
    "<p>Connected clients: <span id='cli'>?</span> &mdash; "
    "receiver page: <a href='http://192.168.4.2'>192.168.4.2</a></p>"
    "<ul id='log'></ul>"
    "<script>"
    "function upd(){fetch('/log').then(r=>r.text()).then(t=>{document.getElementById('log').innerHTML=t});"
    "fetch('/clients').then(r=>r.text()).then(t=>{document.getElementById('cli').innerHTML=t});}"
    "setInterval(upd,2000);upd();"
    "</script></body></html>";
  server.send(200, "text/html", html);
}

void handleClients() {
  server.send(200, "text/plain", String(WiFi.softAPgetStationNum()));
}

void setup() {
  Serial.begin(9600);
  delay(300);
  Serial.println();
  Serial.println("TRANSMITTER booting");

  WiFi.persistent(false);
  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASS);
  Serial.print("AP '" + String(AP_SSID) + "' up, IP: ");
  Serial.println(WiFi.softAPIP());   // 192.168.4.1

  udp.begin(UDP_PORT);

  server.on("/", handleRoot);
  server.on("/log", handleLog);
  server.on("/clients", handleClients);
  server.begin();

  addToLog("SYSTEM: transmitter started");
}

unsigned long lastSend = 0;

void loop() {
  server.handleClient();

  // Broadcast the automatic message every 5 seconds
  if (millis() - lastSend > 5000) {
    msgCounter++;
    String msg = "transmitter says hi #" + String(msgCounter);
    udp.beginPacket(broadcastIP, UDP_PORT);
    udp.write(msg.c_str());
    udp.endPacket();
    addToLog("SENT: " + msg);
    Serial.println("Sent: " + msg + " (clients: " + String(WiFi.softAPgetStationNum()) + ")");
    lastSend = millis();
  }
}
