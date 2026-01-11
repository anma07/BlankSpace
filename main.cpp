#include <FastLED.h>

// ================= CONFIG =================
#define LED_PIN     14
#define COLOR_ORDER GRB
#define CHIPSET     WS2812B

#define kMatrixWidth   19
#define kMatrixHeight  19
#define NUM_LEDS (kMatrixWidth * kMatrixHeight)

#define IS_SIMULATOR 1

// REQUIRED INTENSITY LIMIT
#define MAX_INTENSITY 127

CRGB leds[NUM_LEDS];

// ================= MATRIX MAPPING =================
uint16_t XY(uint8_t x, uint8_t y) {
  if (x >= kMatrixWidth || y >= kMatrixHeight) return NUM_LEDS;

  if (IS_SIMULATOR) {
    return (y * kMatrixWidth) + x;
  } else {
    if (y % 2 == 0) return (y * kMatrixWidth) + x;
    return (y * kMatrixWidth) + (kMatrixWidth - 1 - x);
  }
}

// ================= SKY =================
void drawSky() {
  for (int y = 0; y < kMatrixHeight; y++) {
    uint8_t shade = map(y, 0, kMatrixHeight - 1, 3, 18);
    for (int x = 0; x < kMatrixWidth; x++) {
      leds[XY(x, y)] = CRGB(0, 0, shade);
    }
  }
}

// ================= LIGHTNING =================
int8_t boltX[kMatrixHeight];
uint8_t lightningPhase = 0;

bool drawLightning() {
  // Rare lightning
  if (random8() > 35) return false;

  int x = kMatrixWidth / 2 + random(-1, 2);

  // Jagged bolt path
  for (int y = 0; y < kMatrixHeight; y++) {
    x += random(-1, 2);
    x = constrain(x, 2, kMatrixWidth - 3);
    boltX[y] = x;
  }

  for (int y = 0; y < kMatrixHeight; y++) {
    int lx = boltX[y];

    // ⚡ White-hot core (scaled for 127)
    leds[XY(lx, y)] = CRGB(127, 127, 127);

    // 🔵 Inner blue glow
    leds[XY(lx - 1, y)] += CRGB(25, 70, 127);
    leds[XY(lx + 1, y)] += CRGB(25, 70, 127);

    // 🔷 Outer glow
    leds[XY(lx - 2, y)] += CRGB(0, 25, 70);
    leds[XY(lx + 2, y)] += CRGB(0, 25, 70);

    // Branches
    if (random8() < 70 && y > 1) {
      int dir = random8() & 1 ? -1 : 1;
      leds[XY(lx + dir, y - 1)] += CRGB(90, 110, 127);
    }
  }

  return true;
}

// ================= RAIN =================
struct Drop {
  int8_t x;
  int8_t y;
  uint8_t speed;
};

#define NUM_DROPS 24
Drop rain[NUM_DROPS];

void initRain() {
  for (int i = 0; i < NUM_DROPS; i++) {
    rain[i].x = random(0, kMatrixWidth);
    rain[i].y = random(0, kMatrixHeight);
    rain[i].speed = random(1, 2);
  }
}

void drawRain(bool lightningActive) {
  int wind = sin8(millis() / 400) > 128 ? 1 : 0;

  for (int i = 0; i < NUM_DROPS; i++) {
    int x = rain[i].x;
    int y = rain[i].y;

    if (lightningActive) {
      leds[XY(x, y)] += CRGB(60, 90, 127);
      if (y > 0) leds[XY(x, y - 1)] += CRGB(40, 70, 110);
    } else {
      leds[XY(x, y)] += CRGB(0, 40, 80);
      if (y > 0) leds[XY(x, y - 1)] += CRGB(0, 25, 50);
    }

    rain[i].y += rain[i].speed;
    rain[i].x += wind;

    if (rain[i].y >= kMatrixHeight) {
      rain[i].y = random(-3, 0);
      rain[i].x = random(0, kMatrixWidth);
    }

    rain[i].x = constrain(rain[i].x, 0, kMatrixWidth - 1);
  }
}

// ================= SETUP =================
void setup() {
  delay(1000);

  FastLED.addLeds<CHIPSET, LED_PIN, COLOR_ORDER>(leds, NUM_LEDS)
         .setCorrection(TypicalLEDStrip);

  // INTENSITY LIMIT ENFORCED
  FastLED.setBrightness(MAX_INTENSITY);

  initRain();
  FastLED.clear();
  FastLED.show();
}

// ================= LOOP =================
void loop() {
  FastLED.clear();

  drawSky();

  bool lightningNow = drawLightning();
  drawRain(lightningNow);

  // Subtle lightning pulse
  if (lightningNow) {
    uint8_t pulse = sin8(lightningPhase);
    for (int i = 0; i < NUM_LEDS; i++) {
      leds[i].nscale8(200 + pulse / 6);
    }
    lightningPhase += 10;
  }

  FastLED.show();
  delay(80);
}
