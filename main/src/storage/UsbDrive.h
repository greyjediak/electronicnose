// =====================================================================
//  UsbDrive -- exposes the XIAO's 2 MB QSPI flash as a USB thumb drive
//  (shows up in File Explorer) while Serial (CDC) keeps working.
//  The firmware writes CSV files to the same FAT filesystem.
//
//  Rule: the PC and the firmware must not write at the same time.
//  appendLine()/format() take the drive "offline" to the PC for the
//  few ms they take, so Windows re-reads it afterwards.
//
//  Designed to be lifted into main/src/storage/ unchanged.
// =====================================================================
#ifndef USB_DRIVE_H
#define USB_DRIVE_H

#include <Arduino.h>

namespace UsbDrive {
    bool begin();
    bool isFormatted(); // True once a FAT filesystem is present (format() if not).
    bool format(Print* log = nullptr);// ERASES the whole flash and creates an empty FAT filesystem.
    bool appendLine(const char* path, const char* line); // Append one line (newline added) to a file, creating it if needed.
    bool exists(const char* path); // True if path exists.
    uint32_t lastLine(const char* path, char* buf, size_t n); // Copies the last non-empty line into buf; returns how many non-empty lines the file has (0 if missing).
    constexpr uint8_t LINE_BACK_MAX = 16;
    uint32_t lineFromEnd(const char* path, uint8_t back, char* buf, size_t n); // Like lastLine(), but `back` lines up from the end (0 = last, < LINE_BACK_MAX).
    void list(Print& out); // Print the root directory listing (name + size) to out.
    void poll(); // Call from loop(): picks up changes the PC made (e.g. deleted files).
    uint32_t sizeKB();
}

#endif
