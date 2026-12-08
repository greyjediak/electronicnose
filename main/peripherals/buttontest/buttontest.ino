// Button finder: every back pad gets INPUT_PULLUP; prints which ones read LOW
// once a second and whenever anything changes. Press and hold the button.
// Names: core constant -> nRF pin -> Seeed's official pad label.
#include "../../pins.h"
#include <Adafruit_TinyUSB.h>

struct Pad { uint8_t pin; const char *name; };
static const Pad PADS[] = {
    {D11, "core D11 = P0.15 = official D11"},
    {D12, "core D12 = P0.19 = official D12"},
    {D13, "core D13 = P1.01 = official D13"},
    {D14, "core D14 = P0.09 = official D14"},
    {D15, "core D15 = P0.10 = official D15"},
    {D16, "core D16 = P0.31 = official D16"},
    {D17, "core D17 = P1.07 = official D19"},
    {D18, "core D18 = P1.05 = official D18"},
    {D19, "core D19 = P1.03 = official D17"},
};
static const int N = sizeof(PADS) / sizeof(PADS[0]);
uint16_t lastMask = 0xFFFF;

void setup()
{
    Serial.begin(115200);
    for (int i = 0; i < N; i++) pinMode(PADS[i].pin, INPUT_PULLUP);
    pinMode(PIN_BUZZER, OUTPUT);
}

void loop()
{
    uint16_t mask = 0;
    for (int i = 0; i < N; i++)
        if (digitalRead(PADS[i].pin) == LOW) mask |= (1u << i);

    static uint32_t lastPrint = 0;
    if (mask != lastMask || millis() - lastPrint >= 1000)
    {
        lastPrint = millis();
        if (mask != lastMask) Serial.println(F("--- change ---"));
        lastMask = mask;
        if (mask == 0) Serial.println(F("no pads LOW"));
        for (int i = 0; i < N; i++)
            if (mask & (1u << i)) { Serial.print(F("LOW: ")); Serial.println(PADS[i].name); }
    }

    if (digitalRead(PIN_BUTTON) == LOW) tone(PIN_BUZZER, 6000);
    else noTone(PIN_BUZZER);
    delay(20);
}
