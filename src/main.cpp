#include <Arduino.h>
// #include <xtensa/core-macros.h>
#include <ESP32-HUB75-MatrixPanel-I2S-DMA.h>
#include <Fonts/FreeSans12pt7b.h>
#include <time.h>
#include <WiFi.h>

#include "main.h"
#include "config.h"

// Configure for your panel(s) as appropriate!
#define PANEL_WIDTH 64
#define PANEL_HEIGHT 32
#define PANELS_NUMBER 1 // Number of chained panels, if just a single panel, obviously set to 1
#define PANE_WIDTH PANEL_WIDTH *PANELS_NUMBER
#define PANE_HEIGHT PANEL_HEIGHT
#define NUM_LEDS PANE_WIDTH *PANE_HEIGHT

MatrixPanel_I2S_DMA matrix;

const uint16_t centreX = PANE_WIDTH / 2;
const uint16_t centreY = PANE_HEIGHT / 2;

const uint16_t black = matrix.color565(0, 0, 0);
const uint16_t red = matrix.color565(255, 0, 0);
const uint16_t green = matrix.color565(0, 255, 0);
const uint16_t yellow = matrix.color565(255, 255, 0);
const uint16_t blue = matrix.color565(0, 0, 255);
const uint16_t magenta = matrix.color565(255, 0, 255);
const uint16_t cyan = matrix.color565(0, 255, 255);
const uint16_t white = matrix.color565(255, 255, 255);
const uint16_t orange = matrix.color565(255, 128, 0);
const uint16_t dark_blue = matrix.color565(0, 0, 128);
const uint16_t dark_orange = matrix.color565(128, 64, 0);

// serial debug port baud rate
const unsigned int BAUD_RATE = 115200;

void setup()
{
  Serial.begin(BAUD_RATE);

  HUB75_I2S_CFG::i2s_pins pins = {HUB75_R1_PIN, HUB75_G1_PIN, HUB75_B1_PIN, HUB75_R2_PIN, HUB75_G2_PIN, HUB75_B2_PIN,
                                  HUB75_A_PIN, HUB75_B_PIN, HUB75_C_PIN, HUB75_D_PIN, HUB75_E_PIN,
                                  HUB75_LAT_PIN, HUB75_OE_PIN, HUB75_CLK_PIN};
  HUB75_I2S_CFG mxconfig(PANEL_WIDTH, PANEL_HEIGHT, PANELS_NUMBER, pins);
  mxconfig.driver = HUB75_I2S_CFG::FM6124;
  mxconfig.clkphase = false;
  mxconfig.double_buff = true;

  // use a single buffer for startup messages
  mxconfig.double_buff = false;
  matrix = MatrixPanel_I2S_DMA(mxconfig);
  matrix.begin();
  matrix.setBrightness8(100);

  // set the time using NTP
  setTime();

  // wait so we can read the startup messages
  delay(1000);

  // use a double buffer for clock display
  mxconfig.double_buff = true;
  matrix = MatrixPanel_I2S_DMA(mxconfig);
  matrix.begin();
  matrix.setBrightness8(100);
}

void loop()
{
  // get time
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo))
  {
    Serial.println("getLocalTime() failed");
    delay(1000);
    return;
  }

  if (timeinfo.tm_hour == 4 && timeinfo.tm_min == 0 && timeinfo.tm_sec == 0)
  {
    setTime();
  }

  static uint16_t i = 0;
  const uint16_t dot_colours[] = {blue, blue, dark_blue, dark_blue, orange, orange, dark_orange, dark_orange};
  const uint8_t num_colours = sizeof(dot_colours) / sizeof(dot_colours[0]);

  matrix.clearScreen();

  // blank the display at night
  // if (timeinfo.tm_hour < 8 || timeinfo.tm_hour > 21)
  // {
  //   matrix.flipDMABuffer();
  //   delay(50);
  //   return;
  // }

  for (uint8_t x = 0; x < PANE_WIDTH; x++)
  {
    uint16_t col = dot_colours[(x + i) % num_colours];
    matrix.drawPixel(x, 0, col);
    matrix.drawPixel(PANE_WIDTH - x, PANE_HEIGHT - 1, col);
  }
  for (uint8_t y = 0; y < PANE_HEIGHT; y++)
  {
    uint16_t col = dot_colours[(y + i) % num_colours];
    matrix.drawPixel(PANE_WIDTH - 1, y, col);
    matrix.drawPixel(0, PANE_HEIGHT - y, col);
  }

  // buffer for day, date, month strings
  const uint8_t bufSize = 5;
  char buf[bufSize];

  const uint8_t Y= 23;
  matrix.setFont(&FreeSans12pt7b);
  matrix.setTextColor(blue);
  matrix.setCursor(3, Y);
  strftime(buf, bufSize, "%H", &timeinfo);
  matrix.print(buf);
  matrix.setTextColor(white);
  matrix.setCursor(29, Y);
  matrix.print(":");
  strftime(buf, bufSize, "%M", &timeinfo);
  matrix.setTextColor(orange);
  matrix.setCursor(35, Y);
  matrix.print(buf);

  matrix.drawPixel(timeinfo.tm_sec + 2, 30, white);

  matrix.flipDMABuffer();
  delay(50);
  i++;
}

void setTime()
{
  matrix.setTextColor(yellow);
  matrix.println(WIFI_SSID);
  const char *spinnerChars = "|/-\\";
  uint8_t spinnerCharsLen = strlen(spinnerChars);
  uint8_t i = 0;
  int16_t x = matrix.getCursorX();
  int16_t y = matrix.getCursorY();
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  matrix.setTextColor(white, black);
  while (WiFi.status() != WL_CONNECTED)
  {
    matrix.print(spinnerChars[i]);
    matrix.setCursor(x, y);
    i = (i + 1) % spinnerCharsLen;
    delay(250);
  }
  matrix.setTextColor(green, black);
  matrix.println("Connected");

  // init and get the time
  matrix.setTextColor(white);
  matrix.println("NTP");
  configTzTime(TIME_ZONE, TIME_NTP_SERVER);

  // verify our localtime
  printLocalTime();

  // disconnect WiFi as it's no longer needed
  WiFi.disconnect(true);
  WiFi.mode(WIFI_OFF);
}

void printLocalTime()
{
  struct tm timeinfo;
  int16_t x = matrix.getCursorX();
  int16_t y = matrix.getCursorY();
  while (!getLocalTime(&timeinfo))
  {
    matrix.setTextColor(red, black);
    matrix.println("Failure");
    matrix.setCursor(x, y);
    delay(1000);
    matrix.println("       ");
    matrix.setCursor(x, y);
  }
  matrix.setTextColor(green);
  matrix.println("Success");

  Serial.println(&timeinfo, "%A, %B %d %Y %H:%M:%S");
  Serial.print("Day of week: ");
  Serial.println(&timeinfo, "%A");
  Serial.print("Month: ");
  Serial.println(&timeinfo, "%B");
  Serial.print("Day of Month: ");
  Serial.println(&timeinfo, "%d");
  Serial.print("Year: ");
  Serial.println(&timeinfo, "%Y");
  Serial.print("Hour: ");
  Serial.println(&timeinfo, "%H");
  Serial.print("Hour (12 hour format): ");
  Serial.println(&timeinfo, "%I");
  Serial.print("Minute: ");
  Serial.println(&timeinfo, "%M");
  Serial.print("Second: ");
  Serial.println(&timeinfo, "%S");

  Serial.println("Time variables");
  char myString[50];
  strftime(myString, 50, "%d %b", &timeinfo);
  Serial.println(myString);
}
