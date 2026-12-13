/*
  Lesson 03 - big text, small text, and text in the middle

  YOU WILL LEARN
    - setTextSize() takes whole numbers: 1, 2, 3 ...
    - textWidth() and fontHeight() measure text before you draw it
    - how to put text exactly in the middle of any screen
    - how to find the biggest size that fits

  TRY THIS
    - change "SIZE" to a longer word and watch the sizes change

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

// The biggest text size (1 to maxSize) at which `text` fits in w x h pixels.
int fitSize(const char *text, int w, int h, int maxSize) {
  int size = maxSize;
  while (size > 1) {
    display.setTextSize(size);
    if (display.textWidth(text) <= w && display.fontHeight() <= h) break;
    size--;
  }
  display.setTextSize(size);
  return size;
}

void drawCentered(const char *text) {
  int x = (display.width()  - display.textWidth(text)) / 2;
  int y = (display.height() - display.fontHeight()) / 2;
  display.drawString(text, x, y);
}

void setup() {
  startDisplay();
  display.setTextColor(LB_WHITE);

  // Part 1: the same word, one size bigger each time, until it is too big.
  for (int size = 1; size <= 8; size++) {
    display.setTextSize(size);
    if (display.textWidth("SIZE") > display.width()) break;
    if (display.fontHeight() > display.height()) break;

    display.fillScreen(LB_BLACK);
    drawCentered("SIZE");
    display.flush();
    delay(1000);
  }

  // Part 2: a title, a subtitle and some small text.
  display.fillScreen(LB_BLACK);
  int y = 2;

  fitSize("TITLE", display.width() - 8, display.height() / 2, 3);
  display.setTextColor(LB_YELLOW);
  display.drawString("TITLE", 4, y);
  y += display.fontHeight();

  display.setTextSize(1);
  display.setTextColor(LB_CYAN);
  display.drawString("Subtitle", 4, y);
  y += display.fontHeight() + 2;

  display.setFont(&LB_Font5x8);       // a second, smaller font
  display.setTextColor(LB_WHITE);
  display.drawString("Small text", 4, y);
  display.flush();
}

void loop() {}
