// Flappy-style game for ESP32 + SSD1306 128x64 OLED + joystick + buttons.
// OLED: SDA = GPIO21, SCL = GPIO22, address 0x3C
// Joystick HW-504: up/down output (VRy) -> GPIO34, VCC -> 3V3, GND -> GND.
// (The left/right output VRx is on GPIO35 and is not used by the game.)
// Push stick up to go up, push stick down to go down.
// Rest value is about 1860. Up reads about 0, down reads about 4095.
// If up/down are swapped, change JOY_UP_HIGH.
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_W 128
#define SCREEN_H 64

#define BIRD_X 20
#define BIRD_W 8
#define BIRD_H 7
#define JOY_PIN 34
#define JOY_THRESHOLD 800
#define JOY_STEP 2.2f
#define GRAVITY 0.12f
#define MAX_FALL_VY 2.0f
#define JOY_UP_HIGH false  // false: smaller analog value = stick up
#define PIPE_W 10
#define PIPE_GAP 26
#define PIPE_SPEED 1.2f
#define GROUND_Y 60

// Buzzer: + to GPIO33, - to GND.
#define BUZZER_PIN 33

// Candidate button pins (21, 22 = OLED, 33 = buzzer, 34, 35 = joystick).
const int CAND_PINS[] = {0, 2, 4, 5, 12, 13, 14, 15, 16, 17, 18, 19, 23, 25, 26, 27};
const int CAND_N = sizeof(CAND_PINS) / sizeof(CAND_PINS[0]);
bool candReady[CAND_N];
uint32_t prevMask = 0;

Adafruit_SSD1306 display(SCREEN_W, SCREEN_H, &Wire, -1);

struct Pipe { float x; int gapY; };
const int PIPE_COUNT = 3;
Pipe pipes[PIPE_COUNT];

enum State { START, PLAYING, OVER };
State state = START;

float birdY = 26.0f;
float birdVy = 0.0f;
int score = 0;
int highScore = 0;
uint32_t lastFrame = 0;
int joyCenter = 2048;
int lastDir = 0;

uint32_t readButtons() {
  uint32_t m = 0;
  for (int i = 0; i < CAND_N; i++) {
    if (candReady[i] && digitalRead(CAND_PINS[i]) == LOW) m |= (1UL << i);
  }
  return m;
}

// Returns -1 for stick up, +1 for stick down, 0 for center.
int joyDir() {
  int v = analogRead(JOY_PIN);
  if (v > joyCenter + JOY_THRESHOLD) return JOY_UP_HIGH ? -1 : 1;
  if (v < joyCenter - JOY_THRESHOLD) return JOY_UP_HIGH ? 1 : -1;
  return 0;
}

int randomGap() {
  // Gap top can be between 6 and 24, so every pipe gets a different height.
  return 6 + random(0, 19);
}

void beep(unsigned int freq, unsigned int ms) {
  tone(BUZZER_PIN, freq, ms);
  delay(ms);
  noTone(BUZZER_PIN);
}

void gameOverTone() {
  beep(1500, 160);
  beep(1100, 160);
  beep(700, 450);
}

void resetGame() {
  birdY = 26.0f;
  birdVy = 0.0f;
  score = 0;
  for (int i = 0; i < PIPE_COUNT; i++) {
    pipes[i].x = SCREEN_W + 20 + i * 54;
    pipes[i].gapY = randomGap();
  }
  state = PLAYING;
  Serial.println("Game started");
}

void setup() {
  Serial.begin(115200);
  Wire.begin(21, 22);
  for (int i = 0; i < CAND_N; i++) pinMode(CAND_PINS[i], INPUT_PULLUP);
  delay(50);
  Serial.print("Button pins ready:");
  for (int i = 0; i < CAND_N; i++) {
    candReady[i] = (digitalRead(CAND_PINS[i]) == HIGH);
    if (candReady[i]) {
      Serial.print(' ');
      Serial.print(CAND_PINS[i]);
    }
  }
  Serial.println();

  pinMode(JOY_PIN, INPUT);
  long sum = 0;
  for (int i = 0; i < 20; i++) {
    sum += analogRead(JOY_PIN);
    delay(5);
  }
  joyCenter = (int)(sum / 20);
  Serial.print("Joystick center: ");
  Serial.println(joyCenter);

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED not found");
    while (true) delay(100);
  }
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  randomSeed(esp_random());
  drawStart();
  Serial.println("Ready");
}

