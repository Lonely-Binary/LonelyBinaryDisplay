/*
  Lesson 10 - a message that pops up

  YOU WILL LEARN
    - building a card from rounded boxes, a circle and text
    - placing things from the edges of the card, not of the screen
    - blinking without redrawing everything

  TRY THIS
    - change the message, or the colour of the icon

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

int iconX, iconY, iconR;

void drawIcon(lb_color_t color) {
  display.fillCircle(iconX, iconY, iconR, color);
  drawInBox("!", iconX - iconR, iconY - iconR, 2 * iconR, 2 * iconR, 4, LB_WHITE);
}

void setup() {
  startDisplay();
  display.fillScreen(LB_DARKGRAY);

  // The card, with the same margin on every side.
  int margin = 4;
  int x = margin, y = margin;
  int w = display.width() - 2 * margin, h = display.height() - 2 * margin;
  display.fillRoundRect(x, y, w, h, 8, LB_WHITE);

  int textX, textY, textW, textH;
  if (w > h) {                          // wide screen: icon left, text right
    iconR = min(h / 3, w / 8);
    iconX = x + iconR + 8;
    iconY = y + h / 2;
    textX = iconX + iconR + 6;
    textY = y + 4;
    textW = x + w - textX - 4;
    textH = (h - 8) / 2;
  } else {                              // tall screen: icon above the text
    iconR = min(w / 4, h / 8);
    iconX = x + w / 2;
    iconY = y + h / 4;
    textX = x + 4;
    textY = y + h / 2;
    textW = w - 8;
    textH = h / 5;
  }

  drawInBox("New mail",  textX, textY,         textW, textH, 3, LB_BLACK);
  drawInBox("3 unread",  textX, textY + textH, textW, textH, 2, LB_GRAY);
  drawIcon(LB_BLUE);
  display.flush();
}

void loop() {
  delay(700);
  drawIcon(LB_RED);
  display.flush();
  delay(700);
  drawIcon(LB_BLUE);
  display.flush();
}
