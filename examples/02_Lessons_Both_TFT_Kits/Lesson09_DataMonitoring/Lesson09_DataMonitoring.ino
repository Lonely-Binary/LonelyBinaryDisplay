/*
  Lesson 09 - two live gauges

  YOU WILL LEARN
    - a card: a frame, a name, a number and a bar
    - writing it once as a function and using it twice
    - choosing the colour from the value

  TRY THIS
    - replace random() with a reading from your own sensor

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

// One card. percent is 0 to 100.
void drawCard(const char *name, int percent, int x, int y, int w, int h) {
  lb_color_t color = percent < 60 ? LB_GREEN : percent < 85 ? LB_YELLOW : LB_RED;

  display.fillRect(x + 1, y + 1, w - 2, h - 2, LB_BLACK);   // wipe the inside
  display.drawRect(x, y, w, h, LB_GRAY);

  drawInBox(name, x + 2, y + 2, w - 4, h / 4, 2, LB_CYAN);

  char text[8];
  snprintf(text, sizeof(text), "%d%%", percent);
  drawInBox(text, x + 2, y + h / 4, w - 4, h / 2, 4, LB_WHITE);

  int barY = y + h * 3 / 4 + 2, barH = h / 4 - 6;
  display.drawRect(x + 4, barY, w - 8, barH, LB_GRAY);
  display.fillRect(x + 5, barY + 1, (w - 10) * percent / 100, barH - 2, color);
}

int cpu = 45, memory = 62;

void setup() {
  startDisplay();
  display.fillScreen(LB_BLACK);
}

void loop() {
  int w = display.width(), h = display.height();

  if (w > h) {                                  // wide screen: side by side
    drawCard("CPU", cpu,    0,     0, w / 2 - 1, h);
    drawCard("MEM", memory, w / 2, 0, w / 2,     h);
  } else {                                      // tall screen: one above the other
    drawCard("CPU", cpu,    0, 0,     w, h / 2 - 1);
    drawCard("MEM", memory, 0, h / 2, w, h / 2);
  }
  display.flush();

  // Made-up numbers. Put your own sensor here.
  cpu    = constrain(cpu + (int)random(-10, 11), 0, 100);
  memory = constrain(memory + (int)random(-5, 6), 0, 100);
  delay(1000);
}
