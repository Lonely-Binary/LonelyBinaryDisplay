/*
  Hdmi11_WiFi - a clock from the internet, with Wi-Fi on and a clean picture.

  YOU WILL LEARN
    - why the picture shows flickering bands when Wi-Fi is working: the screen
      is read out of the PSRAM 50 times a second, Wi-Fi uses the same memory,
      and at 800 x 600 in full colour there is not enough for both
    - the cure: 256 colours. setRgbScan({0, 0, 1, 20, 1}) keeps the picture as
      one byte a pixel, so the screen reads half as much
    - you draw exactly as before; flush() reduces the colours (8 levels of red
      and green, 4 of blue, so use plain colours, not photos or gradients)
    - scanMissed(): the board counts every part of a frame it could not refill
      in time, so you can check a picture you are not looking at

  Put your Wi-Fi name and password below. Needs Arduino core 4.x.
  Tools > PSRAM > OPI PSRAM, USB CDC On Boot > Enabled.
*/
#include <LonelyBinaryDisplay.h>
#include <WiFi.h>
#include <time.h>

#ifndef WIFI_SSID
#define WIFI_SSID      "your-wifi-name"
#define WIFI_PASSWORD  "your-wifi-password"
#endif
#define TIME_ZONE      "CST-8"   // POSIX time zone: "CST-8" Beijing, "JST-9" Tokyo, "EST5EDT,M3.2.0,M11.1.0" New York

// ---- GPIO wiring. Every pin this sketch uses is here - change the numbers to match
// ---- your board; nothing below refers to a GPIO by number. -1 = not connected.
#define PIN_DE     45   // to the SiI9022A HDMI chip
#define PIN_PCLK   12
#define PIN_HSYNC  38
#define PIN_VSYNC  39
#define PIN_B0     48   // blue  - 5 bits
#define PIN_B1     47
#define PIN_B2     21
#define PIN_B3     14
#define PIN_B4     13
#define PIN_G0     11   // green - 6 bits
#define PIN_G1     10
#define PIN_G2      9
#define PIN_G3     46
#define PIN_G4      3
#define PIN_G5      8
#define PIN_R0     18   // red   - 5 bits
#define PIN_R1     17
#define PIN_R2     16
#define PIN_R3     15
#define PIN_R4      6
#define PIN_SDA     5   // I2C to the SiI9022A (its setup)
#define PIN_SCL     4

LB_Display display(LB_HDMI_RGB);

// Draw `s` centred on x.
static void drawCentre(const char *s, int x, int y) { display.drawString(s, x - display.textWidth(s) / 2, y); }

void setup() {
  Serial.begin(115200);
  display.setResolution(800, 600, 50);       // 50 Hz: a little less to read than at 56
  display.setRgbScan({0, 0, 1, 20, 1});      // DMA refill, 20 lines a buffer, and the last 1 = 256 colours
  if (!display.begin(true)) {                // true = draw into a canvas; flush() shows it
    Serial.println("The display did not start. Tools > PSRAM > OPI PSRAM, and Arduino core 4.x.");
    for (;;) delay(1000);
  }
  display.fillScreen(LB_BLACK);
  display.setFont(&LB_Font8x16);
  display.setTextSize(3);
  display.setTextColor(LB_WHITE);
  drawCentre("Connecting to Wi-Fi...", display.width() / 2, display.height() / 2 - 24);
  display.flush();

  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);                      // a sleeping radio wakes in bursts; steady is kinder to the picture
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  configTzTime(TIME_ZONE, "pool.ntp.org", "time.cloudflare.com");
}

void loop() {
  static uint32_t lastSkipped = 0;
  const int W = display.width(), H = display.height();
  char line[64];

  display.fillScreen(LB_BLACK);

  // The time, once the internet has told us.
  struct tm t;
  const bool haveTime = getLocalTime(&t, 0);
  display.setTextSize(12);
  display.setTextColor(LB_WHITE);
  if (haveTime) strftime(line, sizeof line, "%H:%M:%S", &t);
  else strcpy(line, "--:--:--");
  drawCentre(line, W / 2, H / 2 - 150);
  display.setTextSize(4);
  display.setTextColor(LB_CYAN);
  if (haveTime) strftime(line, sizeof line, "%A, %d %B %Y", &t);
  else strcpy(line, "waiting for the time");
  drawCentre(line, W / 2, H / 2 + 70);

  // Wi-Fi, and how the picture is doing.
  display.setTextSize(2);
  const bool up = WiFi.status() == WL_CONNECTED;
  display.setTextColor(up ? LB_GREEN : LB_YELLOW);
  if (up) snprintf(line, sizeof line, "Wi-Fi %s  %d dBm", WiFi.localIP().toString().c_str(), WiFi.RSSI());
  else strcpy(line, "Wi-Fi: connecting");
  display.drawString(line, 24, H - 76);

  uint32_t late = 0, skipped = 0;
  display.scanMissed(&late, &skipped);       // skipped = a band of lines showed last frame for 1/50 s
  display.setTextColor(skipped == lastSkipped ? LB_WHITE : LB_RED);
  snprintf(line, sizeof line, "256 colours  missed refills: %lu", (unsigned long)skipped);
  display.drawString(line, 24, H - 40);
  lastSkipped = skipped;

  display.flush();
  delay(1000 - millis() % 1000);             // on the second
}
