// UsbDrive lives in main/src/storage so main.ino can use it too. Arduino only
// compiles .cpp files inside a sketch's own folder, so this test sketch pulls
// it in here (same trick as graphics/src/ui_link.cpp).

#include "../src/storage/UsbDrive.cpp"