void drawStart() {
  display.clearDisplay();
  display.setTextSize(2);
  display.setCursor(16, 12);
  display.print("FLAPPY");
  display.setTextSize(1);
  display.setCursor(10, 38);
  display.print("MOVE STICK UP / DOWN");
  display.setCursor(28, 52);
  display.print("PUSH TO START");
  display.display();
}

void drawGame() {
  display.clearDisplay();
  for (int i = 0; i < PIPE_COUNT; i++) {
    int x = (int)pipes[i].x;
    if (x > SCREEN_W || x + PIPE_W < 0) continue;
    display.fillRect(x, 0, PIPE_W, pipes[i].gapY, SSD1306_WHITE);
    display.fillRect(x, pipes[i].gapY + PIPE_GAP, PIPE_W, GROUND_Y - pipes[i].gapY - PIPE_GAP, SSD1306_WHITE);
  }
  display.drawFastHLine(0, GROUND_Y, SCREEN_W, SSD1306_WHITE);
  int by = (int)birdY;
  display.fillRect(BIRD_X, by, BIRD_W, BIRD_H, SSD1306_WHITE);
  display.drawPixel(BIRD_X + 5, by + 2, SSD1306_BLACK);
  display.setTextSize(1);
  display.setCursor(SCREEN_W - 6 * (String(score).length() + 1), 2);
  display.print(score);
  display.display();
}

void drawOver() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(16, 10);
  display.print("GAME OVER");
  display.setTextSize(2);
  display.setCursor(34, 24);
  display.print(score);
  display.setTextSize(1);
  display.setCursor(22, 46);
  display.print("PRESS TO RETRY");
  display.display();
}

bool hitsPipe(int bx, int by, int px, int gy) {
  if (bx + BIRD_W <= px || bx >= px + PIPE_W) return false;
  if (by <= gy) return true;
  if (by + BIRD_H >= gy + PIPE_GAP) return true;
  return false;
}

void tick() {
  uint32_t mask = readButtons();
  uint32_t newPress = mask & ~prevMask;
  prevMask = mask;
  if (newPress) {
    for (int i = 0; i < CAND_N; i++) {
      if (newPress & (1UL << i)) {
        Serial.print("Button pressed on GPIO");
        Serial.println(CAND_PINS[i]);
      }
    }
  }

  int dir = joyDir();
  if (dir != lastDir) {
    lastDir = dir;
    Serial.print("JOY ");
    if (dir < 0) Serial.print("UP");
    else if (dir > 0) Serial.print("DOWN");
    else Serial.print("CENTER");
    Serial.print(" value=");
    Serial.println(analogRead(JOY_PIN));
  }

  if (state == START) {
    if (newPress || dir != 0) resetGame();
    return;
  }

  if (state == OVER) {
    if (newPress || dir != 0) resetGame();
    return;
  }

  // PLAYING
  if (newPress) {
    beep(2200, 70);  // press beep
  }
  if (dir < 0) {
    birdVy = -JOY_STEP;  // stick up: bird goes up
  } else if (dir > 0) {
    birdVy = JOY_STEP;   // stick down: bird goes down
  } else {
    birdVy += GRAVITY;   // stick in center: gravity pulls the bird down
    if (birdVy > MAX_FALL_VY) birdVy = MAX_FALL_VY;
  }
  birdY += birdVy;
  if (birdY < 0) { birdY = 0; birdVy = 0; }
  if (birdY + BIRD_H >= GROUND_Y) {
    birdY = GROUND_Y - BIRD_H;
    state = OVER;
    if (score > highScore) highScore = score;
    drawOver();
    gameOverTone();
    return;
  }

  int by = (int)birdY;
  for (int i = 0; i < PIPE_COUNT; i++) {
    pipes[i].x -= PIPE_SPEED;
    if (hitsPipe(BIRD_X, by, (int)pipes[i].x, pipes[i].gapY)) {
      state = OVER;
      if (score > highScore) highScore = score;
      drawOver();
      gameOverTone();
      return;
    }
    if (pipes[i].x + PIPE_W < BIRD_X && pipes[i].x + PIPE_W >= BIRD_X - PIPE_SPEED) {
      score++;
    }
    if (pipes[i].x + PIPE_W < 0) {
      float rightmost = 0;
      for (int j = 0; j < PIPE_COUNT; j++) if (pipes[j].x > rightmost) rightmost = pipes[j].x;
      pipes[i].x = rightmost + 54;
      pipes[i].gapY = randomGap();
    }
  }
  drawGame();
}

void loop() {
  uint32_t now = millis();
  if (now - lastFrame >= 33) {  // about 30 frames per second
    lastFrame = now;
    tick();
  }
}
