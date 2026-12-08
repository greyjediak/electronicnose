#ifndef ENOSE_SENSOR_ARRAY_H
#define ENOSE_SENSOR_ARRAY_H

/* All four gas sensors (+ the SHT41 RH/T inside CO2Sensor) behind one object.
 *
 *   update()        call every loop(); each sensor keeps its own sample rate.
 *                   Acetone only runs its baseline after startBaseline(), and
 *                   only reports ppm once that baseline is done (isReady()).
 *   ppm()           latest concentration of every gas, ready for the UI.
 *   printCsvRow()   one calibration row over USB serial (see printCsvHeader). */

#include <Arduino.h>
#include "CO2/CO2Sensor.h"
#include "Hydrogen/HydrogenSensor.h"
#include "Acetone/AcetoneSensor.h"
#include "Ethanol/EthanolSensor.h"

struct GasPpm {
    float h2;
    float co2;
    float acetone;
    float ethanol;
};

class SensorArray {
public:
    void begin();
    void update();

    void startBaseline();                          // acetone clean-air baseline + noise calibration; H2 zeroed at the end
    bool baselineDone() const { return acetone.isReady(); }
    static constexpr uint32_t baselineMs() { return AcetoneSensor::baselineMs(); }

    GasPpm ppm() const;
    float  acetoneMv() const { return max(0.0f, acetone.getResponse()) * 1000.0f; } // acetone direction only
    bool   acetonePresent() const { return acetone.isPresent(); }

    static void printCsvHeader(Print& out);
    void printCsvRow(Print& out, const char* state) const;

private:
    CO2Sensor      co2;
    EthanolSensor  ethanol{co2};                   // borrows temp/RH from the SHT41
    HydrogenSensor hydrogen;
    AcetoneSensor  acetone;

    bool acetoneBaselining = false;
};

#endif
