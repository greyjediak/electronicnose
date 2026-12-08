// LCD chip-select finder for the e-nose board.
// Phase A: every back pad (D11-D19) held LOW, so TCS is low whichever pad it
//          is really on. Screen cycles red/green/blue -> CS mapping is the problem.
// Phase B: one back pad LOW at a time; the screen shows "CS = Dxx" only when the
//          LOW pad is the real TCS. Serial prints the same.
// Back pads are otherwise unconnected or the button (to GND), so driving them is safe.
#include "../../pins.h"
#include "../../graphics/display_config.h"
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>

Adafruit_ST7789 tft(-1, PIN_TFT_DC, PIN_TFT_RST);

static const uint8_t BACK[]   = {D11, D12, D13, D14, D15, D16, D17, D18, D19};
static const uint8_t BACK_N[] = {11, 12, 13, 14, 15, 16, 17, 18, 19};
static const int NB = sizeof(BACK);

void allBack(int lowIndex)
{
    for (int i = 0; i < NB; i++)
    {
        pinMode(BACK[i], OUTPUT);
        digitalWrite(BACK[i], (lowIndex < 0 || i == lowIndex) ? LOW : HIGH);
    }
}

void startTft()
{
    tft.init(TFT_WIDTH, TFT_HEIGHT, SPI_MODE3);
    tft.setSPISpeed(4000000UL);
    tft.setRotation(TFT_ROTATION);
    tft.invertDisplay(TFT_INVERT);
}

void setup()
{
    Serial.begin(115200);
    pinMode(PIN_TFT_BL, OUTPUT);
    digitalWrite(PIN_TFT_BL, HIGH);
    uint32_t t0 = millis();
    while (!Serial && millis() - t0 < 3000) delay(10);
}

void loop()
{
    Serial.println(F("Backlight blink x3 (D0): screen should go dark 3 times"));
    for (int b = 0; b < 3; b++)
    {
        digitalWrite(PIN_TFT_BL, LOW);  delay(500);
        digitalWrite(PIN_TFT_BL, HIGH); delay(500);
    }

    Serial.println(F("Phase A: all back pads LOW"));
    allBack(-1);
    startTft();
    const uint16_t cols[] = {ST77XX_RED, ST77XX_GREEN, ST77XX_BLUE};
    for (int c = 0; c < 3; c++) { tft.fillScreen(cols[c]); delay(700); }
    tft.setTextColor(ST77XX_WHITE);
    tft.setTextSize(3);
    tft.setCursor(20, 100);
    tft.print(F("ALL LOW"));
    delay(1500);

    for (int i = 0; i < NB; i++)
    {
        Serial.print(F("Phase B: only D"));
        Serial.print(BACK_N[i]);
        Serial.println(F(" LOW"));
        allBack(i);
        startTft();
        tft.fillScreen(ST77XX_BLACK);
        tft.setTextColor(ST77XX_YELLOW);
        tft.setTextSize(4);
        tft.setCursor(20, 100);
        tft.print(F("CS=D"));
        tft.print(BACK_N[i]);
        delay(2000);
    }
}
