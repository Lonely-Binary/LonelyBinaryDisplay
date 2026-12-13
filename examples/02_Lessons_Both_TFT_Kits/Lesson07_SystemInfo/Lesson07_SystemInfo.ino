/*
  Lesson 07 - a screen of facts about your board

  YOU WILL LEARN
    - laying a screen out in rows: a name on the left, a value on the right
    - reading real values from the ESP32
    - changing only the text that changed

  TRY THIS
    - show the flash size instead of the cores: ESP.getFlashChipSize() / 1048576 gives it in MB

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

const int ROWS = 4;
int titleHeight, rowHeight;

// A row: the name on the left in grey, the value on the right.
void drawRow(int row, const char *name, const char *value, lb_color_t color) {
  int y = titleHeight + row * rowHeight;
  display.setFont(display.width() < 160 || rowHeight < 16 ? &LB_Font5x8 : &LB_Font8x16);
  fitSize("Speed 240 MHz", display.width() - 8, rowHeight, 3);    // the longest row

  display.fillRect(0, y, display.width(), rowHeight, LB_BLACK);   // wipe the old row
  display.setTextColor(LB_GRAY);
  display.drawString(name, 4, y);
  display.setTextColor(color);
  display.drawString(value, display.width() - 4 - display.textWidth(value), y);
}

void setup() {
  startDisplay();
  display.fillScreen(LB_BLACK);

  titleHeight = display.height() / 4;
  rowHeight   = (display.height() - titleHeight) / ROWS;

  drawInBox("SYSTEM", 4, 0, display.width() - 8, titleHeight - 4, 3, LB_YELLOW);
  display.drawFastHLine(0, titleHeight - 3, display.width(), LB_CYAN);

  char text[24];
  snprintf(text, sizeof(text), "%d MHz", (int)ESP.getCpuFreqMHz());
  drawRow(0, "Speed", text, LB_WHITE);
  snprintf(text, sizeof(text), "%d", (int)ESP.getChipCores());
  drawRow(1, "Cores", text, LB_WHITE);
}

void loop() {
  char text[24];
  snprintf(text, sizeof(text), "%d KB", (int)(ESP.getFreeHeap() / 1024));
  drawRow(2, "Free", text, LB_GREEN);
  snprintf(text, sizeof(text), "%d s", (int)(millis() / 1000));
  drawRow(3, "Up", text, LB_CYAN);
  display.flush();
  delay(1000);
}
