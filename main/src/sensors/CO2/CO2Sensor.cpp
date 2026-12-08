#include "CO2Sensor.h"
#include <Wire.h>


#ifdef NO_ERROR
#undef NO_ERROR
#endif
#define NO_ERROR 0

void CO2Sensor::begin()
{
    stc3x_sensor.begin(Wire, STC31_C_I2C_ADDR_29);
    sht4x_sensor.begin(Wire, SHT40_I2C_ADDR_44);

    uint32_t stc3xProductId = 0;
    uint64_t stc3xSerialNumber = 0;
    uint32_t sht4xSerialNumber = 0;
    int16_t error;

    error = sht4x_sensor.serialNumber(sht4xSerialNumber);
    if (error == NO_ERROR)
    {
        Serial.print("# SHT4x Serial: ");
        Serial.println(sht4xSerialNumber);
    }
 
    error = stc3x_sensor.getProductId(stc3xProductId, stc3xSerialNumber);
    if (error == NO_ERROR)
    {
        Serial.print("# STC3x ID: ");
        Serial.println(stc3xProductId);
        Serial.print("# STC3x Serial: ");
        Serial.println((uint32_t)stc3xSerialNumber);
    }

    // Set Binary Gas to Mode 19 (Low-cross-sensitivity for CO2 in Air)
    error = stc3x_sensor.setBinaryGas(19);
}


void CO2Sensor::update()
{
    // Non-blocking timer: skip unless READ_MS has passed since the last read.
    if (millis() - lastRead < READ_MS)
        return;
    lastRead = millis();

    float co2Pct = 0.0f;    //CO2 percentage
    float stcTemp = 0.0f;   //stc31-c temp, not used
    int16_t error;

    // Read SHT4x for compensation
    error = sht4x_sensor.measureHighPrecision(sht4xTemp, sht4xRh);
    if (error == NO_ERROR)
    {
        stc3x_sensor.setRelativeHumidity(sht4xRh);
        stc3x_sensor.setTemperature(sht4xTemp);
    }

    // Measure gas concentration
    error = stc3x_sensor.measureGasConcentration(co2Pct, stcTemp);
    if (error != NO_ERROR)
    {
        //Keep the last good value and dont print into the CSV stream
        return;
    }

    float co2RawPpm = co2Pct * 10000.0f; //convert percentage into ppm

    //apply calibration equation from chamber tests, dont report below 0 ppm
    co2Ppm = CAL_SLOPE * co2RawPpm + CAL_OFFSET_PPM;
    if (co2Ppm < 0.0f)
        co2Ppm = 0.0f;

    //clear detetction goes off if its below the threhold continously for 10 seconds
    if (co2Pct <= clearThreshold)
    {
        if (!isClearing)
        {
            //First time a sample appears under threshold start 10s timer
            clearStartTime = millis();
            isClearing = true;
        }

        // Check if 10,000 ms (10 seconds) have passed
        if (millis() - clearStartTime >= 10000)
        {
            chamberClear = true;
        }
    }
    else
    {
        // If the CO2 goes above the threshold, reset the timer
        if (isClearing)
        {
            isClearing = false;
            chamberClear = false;
        }
    }

}