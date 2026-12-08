// I2C bus check for the e-nose board. Prints every 2 s so a late serial
// connection still sees it. Expected: 0x29 STC31, 0x44 SHT41, 0x48 ADS1115, 0x59 SGP40.
// LED blinks once per loop: if it blinks but nothing prints, it's the USB side;
// if "scanning..." prints and then nothing, the I2C bus is stuck.
#include "../../pins.h"
#include <Wire.h>

void say(const __FlashStringHelper *s) { Serial.println(s); Serial.flush(); }

// Pull the pin low, let go, read it 50 us later. 1 = an external pull-up
// brought it back (pin reaches the board), 0 = it floats (pin not connected).
int recovers(int pin)
{
    pinMode(pin, OUTPUT);
    digitalWrite(pin, LOW);
    delay(1);
    pinMode(pin, INPUT);
    delayMicroseconds(50);
    return digitalRead(pin);
}

void setup()
{
    Serial.begin(115200);
    pinMode(LED_BUILTIN, OUTPUT);
    pinMode(PIN_WIRE_SDA, INPUT);
    pinMode(PIN_WIRE_SCL, INPUT);
    pinMode(PIN_LOAD_SW, OUTPUT);
    digitalWrite(PIN_LOAD_SW, HIGH);

    uint32_t t0 = millis();
    while (!Serial && (millis() - t0) < 5000) delay(10);
    delay(200);

    say(F("i2cscan boot"));
    Serial.print(F("before Wire.begin: SDA="));
    Serial.print(digitalRead(PIN_WIRE_SDA));
    Serial.print(F(" SCL="));
    Serial.println(digitalRead(PIN_WIRE_SCL));
    analogReadResolution(12);
    Serial.print(F("H2_Out (A3) mV = "));
    Serial.println(analogRead(PIN_H2_ANALOG) * 3300L / 4095);
    Serial.flush();

    Wire.begin();
    Wire.setClock(100000UL);
    say(F("Wire.begin done"));
}

void loop()
{
    digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN));

    Wire.end();
    pinMode(PIN_WIRE_SDA, INPUT);
    pinMode(PIN_WIRE_SCL, INPUT);
    delay(5);
    Serial.print(F("no-pullup SDA="));
    Serial.print(digitalRead(PIN_WIRE_SDA));
    Serial.print(F(" SCL="));
    Serial.print(digitalRead(PIN_WIRE_SCL));
    Serial.print(F("  H2_Out mV="));
    Serial.print(analogRead(PIN_H2_ANALOG) * 3300L / 4095);
    Serial.print(F("  pullup-recovery SDA="));
    Serial.print(recovers(PIN_WIRE_SDA));
    Serial.print(F(" SCL="));
    Serial.println(recovers(PIN_WIRE_SCL));
    Serial.flush();
    Wire.begin();
    Wire.setClock(100000UL);

    say(F("scanning..."));

    int n = 0;
    for (uint8_t a = 1; a < 127; a++)
    {
        Wire.beginTransmission(a);
        if (Wire.endTransmission() == 0)
        {
            Serial.print(F(" 0x"));
            Serial.print(a, HEX);
            n++;
        }
    }
    if (n == 0) Serial.print(F(" none"));
    Serial.println();
    Serial.flush();
    delay(2000);
}
