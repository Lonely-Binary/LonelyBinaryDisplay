/*
  Lesson 08 - a menu you can move through

  YOU WILL LEARN
    - drawing a list, with the chosen line highlighted
    - reading the BOOT button on your board
    - redrawing only the two lines that changed

  TRY THIS
    - add a fifth item to the menu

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

#define PIN_BUTTON 0     // the BOOT button

const char *items[] = {"Settings", "Data", "About", "Exit"};
const int COUNT = sizeof(items) / sizeof(items[0]);

int rowHeight;
int textSize;            // the same for every item, so the menu looks tidy
int selected = 0;

void drawItem(int i) {
  bool chosen = (i == selected);
  int y = (i + 1) * rowHeight;          // row 0 is the title
  display.fillRect(0, y, display.width(), rowHeight, chosen ? LB_CYAN : LB_BLACK);
  drawInBox(items[i], 4, y, display.width() - 8, rowHeight, textSize, chosen ? LB_BLACK : LB_WHITE);
}

void setup() {
  startDisplay();
  pinMode(PIN_BUTTON, INPUT_PULLUP);    // pressed = LOW

  rowHeight = display.height() / (COUNT + 1);
  textSize  = fitSize("Settings", display.width() - 8, rowHeight, 3);   // the longest item
  display.fillScreen(LB_BLACK);
  display.fillRect(0, 0, display.width(), rowHeight, LB_BLUE);
  drawInBox("MENU", 4, 0, display.width() - 8, rowHeight, textSize, LB_WHITE);
  for (int i = 0; i < COUNT; i++) drawItem(i);
  display.flush();
  Serial.println("Press BOOT to move down the menu.");
}

void loop() {
  if (digitalRead(PIN_BUTTON) == LOW) {
    int old = selected;
    selected = (selected + 1) % COUNT;  // after the last item, back to the first
    drawItem(old);
    drawItem(selected);
    display.flush();
    Serial.println(items[selected]);

    while (digitalRead(PIN_BUTTON) == LOW) delay(10);   // wait until it is let go
    delay(30);                                          // and until it stops bouncing
  }
  delay(10);
}
