/*
  Lesson 02 - the colours, and how to mix your own

  YOU WILL LEARN
    - fillScreen() paints everything in one colour
    - the ready-made colours: LB_RED, LB_GREEN, LB_BLUE and so on
    - LB_RGB(red, green, blue) mixes any colour, 0 to 255 each

  TRY THIS
    - mix your own colour in the last line of the list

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

struct NamedColor {
  const char *name;
  lb_color_t  color;
};

NamedColor colors[] = {
  {"RED",     LB_RED},
  {"GREEN",   LB_GREEN},
  {"BLUE",    LB_BLUE},
  {"YELLOW",  LB_YELLOW},
  {"MAGENTA", LB_MAGENTA},
  {"CYAN",    LB_CYAN},
  {"MY MIX",  LB_RGB(255, 120, 60)},   // red, green, blue
};
const int COUNT = sizeof(colors) / sizeof(colors[0]);

void setup() {
  startDisplay();

  // One full screen of each colour.
  for (int i = 0; i < COUNT; i++) {
    display.fillScreen(colors[i].color);
    display.flush();
    delay(1000);
  }

  // The names, one per row, each in its own colour.
  display.fillScreen(LB_BLACK);
  int rowHeight = display.height() / COUNT;

  // Low screens have no room for seven rows of the 16-pixel font.
  if (rowHeight < 16) display.setFont(&LB_Font5x8);
  // Big screens have room for bigger letters.
  if (rowHeight >= 32) display.setTextSize(2);

  for (int i = 0; i < COUNT; i++) {
    int y = i * rowHeight;
    display.fillRect(0, y, 14, rowHeight - 1, colors[i].color);
    display.setTextColor(colors[i].color);
    display.drawString(colors[i].name, 20, y);
  }
  display.flush();
}

void loop() {}
