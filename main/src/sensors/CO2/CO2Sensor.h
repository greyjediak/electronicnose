#ifndef CO2_Sensor_H
#define CO2_Sensor_H

/* Sensirion STC31-C and Rh/T SHT41 sensors */

#include <Arduino.h>
#include <SensirionI2cSht4x.h>
#include <SensirionI2cStc3x.h>

class CO2Sensor {
public: 
    void begin(); //void setup
    void update(); //void loop
    float getPpm() const         { return co2Ppm; }
    bool isChamberClear() const { return chamberClear; } //Return if CO2 is low for 10s straight

    float getTemperature() const { return sht4xTemp; }  //degrees C
    float getHumidity() const    { return sht4xRh; }    // % relative humidity
    

private:
    SensirionI2cStc3x stc3x_sensor;
    SensirionI2cSht4x sht4x_sensor;

    float co2Ppm = 0.0f;

    //calibration from baking soda + 60mL vinegar tests in 6.6 L chamber
    //expected_ppm = CAL_SLOPE * measured_ppm + CAL_OFFSET_PPM  (R^2 = 0.99935)
    //Fitted over roughly 4,000 - 112,500 ppm raw; values outside this are extrapolated.
    static constexpr float CAL_SLOPE = 0.975782f;
    static constexpr float CAL_OFFSET_PPM = 8530.63f;

    //Established first sets of values for the Rh/T sensor for the ethanol sensor
    float sht4xTemp = 25.0f;
    float sht4xRh = 50.0f;

    unsigned long lastRead = 0; //millis() of the last read cycle
    static const unsigned long READ_MS = 250;

    unsigned long clearStartTime = 0; // Stores when the chamber first looked clear
    bool isClearing = false;          // Tracks if we are currently in the 10-second countdown
    bool chamberClear = false;
    float clearThreshold = 0.10;      // Target "clear" ppm/percentage

};


#endif