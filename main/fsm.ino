#include "pins.h"   // also fails the build on any pin conflict
#include "src/sensors/CO2/CO2Sensor.h"
#include "src/sensors/Hydrogen/HydrogenSensor.h"
#include "src/sensors/Acetone/AcetoneSensor.h"
#include "src/sensors/Ethanol/EthanolSensor.h"
#include "ui/Gfx.h"
#include "ui/Button.h"
#include "ui/Screens.h"
#include "src/UsbDrive.h"

enum State : uint8_t {
    IDLE,
    HEATING,
    MENU,
    BASELINING,
    MEM_ACCESS,
    PROGRAMMING, //     needed?
    SENSING,
    MEAS,
    DONE,
    
} state_t;

// sensors 
AcetoneSensor acetone;
HydrogenSensor hydrogen;
CO2Sensor co2;
EthanolSensor ethanol(co2); // TODO; make sure this is correct

// variables for ppm results
float a_ppm = 0.0f;
float h_ppm = 0.0f;
float e_ppm = 0.0f;
float c_ppm = 0.0f;


static const uint32_t HEAT_TIME_MS = 10000; // 10s now
static const uint32_t SENSE_TIME_MS = 20000; // 20s now

Button button (PIN_BUTTON, theme::HOLD_MS);
State state_t = IDLE;
State next_state;
uint32_t time_now_ms = millis();
uint32_t time_prev_ms;

bool a_baseline_done = false;
bool h_baseline_done = false;

void setup () {
    UsbDrive::begin();

    Serial.begin(115200);

    uint32_t t0 = millis();
    while (!Serial && (millis() - t0) < 2000)
    {
        delay(10);
    }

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
    //time
    time_now_ms = millis();
    time_prev_ms = time_now_ms;
    //switch states
    state_t = next_state;
    switch (state_t) {
        case IDLE:
            // set all outputs to zero
            next_state = MENU;
        case MENU:
            uint8_t menuIndex = screens::MENU_RECORD;
            screens::menu(menuIndex);
            // option select
            if (hold) {
                if (menuIndex == screens::MENU_RECORD ? next_state = HEATING : next_state = MEM_ACCESS);
                else  screens::menu(screens::MENU_COUNT);
                return;
            }
            // scroll/select options
            if (click) {
                menuIndex = (menuIndex + 1) % screens::MENU_COUNT;
                screens::menuSelect(menuIndex);
            }
            screens::menuHoldTick(button.holdProgress());
            break;
        case HEATING:
            while (time_now_ms - time_prev_ms < HEAT_TIME_MS)
            {
                screens::heating();
            }
            next_state = BASELINING;
            break;
        case BASELINING:
            screens::baselining();
            acetone.begin();
            float a_baseline = acetone.baseline(false); // what
            //float h_baseline
            next_state = SENSING;
            break;
        case MEM_ACCESS:
            
        case PROGRAMMING:
            // 
        case SENSING:
            acetone.update();
        case MEAS:
            // highest and average of acetone seen?
        case DONE:
            screens::done();
            screens::saving();
            if (UsbDrive.sizeKB() > 1024)
            {
                screens::saveFailed();
            }
            next_state = MENU;
        default:
            next_state = IDLE;
         // do stuff, idle screen
    }
}