#include <Wire.h>

static void scanBus(int sda, int scl) {
  Wire.end();
  Wire.begin(sda, scl);
  Wire.setTimeOut(50);
  for (int a = 8; a < 127; a++) {
    Wire.beginTransmission(a);
    if (Wire.endTransmission() == 0) {
      Serial.printf("I2C sda=%d scl=%d device 0x%02X\n", sda, scl, a);
    }
  }
  Wire.end();
}

void setup() {
  Serial.begin(115200);
  delay(1500);
  Serial.println("PROBE_START");

  // Button pins on ESP32 dev boards: weak pull-up, a pressed button pulls LOW.
  int pins[] = {0, 4, 5, 12, 13, 14, 15, 16, 17, 18, 19, 21, 22, 23, 25, 26, 27, 32, 33};
  for (int p : pins) pinMode(p, INPUT_PULLUP);
  delay(100);
  for (int p : pins) {
    if (digitalRead(p) == 0) Serial.printf("LOW pin %d\n", p);
  }

  // Common I2C pin pairs found on ESP32 boards and display modules.
  int pairs[][2] = {{21, 22}, {22, 21}, {25, 26}, {26, 25}, {4, 5}, {5, 4},
                    {18, 19}, {19, 18}, {32, 33}, {33, 32}, {16, 17}, {17, 16},
                    {13, 14}, {14, 13}, {12, 14}, {15, 2}, {23, 22}};
  for (auto &pr : pairs) scanBus(pr[0], pr[1]);

  Serial.println("PROBE_END");
}

void loop() {}
