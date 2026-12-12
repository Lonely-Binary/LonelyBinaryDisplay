/*
  Lesson 11 - a clock with moving hands

  YOU WILL LEARN
    - sin() and cos() place a point on a circle
    - erasing a hand by drawing it again in black
    - keeping time with millis()

  TRY THIS
    - set START_HOUR and START_MINUTE to the time now

  Works on every display in the TFT Kit and the Narrow TFT Kit: change the one
  screen line below.
*/
#include <LonelyBinaryDisplay.h>

// ---- 1. YOUR SCREEN. This is the only line to change. ----
LB_Display display(LB_TFT_24);
// TFT Kit:        LB_TFT_096  LB_TFT_18  LB_TFT_20  LB_TFT_24  LB_TFT_28  LB_TFT_35
// Narrow TFT Kit: LB_NARROW_114  LB_NARROW_168  LB_NARROW_19  LB_NARROW_225  LB_NARROW_279

// ---- 2. YOUR WIRING. These are the pins of the Lonely Binary breakout. ----
#if CONFIG_IDF_TARGET_ESP32S3   // ESP32-S3
  #define PIN_CS    10
  #define PIN_RST   42
  #define PIN_DC     2
  #define PIN_MOSI  11
  #define PIN_SCLK  12
  #define PIN_BL    41   // backlight
#else                           // classic ESP32
  #define PIN_CS    15
  #define PIN_RST    4
  #define PIN_DC     2
  #define PIN_MOSI  23
  #define PIN_SCLK  18
  #define PIN_BL    32   // backlight
#endif

// Starts the screen. It is the same in every lesson.
void startDisplay() {
  Serial.begin(115200);

  LB_Wiring pins = LB_WIRING;
  pins.cs = PIN_CS;      pins.rst = PIN_RST;    pins.dc = PIN_DC;
  pins.mosi = PIN_MOSI;  pins.sclk = PIN_SCLK;  pins.backlight = PIN_BL;
  display.setWiring(pins);

  if (!display.begin()) {
    Serial.println("The display did not start.");
    while (true) delay(1000);
  }
}

const int START_HOUR = 10, START_MINUTE = 8;

int cx, cy, radius;       // the middle of the clock, and its size

// A hand, or a mark: a line at `turn` (0.0 to 1.0, 0 = 12 o'clock)
// from `from` to `to`, both measured from the middle.
void drawRay(float turn, int from, int to, lb_color_t color) {
  float angle = turn * 2 * PI;
  display.drawLine(cx + from * sin(angle), cy - from * cos(angle),
                   cx + to   * sin(angle), cy - to   * cos(angle), color);
}

void drawHands(long t, lb_color_t hourColor, lb_color_t minuteColor, lb_color_t secondColor) {
  drawRay((t % 43200) / 43200.0, 0, radius * 5 / 10, hourColor);     // 12 hours
  drawRay((t % 3600) / 3600.0,   0, radius * 7 / 10, minuteColor);   // 1 hour
  drawRay((t % 60) / 60.0,       0, radius * 8 / 10, secondColor);   // 1 minute
}

void setup() {
  startDisplay();
  display.fillScreen(LB_BLACK);

  cx = display.width() / 2;
  cy = display.height() / 2;
  radius = min(cx, cy) - 2;

  display.drawCircle(cx, cy, radius, LB_WHITE);
  for (int i = 0; i < 12; i++) drawRay(i / 12.0, radius * 9 / 10, radius - 1, LB_WHITE);
}

void loop() {
  static long shown = -1;
  long now = START_HOUR * 3600L + START_MINUTE * 60L + millis() / 1000;

  if (now != shown) {
    if (shown >= 0) drawHands(shown, LB_BLACK, LB_BLACK, LB_BLACK);   // erase
    drawHands(now, LB_RED, LB_GREEN, LB_YELLOW);
    display.fillCircle(cx, cy, 2, LB_WHITE);
    display.flush();
    shown = now;
  }
  delay(20);
}
