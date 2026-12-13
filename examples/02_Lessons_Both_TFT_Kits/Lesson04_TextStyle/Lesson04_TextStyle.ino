/*
  Lesson 04 - labels, highlights and text backgrounds

  YOU WILL LEARN
    - setTextColor(text, background) also paints behind the letters
    - a label is a filled rectangle with text on top
    - writing over old text: with a background, the old text disappears

  TRY THIS
    - add a fifth label
    - remove LB_BLACK in loop() and see why the background matters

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

// Draws text in the middle of the box x, y, w, h, as big as fits.
void drawInBox(const char *text, int x, int y, int w, int h, int maxSize, lb_color_t color) {
  // A very low box gets the small 8-pixel font instead of the 16-pixel one.
  display.setFont(h < 16 ? &LB_Font5x8 : &LB_Font8x16);
  fitSize(text, w, h, maxSize);
  if (display.textWidth(text) > w) display.setFont(&LB_Font5x8);
  display.setTextColor(color);
  display.drawString(text, x + (w - display.textWidth(text)) / 2,
                           y + (h - display.fontHeight()) / 2);
}

struct Label {
  const char *text;
  lb_color_t  background;
  lb_color_t  color;
};

Label labels[] = {
  {"SUCCESS", LB_GREEN,  LB_BLACK},
  {"WARNING", LB_YELLOW, LB_BLACK},
  {"ERROR",   LB_RED,    LB_WHITE},
  {"INFO",    LB_BLUE,   LB_WHITE},
};

int rowHeight;

void setup() {
  startDisplay();
  display.fillScreen(LB_BLACK);

  // Five equal rows: four labels, and a counter at the bottom.
  rowHeight = display.height() / 5;

  for (int i = 0; i < 4; i++) {
    int y = i * rowHeight;
    display.fillRoundRect(2, y + 1, display.width() - 4, rowHeight - 2, 4, labels[i].background);
    drawInBox(labels[i].text, 4, y + 1, display.width() - 8, rowHeight - 2, 3, labels[i].color);
  }
  display.flush();
}

void loop() {
  static int seconds = 0;
  char text[16];
  snprintf(text, sizeof(text), "%d s", seconds++);

  // The black background wipes out the number that was there before.
  display.setFont(rowHeight < 16 ? &LB_Font5x8 : &LB_Font8x16);
  display.setTextSize(1);
  display.setTextColor(LB_WHITE, LB_BLACK);
  display.drawString(text, 4, 4 * rowHeight);
  display.flush();
  delay(1000);
}
