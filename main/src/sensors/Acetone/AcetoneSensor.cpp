#include "AcetoneSensor.h"
#include <math.h>
#include <Wire.h>
#include "../../../pins.h"

static const float CAL_MV[]  = {0.0f, 10.1f, 18.0f, 32.1f, 45.0f, 68.9f, 123.0f};
static const float CAL_PPM[] = {0.0f, 0.5f, 1.0f, 2.0f, 3.0f, 5.0f, 10.0f};
static const int   CAL_N     = sizeof(CAL_MV) / sizeof(CAL_MV[0]);

float AcetoneSensor::getPpm() const {
  // Only the acetone direction counts, and nothing below the detection threshold.
  float resp = getResponse();
  if (resp < recommended_thresh) return 0.0f;
  float mv = resp * 1000.0f;

  int i = 1;
  while (i < CAL_N - 1 && mv > CAL_MV[i]) i++;

  float t = (mv - CAL_MV[i - 1]) / (CAL_MV[i] - CAL_MV[i - 1]);
  return CAL_PPM[i - 1] + t * (CAL_PPM[i] - CAL_PPM[i - 1]);
}

float AcetoneSensor::readVoltage() {
    int16_t raw = ads.readADC_Differential_0_1(); // ADC Pins 0 and 1 are connected to the TGS
    return ads.computeVolts(raw);
}

void AcetoneSensor::resetSession() {
  t_start = millis();
  t_last = 0;
  baseline = 0.0f; // not used right now
  baseline_done = false;
  baseline_sum = 0.0f;
  baseline_n = 0;

  calibrating = true;
  calib_start = 0;
  min_delta = 999.0f;
  max_delta = -999.0f;

  hitCount = 0;
  clearCount = 0;
  present = false;
  lastDelta = 0.0f;
}

void AcetoneSensor::begin() {
  if (!ads.begin(I2C_ADDR_ADS1115))
  {
    // Error statement for inaccurate ADC
     Serial.println(F("# ADS1115 not found. Check wiring/address."));
    while(1) {} // Stay here till the ADC is found
  }

  ads.setGain(GAIN_SETTING); // set the ADC gain
}

void AcetoneSensor::startBaseline() {
  Serial.println(F("# Starting baseline, Keep sensor in clean air."));
  resetSession();
}

bool AcetoneSensor::baselineTick() {
  unsigned long t_now = millis();

  if (t_now - t_last < SAMPLE_MS) return isReady();
  t_last = t_now;
  float vdiff = -readVoltage();

  if(!baseline_done)
  {
    baseline_sum += vdiff;
    baseline_n++;

    if (t_now - t_start >= BASELINE_MS) // If baseline time read is done
    {
      baseline = baseline_sum / (float)baseline_n; //Compute average of voltage points
      baseline_done = true; // Set baseline flag to true
      Serial.print(F("# BASELINE = "));
      Serial.println(baseline, 4);
    }
    return false;
  }

  float delta = vdiff - baseline;
  lastDelta = delta;

  if (calibrating)
  {
    if(calib_start == 0) calib_start = millis();
    if(delta < min_delta) min_delta = delta;
    if(delta > max_delta) max_delta = delta;

    //String msg = String(t_now - t_start) + "ms," + String(vdiff, 4) + ",0,BASE";
    //sendLine(msg);

    if (millis() - calib_start >= CALIB_MS)
    {
      calibrating = false; // Calibrating complete

      recommended_thresh = max(fabs(min_delta), fabs(max_delta)) * NOISE_MULT;
      if (recommended_thresh < THRESH_MIN_V) recommended_thresh = THRESH_MIN_V;

      Serial.print(F("# calibration complete, noise(mV) = "));
      Serial.print(max(fabs(min_delta), fabs(max_delta)) * 1000.0f, 2);
      Serial.print(F(", threshold(mV) = "));
      Serial.println(recommended_thresh * 1000.0f, 2);
      //msg = "CALIBRATION COMPLETE. Min delta: " + String(min_delta, 8) +
      //"Max delta " + String(max_delta, 8) +
      //Serial.print("Center offset: "); Serial.println(center, 8);
      //"New baseline: " + String(baseline, 8) +
      //Serial.print("Spread: "); Serial.println(spread, 8);
      //"Recommended threshold is " + String(recommended_thresh, 6);

    }
  }
  return isReady();
}


void AcetoneSensor::update() {
  if (!isReady()) return;

  unsigned long t_now = millis();
  if (t_now - t_last < SAMPLE_MS) return;
  t_last = t_now;

  float vdiff = readVoltage() * -1;

  // DETECTION Phase - Baseline done
  float delta = vdiff - baseline; // in clean air it should be 0
  lastDelta = delta;

  const float resp = ACETONE_SIGN * delta;       // + = toward acetone
  const float CLEAR_THRESH = recommended_thresh * 0.8f;

  // Rolling clean-air baseline: follow slow drift (either direction) while no acetone is seen.
  if (!present && resp < CLEAR_THRESH)
  {
    baseline += (vdiff - baseline) * ((float)SAMPLE_MS / BASELINE_TAU_MS);
  }

  // Only a move in the acetone direction counts as a hit
  if (resp > recommended_thresh)
  {
    hitCount++; // increment number of hits taken
  }
  else
  {
    hitCount = 0;
  }

  if(!present && hitCount >= CONFIRM_COUNT)
  {
    present = true; // update state
    clearCount = 0;
    Serial.println(F("# ACETONE DETECTED"));

  }

  // Hysteresis
  if (present)
  {
    if (resp < CLEAR_THRESH) clearCount++;
    else clearCount = 0;

    if (clearCount >= CLEAR_COUNT)
    {
      present = false;
      clearCount = 0;
      Serial.println(F("# ACETONE CLEARED"));
    }
  }

}