#include "EthanolSensor.h"
#include <Wire.h>
#include <math.h>

void EthanolSensor::begin()
{
    uint16_t error;
    sgp40.begin(Wire);

    uint16_t serialNumber[3];
    uint8_t serialNumberSize = 3;

    error = sgp40.getSerialNumber(serialNumber, serialNumberSize);

    if (error)
    {
        Serial.print("# Error trying to execute getSerialNumber(): ");
    }
    else {
        Serial.print("# SGP40 SerialNumber: 0x");
        for (size_t i = 0; i < serialNumberSize; i++)
        {
            uint16_t value = serialNumber[i];
            Serial.print(value < 4096 ? "0" : "");
            Serial.print(value < 256 ? "0" : "");
            Serial.print(value < 16 ? "0" : "");
            Serial.print(value, HEX);
        }
        Serial.println();
    }

    uint16_t testResult;

    error = sgp40.executeSelfTest(testResult);
    if (error)
    {
        Serial.print("# Error trying to execute executeSelfTest(): ");
    }
    else if (testResult != 0xD400)
    {
        Serial.print("# executeSelfTest failed with error: ");
        Serial.println(testResult);
    }
}

// Read the SGP40 with humidity/temperature compensation from the SHT41.
uint16_t EthanolSensor::measure(uint16_t& sraw)
{
    // Convert deg C / %RH to the SGP40's 16-bit "ticks". Clamped first: a humid
    // breath can read over 100 %RH, which would overflow 16 bits and wrap to ~5 %RH.
    float rh = constrain(co2.getHumidity(), 0.0f, 100.0f);  // keep the humidity clamp
    float temp = constrain(co2.getTemperature(), -45.0f, 130.0f);
    uint16_t rhTicks   = rh * 65535.0f / 100.0f;
    uint16_t tempTicks = (temp + 45.0f) * 65535.0f / 175.0f;
    return sgp40.measureRawSignal(rhTicks, tempTicks, sraw);
}

void EthanolSensor::baseline(){
    // Average a few good readings of clean air; keep the old room value if all fail.
    uint32_t sum = 0;
    uint8_t  n = 0;
    for (uint8_t i = 0; i < BASELINE_READS; i++)
    {
        uint16_t sraw;
        if (measure(sraw) == 0)
        {
            sum += sraw;
            n++;
        }
    }
    if (n) room = (int32_t)(sum / n);
}

void EthanolSensor::update()
{
    uint16_t error;

    if (millis() - lastRead < READ_MS)
        return;
    lastRead = millis();

    error = measure(srawVoc);
    if (error)
        return;

    float x = (float)(room - (int32_t)srawVoc);
    float ppm = 6.0f * powf(10.0f, (0.000345345f * x));

    // Update the rolling average
    total -= ppmAvg[count];

    ppmAvg[count] = ppm / (float)AVG_N;

    total += ppmAvg[count];

    // Advance to the next array position
    count++;

    // Wrap around when the array is full
    if (count >= AVG_N)
        count = 0;
}