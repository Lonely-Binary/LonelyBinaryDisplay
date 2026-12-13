/*
  Lesson 05 - lines, boxes, circles and a smooth animation

  YOU WILL LEARN
    - draw... makes an outline, fill... makes a solid shape
    - working out positions from width() and height(), so it fits every screen
    - animation without flicker: erase only the old shape, not the whole screen

  TRY THIS
    - make the ball bigger, or faster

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

int w, h;        // the size of the screen
int s;           // a handy unit: a quarter of the shorter side

void nextPage() {
  display.flush();
  delay(2000);
  display.fillScreen(LB_BLACK);
}

void setup() {
  startDisplay();
  w = display.width();
  h = display.height();
  s = min(w, h) / 4;
  display.fillScreen(LB_BLACK);

  // Lines: from x, y to x, y. The last pixel is width - 1, not width.
  display.drawLine(0, 0, w - 1, h - 1, LB_GREEN);
  display.drawLine(w - 1, 0, 0, h - 1, LB_BLUE);
  display.drawRect(0, 0, w, h, LB_WHITE);
  nextPage();

  // Outlines on the left, solid shapes on the right.
  display.drawRect(w / 4 - s / 2, h / 4 - s / 2, s, s, LB_RED);
  display.fillRect(w * 3 / 4 - s / 2, h / 4 - s / 2, s, s, LB_RED);
  display.drawCircle(w / 4, h * 3 / 4, s / 2, LB_CYAN);
  display.fillCircle(w * 3 / 4, h * 3 / 4, s / 2, LB_CYAN);
  nextPage();

  // Three icons: play, stop, record.
  int y = h / 2, r = min(w / 8, s);
  display.fillTriangle(w / 6 - r, y - r, w / 6 - r, y + r, w / 6 + r, y, LB_GREEN);
  display.fillRect(w / 2 - r, y - r, 2 * r, 2 * r, LB_WHITE);
  display.fillCircle(w * 5 / 6, y, r, LB_RED);
  nextPage();

  // A grid, made with two loops.
  for (int x = 0; x < w; x += s) display.drawFastVLine(x, 0, h, LB_DARKGRAY);
  for (int y = 0; y < h; y += s) display.drawFastHLine(0, y, w, LB_DARKGRAY);
  nextPage();

  // A progress bar: an outline, then a solid bar that only grows.
  int barW = w - 20;
  display.drawRect(10, h / 2 - 8, barW, 16, LB_WHITE);
  for (int percent = 0; percent <= 100; percent += 2) {
    display.fillRect(12, h / 2 - 6, (barW - 4) * percent / 100, 12, LB_GREEN);
    display.flush();
    delay(30);
  }
  nextPage();
}

// A bouncing ball.
void loop() {
  static int x = s, step = 3;
  int r = s / 2;

  display.fillCircle(x, h / 2, r, LB_BLACK);    // erase the old ball
  x += step;
  if (x < r || x > w - 1 - r) {                 // turn round at the edge
    step = -step;
    x += 2 * step;
  }
  display.fillCircle(x, h / 2, r, LB_YELLOW);   // draw the new one
  display.flush();
  delay(20);
}
