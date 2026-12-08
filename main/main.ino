#include "pins.h"   // also fails the build on any pin conflict
#include "src/sensors/CO2/CO2Sensor.h"
#include "src/sensors/Hydrogen/HydrogenSensor.h"
#include "src/sensors/Acetone/AcetoneSensor.h"
#include "src/sensors/Ethanol/EthanolSensor.h"
#include "src/ui/Gfx.h"
#include "src/ui/Button.h"
#include "src/ui/Screens.h"
#include "src/storage/UsbDrive.h"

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
AcetoneSensor acetone;
HydrogenSensor hydrogen;
CO2Sensor co2;
EthanolSensor ethanol(co2); 

// variables for ppm results
float a_ppm = 0.0f;
float h_ppm = 0.0f;
float e_ppm = 0.0f;
float c_ppm = 0.0f;

// acetone value holders
float a_peak_mv = 0.0f;
float a_sum_mv  = 0.0f;
uint32_t a_n    = 0;
bool  a_detected = false;
bool  save_ok    = false;


uint8_t menuIndex = screens::MENU_RECORD;
static const uint32_t HEAT_TIME_MS = 10000; // 10s now
static const uint32_t SENSE_TIME_MS = 20000; // 20s now
static const uint32_t BASELINE_TIME_MS = 15000;
static const uint32_t SAVE_ANIM_MS = 1000;

Button button (PIN_BUTTON, theme::HOLD_MS);

State state_t = IDLE;
State next_state = IDLE;
uint32_t state_start_ms;

bool a_baseline_done = false;
bool h_baseline_done = false;

uint32_t elapsed();

void setup () {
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

    Wire.begin();
    Wire.setClock(I2C_CLOCK_HZ);   // I2C at 400 kHz (supported by every sensor here)
    delay(100);              // give the I2C sensors a moment to finish powering up

    gfx::begin();
    button.begin();
    screens::splash();

    co2.begin();
    hydrogen.begin();
    acetone.begin();
    ethanol.begin();
    Serial.println("ms,temp_C,rh_pct,co2_ppm,h2_ppm,ethanol_ppm,acetone_dV,acetone_present,acetone_ready,chamber_clear");

    next_state = IDLE;
}

void loop() {

    // Check button status
    button.update();

    UsbDrive::poll(); // poll usb changes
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
            // set all outputs to zero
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
            if (elapsed() >= HEAT_TIME_MS) next_state = BASELINING; // go to baselining state
            break;
        case BASELINING:
            if (entering) {
                screens::baselining();
                acetone.startBaseline();
            } 
            hydrogen.update();
            a_baseline_done  = acetone.baselineTick();
            screens::baseliningTick((float)elapsed() / BASELINE_TIME_MS);
            if (a_baseline_done) next_state = SENSING;
            // TODO; add hydrogen baselining functionality to this state
            break;
        case MEM_ACCESS:
            if (entering) screens::memory();
            if (click || hold) next_state = MENU;
            break;
        case PROGRAMMING:
            // 
            break;
        case SENSING: {
            if (entering) {
                screens::sensing(SENSE_TIME_MS / 1000);
                a_peak_mv = 0; a_sum_mv = 0; a_n = 0; a_detected = false;
                a_ppm = 0;
            }
            acetone.update();
            float mv = fabsf(acetone.getDelta()) * 1000.0f;
            if (mv > a_peak_mv) a_peak_mv = mv;
            float ppm = acetone.getPpm();
            if (ppm > a_ppm) a_ppm = ppm;
            a_sum_mv += mv; a_n++;
            if (acetone.isPresent()) a_detected = true;
            screens::sensingTick(elapsed(), SENSE_TIME_MS);
            if (elapsed() >= SENSE_TIME_MS) next_state = MEAS;
            break;
        }
        case MEAS: {
            // highest and average of acetone seen?
            if (entering) screens::metrics();
            screens::Readings r = {};
            r.acetoneMv = a_peak_mv;
            screens::metricsTick(r);
            if (click) next_state = DONE;
            break;
        }
        case DONE:
            if (entering) {
                screens::saving();
                char line[64];
                snprintf(line, sizeof(line), "%lu,%.2f,%.2f,%.2f,%d", millis(), a_peak_mv, a_n ? a_sum_mv / a_n : 0.0f, a_ppm, a_detected);
                save_ok = UsbDrive::appendLine("/acetone.csv", line);
            }
            if (elapsed() < SAVE_ANIM_MS) {
                screens::savingTick((float)elapsed() / SAVE_ANIM_MS);
            } 
            else if (elapsed() < SAVE_ANIM_MS + 50) {
                if (save_ok) screens::done(); else screens::saveFailed(1.0f);
            }
            if (click) next_state = MENU;
            break;
        default:
            next_state = IDLE;
            break;
         // do stuff, idle screen
    }
}

uint32_t elapsed() {return millis() - state_start_ms;}
