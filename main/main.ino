<<<<<<< HEAD

=======
#include "pins.h"   // also fails the build on any pin conflict
>>>>>>> origin/feat/fsm
#include "src/sensors/CO2/CO2Sensor.h"
#include "src/sensors/Hydrogen/HydrogenSensor.h"
#include "src/sensors/Acetone/AcetoneSensor.h"
#include "src/sensors/Ethanol/EthanolSensor.h"

CO2Sensor co2;
EthanolSensor ethanol(co2);
AcetoneSensor acetone;
HydrogenSensor h2;

static const uint32_t PRINT_MS = 1000; // one CSV row per second

void setup()
{
    Serial.begin(115200);

    Wire.begin();
<<<<<<< HEAD
    Wire.setClock(400000);
    delay(100);
=======
    Wire.setClock(I2C_CLOCK_HZ);   // I2C at 400 kHz (supported by every sensor here)
    delay(100);              // give the I2C sensors a moment to finish powering up
>>>>>>> origin/feat/fsm

    warmupDisplay();//needs code
    co2.begin();
    h2.begin();
    acetone.begin();
    ethanol.begin();
<<<<<<< HEAD

    if (Serial)
    {
        Serial.println("ms,temp_C,rh_pct,co2_ppm,h2_raw,h2_volts,h2_ppm,ethanol_ppm,acetone_dV,acetone_present,acetone_ready,chamber_clear");
    }
}


void loop()
{
    // Update sensors
    co2.update();
    h2.update();
    acetone.update();
    ethanol.update();

    static uint32_t lastPrint = 0;

    if (millis() - lastPrint >= PRINT_MS)
    {
        lastPrint = millis();

        // Build the CSV row
        String csvRow;
        csvRow.reserve(128);

        csvRow += String(millis());
        csvRow += ',';

        csvRow += String(co2.getTemperature(), 1);
        csvRow += ',';

        csvRow += String(co2.getHumidity(), 1);
        csvRow += ',';

        csvRow += String(co2.getPpm(), 0);
        csvRow += ',';

        csvRow += String(h2.getRaw(), 2);
        csvRow += ',';

        csvRow += String(h2.getVolts(), 4);
        csvRow += ',';

        csvRow += String(h2.getPpm(), 4);
        csvRow += ',';

        csvRow += String(ethanol.getPpm(), 2);
        csvRow += ',';

        csvRow += String(acetone.getDelta(), 4);
        csvRow += ',';

        csvRow += String(acetone.isPresent() ? 1 : 0);
        csvRow += ',';

        csvRow += String(acetone.isReady() ? 1 : 0);
        csvRow += ',';

        csvRow += String(co2.isChamberClear() ? 1 : 0);

        // Print readings only when USB is connected
        if (Serial)
        {
            Serial.println(csvRow);
        }
=======
    Serial.println("ms,temp_C,rh_pct,co2_ppm,h2_ppm,ethanol_ppm,acetone_dV,acetone_present,acetone_ready,chamber_clear");
    Serial.println("ms,temp_C,rh_pct,co2_ppm,h2_ppm,ethanol_ppm,acetone_dV,acetone_present,acetone_ready,chamber_clear");
}

void loop() {
    menuDisplay();//needs code
    if (buttonpressed){
        //set to next option 0 or 1
        moveHighlight();//move UI highlight to other option
    }
    if (buttonHeld && option == 0){
        displayWarmUp();//need code
        if (warmupdone){
            displayReady();//needs code
            if (button pressed){
                co2.update();
                h2.update();
                acetone.update();
                ethanol.update();

                static uint32_t lastPrint = 0;
                if (millis() - lastPrint >= PRINT_MS) {
                    lastPrint = millis();

                    Serial.print(millis());                       Serial.print(',');
                    Serial.print(co2.getTemperature(), 1);        Serial.print(',');
                    Serial.print(co2.getHumidity(), 1);           Serial.print(',');
                    Serial.print(co2.getPpm(), 0);                Serial.print(',');
                    Serial.print(h2.getPpm(), 2);                 Serial.print(',');
                    Serial.print(ethanol.getPpm(), 2);            Serial.print(',');
                    Serial.print(acetone.getDelta(), 4);          Serial.print(',');
                    Serial.print(acetone.isPresent() ? 1 : 0);    Serial.print(',');
                    Serial.print(acetone.isReady() ? 1 : 0);      Serial.print(',');
                    Serial.println(co2.isChamberClear() ? 1 : 0);
                }
                displayResults();//needs code
                //save results for CSV writing
            }
        }
    }
    if (buttonHeld && option == 1){
        displayDataHandling();
        //DataHandling
>>>>>>> origin/feat/fsm
    }
}

