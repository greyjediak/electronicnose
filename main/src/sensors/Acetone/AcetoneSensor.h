#ifndef Acetone_Sensor_H
#define Acetone_Sensor_H

#include <Arduino.h>
#include <Adafruit_ADS1X15.h>

class AcetoneSensor
{
public:
    void begin();
    void update();
    void startBaseline();
    bool baselineTick();
    float getPpm() const;

    float getDelta() const  { return lastDelta; }  // volts away from clean-air baseline (signed, raw)
    float getResponse() const { return ACETONE_SIGN * lastDelta; } // volts in the acetone direction (+ = acetone)
    bool  isPresent() const { return present; }    // acetone detected
    bool  isReady() const   { return baseline_done && !calibrating; }
    float getBaseline() const { return baseline; }
    float getThreshold() const { return recommended_thresh; }
    static constexpr unsigned long baselineMs() { return BASELINE_MS + CALIB_MS; } // clean-air average + noise calibration

private:
    Adafruit_ADS1115 ads;

    // Gain setting, can be reduced
    static const adsGain_t GAIN_SETTING = GAIN_FOUR;
    static const unsigned long SAMPLE_MS = 500;    // 2 Hz
    static const unsigned long BASELINE_MS = 5000; // Get baseline for 5 secs

    // ---------------- TUNING ----------------
    // Direction acetone moves delta. We read vdiff = VREF - VRL; acetone lowers Rs, raises VRL,
    // so delta goes NEGATIVE -> -1. If acetone_dV goes POSITIVE when you expose acetone, set +1.
    static constexpr float ACETONE_SIGN = -1.0f;
    static constexpr float NOISE_MULT   = 3.0f;    // threshold = NOISE_MULT x clean-air noise...
    static constexpr float THRESH_MIN_V = 0.005f;  // ...but never below this (5 mV ~ 0.25 ppm)
    // Clean-air drift tracking: while below threshold, baseline follows the reading with this
    // time constant. Long enough that a 20 s breath barely moves it, short enough to follow warm-up drift.
    static constexpr float BASELINE_TAU_MS = 60000.0f;
    static const int CONFIRM_COUNT = 5;   // requires 5 consecutive hits (2.5 s)
    static const int CLEAR_COUNT   = 10;  // 10 consecutive readings below 80% of threshold to clear
    // ----------------------------------------
    float recommended_thresh = THRESH_MIN_V;

    // Baseline variables
    float baseline = 0.0f;      // average clean air voltage
    bool baseline_done = false; // flag to finish baseline step
    float baseline_sum = 0.0f;  // To get baseline average
    int baseline_n = 0;         // To get baseline average

    // Threshold values for calibrating clean air
    bool calibrating = true;
    unsigned long calib_start = 0;
    static const unsigned long CALIB_MS = 10000; // 10 second calib
    float min_delta = 999.0f;
    float max_delta = -999.0f;

    int hitCount = 0;     // number of hits
    bool present = false; // acetone present
    float lastDelta = 0.0f;

    unsigned long t_start = 0; // acetone sampling time start
    unsigned long t_last = 0;  // acetone sampling time last

    int clearCount = 0;

    float readVoltage();
    void resetSession();
};

#endif