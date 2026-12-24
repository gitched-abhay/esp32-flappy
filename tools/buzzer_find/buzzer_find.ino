// Buzzer finder: beeps on each GPIO pin one at a time and shows the pin on the OLED.
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

Adafruit_SSD1306 display(128, 64, &Wire, -1);

const int PINS[] = {0, 4, 5, 12, 13, 14, 15, 16, 17, 18, 19, 23, 26, 27, 33};
const int N = sizeof(PINS) / sizeof(PINS[0]);

void setup() {
  Serial.begin(115200);
  Wire.begin(21, 22);
  display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  display.setTextColor(SSD1306_WHITE);
}

void loop() {
  for (int i = 0; i < N; i++) {
    int p = PINS[i];
    display.clearDisplay();
    display.setTextSize(1);
    display.setCursor(10, 8);
    display.print("BUZZER TEST");
    display.setTextSize(3);
    int x = 46;
    if (p < 10) x = 68;
    display.setCursor(x, 26);
    display.print("D");
    display.print(p);
    display.display();

    Serial.print("Beeping GPIO");
    Serial.println(p);
    tone(p, 1000, 700);
    delay(1300);
    noTone(p);
    pinMode(p, INPUT);  // release the pin before the next test
    delay(200);
  }
}
