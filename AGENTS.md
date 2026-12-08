## FOR AGENTS 

If any AI agent is assigned to generate code or alter code: please follow these instructions;

This file lives in the repo root (electronicnose/). All paths below are relative to it.

If asked to make any git commands, ALWAYS push to the user's branch and NEVER push to main.
main will be merged via admin through pull requests.

This project consists of .ino files for a hobbyist electronic nose. The code should be well 
structured, compartamentalize as much as possible into other functions or files and have 
appropriate actions be called within the main loop(). 

The microcontroller used is the Xiao Seeed nRF52480 Plus. NOT the Sense. 
Sensors used:

Hydrogen: Sensiron SGX-H2-1000. This sensor operates with low/almost no current, takes a rolling average of clean air/baseline and computes any other sensing function with it. NOTE: 
Acetone sensor does something similar, their numbers should agree in some way.

Carbon Dioxide: STC31-C

Ethanol: SGP-40

RH/T Sensor:

Acetone: TGS1820 - similar to the hydrogen sensor: computes rolling average, uses as baseline. Wheatstone measuring circuit exactly like the one found in datasheet. Please refere
to https://www.figarosensor.com/product/entry/tgs1820.html for any sensor info.


AGENTS: please update with any architecture decisions or things that should be committed
to memory.

### Build toolchain / display (added 2026-11-12)
- Builds use arduino-cli (no Arduino IDE). FQBN: Seeeduino:nrf52:xiaonRF52840Plus. Each sketch
  folder has a sketch.yaml with default_fqbn/default_port so `arduino-cli compile`/`upload` need no flags.
- Seeed nRF52 core 1.1.12 does not quote -I{build.source.path}; paths with spaces fail to build.
  Fixed per-machine with platform.local.txt in the core folder (Arduino15/packages/Seeeduino/hardware/nrf52/1.1.12).
- ALL pins (sensors, display, buttons, buzzer) and the ADS1115 I2C address live in main/pins.h.
  Never hard-code pins elsewhere; include pins.h by relative path. main.ino static_asserts pin conflicts.
- Display: ST7789 SPI TFT via Adafruit_ST7789 + Adafruit_GFX. Panel settings (size/rotation/invert)
  in main/graphics/display_config.h. HW SPI: SCK=D8, MOSI=D10. D0/A0 = H2 sensor, D4/D5 = I2C.
- USB: the 2 MB QSPI flash is exposed as a FAT USB drive (File Explorer) alongside Serial/CDC,
  via TinyUSB MSC + Adafruit_SPIFlash + SdFat (all bundled with the Seeed core). Module:
  main/src/storage/UsbDrive.* (test sketch: main/usbdrive pulls the .cpp in via
  usbdrive/src/usbdrive_link.cpp, like graphics/src/ui_link.cpp). Firmware writes go through UsbDrive,
  which hides the drive from the PC during writes. NOTE: the sarah branch DataLogger writes raw
  (non-FAT) data to the same flash -- the two can't coexist; team to pick one.
- QSPI flash chip is a Puya P25Q16H (JEDEC 0x856015), NOT in Adafruit_SPIFlash's built-in list:
  flash.begin() must get it explicitly -- flash.begin(&P25Q16H, 1) with a SPIFlash_Device_t defined
  in UsbDrive.cpp. Without it flash.begin() fails, the USB drive never enumerates (only CDC shows
  up), and size reads 0. SdFat's FatFormatter refuses volumes <= 6 MB ("Card is too small"), so
  format the 2 MB drive from Windows (File system: FAT -> FAT12). SdFat reads/writes FAT12 fine.
  Reflashing firmware does not erase the QSPI flash, so files survive uploads.
- Figma PNG exports go in main/graphics/assets/; tools/png2rgb565.py generates images.h (RGB565).
  Loading wheels are animated in code, not stored as frames.
- Declare enums/types before the first function in .ino files (Arduino auto-prototypes).
- UI code lives in main/src/ui (shared by main.ino): Theme.h (colors/fonts/layout), Gfx.* (tft +
  helpers), Button.* (debounced press/hold), Screens.h + screens/<Name>.cpp (one file per screen:
  name() = full draw on entry, nameTick() = partial redraw each loop). gfx::image(name) can still
  draw a converted PNG from graphics/assets/, but no screen uses one now.
  Screens follow the team's Figma (references in main/graphics/figma/, NOT compiled; all screens
  are drawn in code -- decided 2026-11-20 for flash + editability). Layers: Gfx (primitives incl.
  anti-aliased gfx::bar / gfx::ringSegment) -> components/ (ProgressBar, Ring, MenuList,
  MetricRow, RangeLegend, ValueFormat) -> screens/ (Splash, Menu, Heating, Baselining, Sensing,
  Metrics, Saving, SaveFailed, Done, Memory; each file holds its own Figma-measured positions).
  Number display policy (commas, "< floor", "123k") lives only in components/ValueFormat.*;
  metric ranges in screens/Metrics.cpp are placeholders for the sensor team.
  UI flow = state diagram IDLE -> HEATING -> BASELINING -> SENSING -> MEASURING -> DONE -> IDLE,
  plus MENU/MEMORY. One button: click = navigate/continue, hold 3 s (theme::HOLD_MS) = select/cancel.
  main/graphics/graphics.ino is a LCD+button test harness; graphics/src/ui_link.cpp #includes the
  shared .cpp files, so file-level static names in screens must be unique (prefix them).
