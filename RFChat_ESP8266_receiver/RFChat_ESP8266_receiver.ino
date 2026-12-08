#include <RH_ASK.h>
#include <SPI.h>
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>

// =========================================================
//  RF Chat over 433MHz with WiFi web interface (ESP8266)
//  Flash this same file to BOTH boards.
//  Just change NODE_NAME below before uploading to each one.
//
//  Join the board's WiFi hotspot (RFChat_<NODE_NAME>) and
//  browse to http://192.168.4.1 to read and send messages.
// =========================================================

// ---- CHANGE THIS PER BOARD ----
const char* NODE_NAME = "NODE-A";   // Use "NODE-B" on the second board

RH_ASK driver(2000, D6, D5, D0);    // speed, rxPin, txPin, pttPin (D0=GPIO16, NOT GPIO0 which is a boot-strap pin)

ESP8266WebServer server(80);

#define MAX_LOG 15
#define MAX_MSG_LEN 40
String msgLog[MAX_LOG];
int logCount = 0;

// Strip characters that would break the HTML page
String sanitize(String s) {
  s.replace("&", "&amp;");
  s.replace("<", "&lt;");
  s.replace(">", "&gt;");
  return s;
}

void addToLog(String from, String text) {
  for (int i = MAX_LOG - 1; i > 0; i--) msgLog[i] = msgLog[i-1];
  msgLog[0] = "[" + String(millis()/1000) + "s] <b>" + sanitize(from) + "</b>: " + sanitize(text);
  if (logCount < MAX_LOG) logCount++;
}

void sendOverRF(String text) {
  String msg = String(NODE_NAME) + ":" + text;
  driver.send((uint8_t*)msg.c_str(), msg.length());
  driver.waitPacketSent();
}

// The message list only — fetched by the page's JavaScript every 2s
void handleLog() {
  String html;
  for (int i = 0; i < logCount; i++) html += "<li>" + msgLog[i] + "</li>";
  server.send(200, "text/html", html);
}

void handleSend() {
  String msg = server.arg("msg");
  msg.trim();
  if (msg.length() > MAX_MSG_LEN) msg = msg.substring(0, MAX_MSG_LEN);
  if (msg.length() > 0) {
    sendOverRF(msg);
    addToLog("ME", msg);
  }
  server.sendHeader("Location", "/");
  server.send(303);
}

void handleRoot() {
  String html =
    "<html><head><meta charset='utf-8'>"
    "<meta name='viewport' content='width=device-width, initial-scale=1'>"
    "<title>" + String(NODE_NAME) + " RF Chat</title>"
    "<style>"
    "body{font-family:sans-serif;max-width:480px;margin:20px auto;padding:0 10px}"
    "input[type=text]{width:70%;padding:8px}"
    "button{padding:8px 16px}"
    "ul{list-style:none;padding:0}"
    "li{padding:6px 8px;border-bottom:1px solid #ddd}"
    "</style></head><body>"
    "<h2>" + String(NODE_NAME) + " &mdash; 433MHz RF Chat</h2>"
    "<form action='/send' method='get'>"
    "<input type='text' name='msg' maxlength='" + String(MAX_MSG_LEN) + "' placeholder='Type a message...' autofocus>"
    "<button type='submit'>Send</button></form>"
    "<ul id='log'></ul>"
    "<script>"
    "function upd(){fetch('/log').then(r=>r.text()).then(t=>{document.getElementById('log').innerHTML=t});}"
    "setInterval(upd,2000);upd();"
    "</script></body></html>";
  server.send(200, "text/html", html);
}

void setup() {
  Serial.begin(9600);
  delay(300);
  Serial.println();
  Serial.println("STAGE 1: serial OK");

  // WiFi must be fully up BEFORE the RF timer starts: softAP() does heavy
  // flash reads (RF calibration) that collide with the 16kHz RH_ASK interrupt.
  WiFi.persistent(false);   // never write WiFi config to flash at runtime
  WiFi.mode(WIFI_AP);
  String apName = String("RFChat_") + NODE_NAME;
  WiFi.softAP(apName.c_str());
  Serial.print("STAGE 2: AP '" + apName + "' up, IP: ");
  Serial.println(WiFi.softAPIP());   // usually 192.168.4.1

  server.on("/", handleRoot);
  server.on("/log", handleLog);
  server.on("/send", handleSend);
  server.begin();
  Serial.println("STAGE 3: web server up, starting RF");

  if (!driver.init()) Serial.println("RF init failed");
  Serial.println("STAGE 4: RF timer running");

  addToLog("SYSTEM", "Node started");
}

unsigned long lastSend = 0;

void loop() {
  server.handleClient();

  // Heartbeat every 15s so link liveness stays visible without spamming the log
  if (millis() - lastSend > 15000) {
    sendOverRF("alive");
    Serial.println("Sent heartbeat");
    lastSend = millis();
  }

  // Listen for incoming RF packets
  uint8_t buf[RH_ASK_MAX_MESSAGE_LEN];
  uint8_t buflen = sizeof(buf);
  if (driver.recv(buf, &buflen)) {
    buf[buflen] = '\0';
    String received = String((char*)buf);
    int sep = received.indexOf(':');
    if (sep > 0) {
      addToLog(received.substring(0, sep), received.substring(sep + 1));
    } else {
      addToLog("UNKNOWN", received);
    }
    Serial.println("Got: " + received);
  }
}
