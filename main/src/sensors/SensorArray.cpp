#include "SensorArray.h"

void SensorArray::begin()
{
    co2.begin();
    hydrogen.begin();
    acetone.begin();
    ethanol.begin();
}

void SensorArray::update()
{
    co2.update();          // also refreshes temp/RH used by ethanol
    hydrogen.update();
    ethanol.update();

    if (acetone.isReady()) acetone.update();
    else if (acetoneBaselining && acetone.baselineTick())
    {
        // acetone baseline just finished: zero H2 and ethanol in the same clean air
        hydrogen.zero();
        ethanol.baseline();
    }
}

void SensorArray::startBaseline()
{
    acetone.startBaseline();
    acetoneBaselining = true;
}

GasPpm SensorArray::ppm() const
{
    GasPpm p;
    p.h2      = hydrogen.getPpm();
    p.co2     = co2.getPpm();
    p.acetone = acetone.isReady() ? acetone.getPpm() : 0.0f;
    p.ethanol = ethanol.getPpm();
    return p;
}

void SensorArray::printCsvHeader(Print& out)
{
    out.println(F("ms,state,temp_C,rh_pct,co2_ppm,h2_raw,h2_volts,h2_ppm,ethanol_ppm,"
                  "acetone_dV,acetone_ppm,acetone_present,acetone_ready,chamber_clear,acetone_baseline_V,acetone_thresh_mV"));
}

void SensorArray::printCsvRow(Print& out, const char* state) const
{
    char row[200];
    snprintf(row, sizeof(row), "%lu,%s,%.1f,%.1f,%.0f,%.2f,%.4f,%.4f,%.2f,%.4f,%.2f,%d,%d,%d,%.4f,%.2f",
             (unsigned long)millis(), state,
             co2.getTemperature(), co2.getHumidity(), co2.getPpm(),
             hydrogen.getRaw(), hydrogen.getVolts(), hydrogen.getPpm(),
             ethanol.getPpm(),
             acetone.getDelta(), acetone.getPpm(),
             acetone.isPresent() ? 1 : 0, acetone.isReady() ? 1 : 0,
             co2.isChamberClear() ? 1 : 0, acetone.getBaseline(), acetone.getThreshold() * 1000.0f);
    out.println(row);
}
