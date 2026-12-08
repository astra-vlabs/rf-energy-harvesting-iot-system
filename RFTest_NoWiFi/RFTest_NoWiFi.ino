#include <RH_ASK.h>
#include <SPI.h>

// =========================================================
//  Diagnostic: RH_ASK alone, NO WiFi.
//  Prints stage markers so we can see exactly where it dies.
//  Serial monitor at 9600 baud.
// =========================================================

// pttPin moved OFF GPIO0 (a boot-strap pin) to D0 (GPIO16, safe/unused)
RH_ASK driver(2000, D6, D5, D0);   // speed, rxPin, txPin, pttPin(unused)

void setup() {
  Serial.begin(9600);
  delay(300);
  Serial.println();
  Serial.println("STAGE 1: serial OK, about to init RH_ASK");

  if (driver.init())
    Serial.println("STAGE 2: RH_ASK init OK, timer running");
  else
    Serial.println("STAGE 2: RH_ASK init FAILED");
}

unsigned long lastSend = 0;
int counter = 0;

void loop() {
  if (millis() - lastSend > 2000) {
    String msg = "TEST:" + String(counter++);
    driver.send((uint8_t*)msg.c_str(), msg.length());
    driver.waitPacketSent();
    Serial.println("STAGE 3: sent " + msg);
    lastSend = millis();
  }

  uint8_t buf[RH_ASK_MAX_MESSAGE_LEN];
  uint8_t buflen = sizeof(buf);
  if (driver.recv(buf, &buflen)) {
    buf[buflen] = '\0';
    Serial.println("STAGE 4: received " + String((char*)buf));
  }
}
