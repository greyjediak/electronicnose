#include "pins.h"   // also fails the build on any pin conflict
#include "src/sensors/SensorArray.h"
#include "src/sensors/Session.h"
#include "src/ui/Gfx.h"
#include "src/ui/Button.h"
#include "src/ui/Screens.h"
#include "src/storage/UsbDrive.h"
#include "src/storage/RunLog.h"

enum State : uint8_t {
    IDLE,
    HEATING,
    MENU,
    BASELINING,
    MEM_ACCESS,
    PROGRAMMING,
    SENSING,
    MEAS,
    DONE,
};

// sensors
SensorArray sensors;   // H2, CO2 (+RH/T), ethanol, acetone
Session     session;   // peak / mean of each gas over one breath

uint32_t saved_run = 0;
uint8_t memIndex = 0;
RunLog::Summary memInfo;

uint8_t menuIndex = screens::MENU_RECORD;
static const uint32_t HEAT_TIME_MS = 10000; // NOTE: the acetone sensor estimated heating time is ~5 mins, or when the bridge voltage gets up to ~0.33V
static const uint32_t SENSE_TIME_MS = 90000; // updated for 1.5 minute demo
static const uint32_t SAVE_ANIM_MS = 1000;
static const uint32_t STREAM_MS = 1000;      // one calibration CSV row per second over USB

Button button(PIN_BUTTON, theme::HOLD_MS);

State state_t = IDLE;
State next_state = IDLE;
uint32_t state_start_ms;

uint32_t elapsed();
const char* stateName(State s);
void streamCsv();
screens::Readings toReadings(const GasPpm& p);
uint8_t memCount();
void showMemory();

void setup() {
    UsbDrive::begin();

    Serial.begin(115200);

    uint32_t t0 = millis();
    while (!Serial && (millis() - t0) < 2000)
    {
        delay(10);
    }

    pinMode(PIN_LOAD_SW, OUTPUT);
    digitalWrite(PIN_LOAD_SW, HIGH);
    delay(50);

    // buzzer
    pinMode(PIN_BUZZER, OUTPUT);

    Wire.begin();
    Wire.setClock(I2C_CLOCK_HZ);   // I2C at 400 kHz (supported by every sensor here)
    delay(100);              // give the I2C sensors a moment to finish powering up

    gfx::begin();
    button.begin();
    screens::splash();

    sensors.begin();
    SensorArray::printCsvHeader(Serial);

    next_state = IDLE;
}

void loop() {

    // Check button status
    button.update();

    UsbDrive::poll(); // poll usb changes
    sensors.update(); // every sensor, every state, at its own sample rate
    streamCsv();      // calibration stream over USB serial

    const bool click = button.wasPressed();
    const bool hold  = button.wasHeld();

    //state transition handling
    const bool entering = (next_state != state_t);
    if (entering) {
        state_t = next_state;
        state_start_ms = millis();
    }

    switch (state_t) {
        case IDLE:
            noTone(PIN_BUZZER);
            next_state = MENU;
            break;
        case MENU:
            if (entering) screens::menu(menuIndex);
            // scroll/select options
            if (click) {
                menuIndex = (menuIndex + 1) % screens::MENU_COUNT;
                screens::menuSelect(menuIndex);
            }
            screens::menuHoldTick(button.holdProgress()); // bar loading animation
            // if button held to select an option
            if (hold) {
                next_state = (menuIndex == screens::MENU_RECORD) ? HEATING : MEM_ACCESS;
            }
            break;
        case HEATING:
            if (entering) screens::heating(); // heating screen
            screens::heatingTick((float)elapsed() / HEAT_TIME_MS); // heating spinner progress
            if (elapsed() >= HEAT_TIME_MS)
            {
                tone(PIN_BUZZER, 6000, 150);
                next_state = BASELINING; // go to baselining state
            }
            break;
        case BASELINING:
            if (entering) {
                screens::baselining();
                sensors.startBaseline();
            }
            screens::baseliningTick((float)elapsed() / SensorArray::baselineMs());
            if (sensors.baselineDone()) next_state = SENSING;
            break;
        case MEM_ACCESS:
            if (entering) {
                memInfo = RunLog::summary();
                memIndex = 0;
                showMemory();
            }
            if (click && memCount() > 1) {
                memIndex = (memIndex + 1) % memCount();
                showMemory();
            }
            if (hold) next_state = MENU;
            break;
        case PROGRAMMING:
            //
            break;
        case SENSING:
            if (entering) {
                screens::sensing(SENSE_TIME_MS / 1000);
                session.reset();
            }
            session.add(sensors);
            screens::sensingTick(elapsed(), SENSE_TIME_MS);
            if (elapsed() >= SENSE_TIME_MS)
            {
                tone(PIN_BUZZER, 6000, 150);
                next_state = MEAS;
            }
            break;
        case MEAS:
            // peak of each gas over the breath
            if (entering) screens::metrics();
            screens::metricsTick(toReadings(session.peak));
            if (click) next_state = DONE;
            break;
        case DONE:
            if (entering) {
                screens::saving();
                saved_run = RunLog::save(session);
            }
            if (elapsed() < SAVE_ANIM_MS) {
                screens::savingTick((float)elapsed() / SAVE_ANIM_MS);
            }
            else if (elapsed() < SAVE_ANIM_MS + 50) {
                if (saved_run) screens::done(saved_run); else screens::saveFailed(1.0f);
            }
            if (click) next_state = MENU;
            break;
        default:
            next_state = IDLE;
            break;
    }
}

uint32_t elapsed() {return millis() - state_start_ms;}

// One CSV row per STREAM_MS while USB serial is open (header printed in setup()).
void streamCsv() {
    static uint32_t lastRow = 0;
    if (millis() - lastRow < STREAM_MS) return;
    lastRow = millis();
    if (Serial) sensors.printCsvRow(Serial, stateName(state_t));
}

screens::Readings toReadings(const GasPpm& p) {
    screens::Readings r;
    r.h2Ppm      = p.h2;
    r.co2Ppm     = p.co2;
    r.acetonePpm = p.acetone;
    r.ethanolPpm = p.ethanol;
    return r;
}

uint8_t memCount() {
    return (uint8_t)min(memInfo.runs, (uint32_t)RunLog::RECENT_MAX);
}

void showMemory() {
    screens::SavedSample s = {};
    s.driveOk = memInfo.driveOk;
    s.count   = memInfo.runs;
    s.index   = memIndex;
    s.shown   = memCount();
    RunLog::Sample row;
    if (s.shown && RunLog::recent(memIndex, row)) {
        s.run  = row.run;
        s.peak = toReadings(row.peak);
    } else {
        s.shown = 0;
    }
    screens::memory(s);
}

const char* stateName(State s) {
    switch (s) {
        case IDLE:        return "IDLE";
        case HEATING:     return "HEATING";
        case MENU:        return "MENU";
        case BASELINING:  return "BASELINING";
        case MEM_ACCESS:  return "MEMORY";
        case PROGRAMMING: return "PROGRAMMING";
        case SENSING:     return "SENSING";
        case MEAS:        return "MEAS";
        case DONE:        return "DONE";
    }
    return "?";
}
