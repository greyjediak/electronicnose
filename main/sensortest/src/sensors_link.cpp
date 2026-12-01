// The sensor code lives in main/src/sensors so main.ino can use it too. Arduino
// only compiles .cpp files inside a sketch's own folder, so this test sketch
// pulls them in here (same trick as graphics/src/ui_link.cpp).

#include "../src/sensors/CO2/CO2Sensor.cpp"
#include "../src/sensors/Hydrogen/HydrogenSensor.cpp"
#include "../src/sensors/Acetone/AcetoneSensor.cpp"
#include "../src/sensors/Ethanol/EthanolSensor.cpp"
