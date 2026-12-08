#ifndef H2_Sensor_H
#define H2_Sensor_H

#include <Arduino.h>
#include "../../../pins.h"

class HydrogenSensor {
    public:
    void begin();
    void update();
    void zero();   // clean-air reference = current average voltage (same as sending 'z')

    float getPpm() const { return ppm; }
    float getVolts() const { return avgVolts; }
    float getRaw() const { return avgRaw; }

    private: 
    static const uint8_t  ANALOG_PIN       = PIN_H2_ANALOG;  // set in main/pins.h
    static constexpr float    VREF_VOLTS       = 3.3f;   // Defining vref
    static const uint8_t  ADC_BITS         = 12;     // Defining our ADC bit resolution
    static const uint32_t  SAMPLE_MS  = 2;       // one ADC sample every 2 ms
    static const uint32_t  AVG_SAMPLES = 500;    // 500 x 2 ms = ~1 s moving average

    /*static const uint32_t PRINT_PERIOD_MS  = 200;    // Defining the rate that we want to refresh at
    static const uint32_t runtime = 500; */

    uint32_t ADC_MAX = (1UL << ADC_BITS) - 1UL; //Defining the max reading from our adc
 
    uint32_t samples[AVG_SAMPLES] = {0};
    uint32_t sum = 0;
    uint32_t idx = 0;
    uint32_t lastSampleMs = 0;


    float reference = 1.55f; //change, initially 1.55, then 1.32, maybe 0.00
    float avgRaw = 0.0f;
    float avgVolts = 0.0f;
    float ppm = 0.0f;

    float VoltsToPPM(float Volts, float reference) const;
    float rawToVolts(float raw) const;
};

#endif