- Include paths in sketch subfolders are resolved against the SKETCH folder (-I{build.source.path}),
  e.g. graphics/src/ui_link.cpp uses "../src/ui/...", not "../../src/ui/...".
- Display: rev A PCB ties TCS to GND and the ST7789 never initialised that way (SPI_MODE3 didn't
  help). Rev B routes TCS to D2 (PIN_TFT_CS). Button moved to a bottom pad on rev B.
- Required sketchbook libraries (arduino-cli lib install): "Sensirion I2C STC3x" (1.x), "Sensirion I2C SHT4x" (1.x),
  "Sensirion I2C SGP40" (0.1.0), Adafruit ADS1X15, Adafruit GFX, Adafruit ST7735 and ST7789. SHT4x/STC3x use the
  1.x API: class names are SensirionI2cXxx (lowercase c) and begin() needs an address (e.g. SHT41_I2C_ADDR_44).
  SGP40 0.1.0 still uses SensirionI2CSgp40 (capital C).
- Branches (2026-11-19): lcd-setup = display/UI; usb-drive = USB MSC drive (main + the 2 USB commits);
  ui-state-machine = main.ino state machine on top of lcd-setup; sarah = sensors + DataLogger + CSV.
  CO2/Ethanol fixes on lcd-setup are byte-identical to sarah's so they merge cleanly; main.ino WILL
  conflict between sarah and ui-state-machine (logging loop vs state machine) -- merge by hand.
  Update 2026-12-01: sarah and feat/fsm are merged into main (PRs #8-#10). fix/main_sketch moves
  the old logger main.ino to main/sensortest/ and makes the state machine main/main.ino; when
  merging main into a branch, keep the state machine in main/main.ino and port any logger
  changes to sensortest/sensortest.ino instead.
- PowerShell 5.1 Set-Content -Encoding utf8 writes a BOM; use [IO.File]::WriteAllText with
  UTF8Encoding($false) or the Edit tool when touching source files.
- Sketches (2026-12-01): main/main.ino = state machine (was fsm.ino). main/sensortest/sensortest.ino
  = plain all-sensor CSV logger over Serial (1 row/s, no screens/button) for bench testing; it pulls
  the sensor .cpp files in via sensortest/src/sensors_link.cpp. Never put two .ino files with
  setup()/loop() in the same folder -- Arduino concatenates them into one sketch.
- Desktop UI simulator (2026-12-01): main/sim/ compiles the real src/ui code + Adafruit_GFX with
  g++ (MSYS2 ucrt64) against stub headers (sim/stubs/: fake Arduino.h/String, ST7789 = RAM
  framebuffer) and records a video with ffmpeg: `sh main/sim/make_video.sh`. sim.cpp mirrors
  main.ino's state machine with a scripted button + fake sensor values on a virtual clock -- keep
  it in sync when main.ino's flow changes. Not compiled by Arduino (outside src/).
- Rev B board bring-up (2026-12-03): Seeed core 1.1.12's XIAO nRF52840 Plus variant has D17 and
  D19 SWAPPED vs Seeed's official pinout (core D17 -> P1.07, D19 -> P1.03; official D17 = P1.03).
  The button sits on the D17 pad (P1.03), so pins.h uses PIN_BUTTON = D19. D11-D16, D18 match.
  Load switch U2 (TPS22919, ON = D7) is unpopulated and bridged on rev B, so the sensor 3.3V rail
  is always on; firmware still drives D7 HIGH for boards that have U2. Buzzer U11 (CPT-7502,
  external-drive piezo, 6 kHz resonant) is on D2: tone(PIN_BUZZER, 6000).
  Test sketches live in main/peripherals/ (each its own sketch, outside src/ so main.ino never
  compiles them): i2cscan (I2C bus + pin continuity check), lcdtest (TFT chip-select finder),
  buttontest (back-pad button finder + buzzer). They include pins.h as "../../pins.h".
- Sensors in main.ino (2026-12-07): main.ino talks to src/sensors/SensorArray.* (owns CO2+SHT41, H2,
  ethanol, acetone; update() every loop in EVERY state; ppm() -> GasPpm for the UI) and
  src/sensors/Session.* (peak/mean per gas over SENSING). The metrics screen shows the session PEAK
  ppm of each gas (screens::Readings.acetonePpm -- acetone is shown in ppm now, not mV).
  For calibration, main.ino streams one CSV row/s over USB serial in every state, with a "state"
  column (header in SensorArray::printCsvHeader). Keep that stream until calibration is finished.