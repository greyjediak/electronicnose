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

void EthanolSensor::baseline(){
    sgp40.measureRawSignal(co2.getHumidity(), co2.getTemperature(), srawVoc);
    room = srawVoc;
}

void EthanolSensor::update()
{
    uint16_t error;
    // Convert deg C / %RH to the SGP40's 16-bit "ticks".

    if (millis() - lastRead < READ_MS)
        return;
    lastRead = millis();

    error = sgp40.measureRawSignal(co2.getHumidity(), co2.getTemperature(), srawVoc);
    if (error)
        return;

    float x = (float)(room - (int32_t)srawVoc);
    float ppm = 2.0f * powf(10.0f, (0.000345345f * x));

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