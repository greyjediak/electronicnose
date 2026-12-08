#include "RunLog.h"
#include "UsbDrive.h"
#include <stdlib.h>
#include <string.h>

namespace {

const char* const HEADER =
    "run,acetone_peak_ppm,acetone_peak_mV,acetone_mean_mV,acetone_detected,"
    "h2_peak_ppm,h2_mean_ppm,co2_peak_ppm,co2_mean_ppm,ethanol_peak_ppm,ethanol_mean_ppm";

// Column positions read back by summary(); keep in step with HEADER.
enum Col { C_RUN = 0, C_ACETONE = 1, C_H2 = 5, C_CO2 = 7, C_ETHANOL = 9 };

// Pointer to the start of column `col` in a CSV row, or nullptr if the row is shorter.
const char* field(const char* row, int col) {
    for (int i = 0; i < col; i++) {
        row = strchr(row, ',');
        if (!row) return nullptr;
        row++;
    }
    return row;
}

float fieldF(const char* row, int col) {
    const char* p = field(row, col);
    return p ? (float)strtod(p, nullptr) : 0.0f;
}

// Run number of the last row, 0 if the file is missing, empty or only has the header.
uint32_t lastRunNumber(uint32_t* lines) {
    char last[160];
    *lines = UsbDrive::lastLine(RunLog::PATH, last, sizeof(last));
    return *lines ? strtoul(last, nullptr, 10) : 0;   // "run,..." header parses as 0
}

}  // namespace

namespace RunLog {

uint32_t save(const Session& s) {
    if (!UsbDrive::isFormatted()) return 0;

    uint32_t lines;
    const uint32_t run = lastRunNumber(&lines) + 1;
    if (lines == 0 && !UsbDrive::appendLine(PATH, HEADER)) return 0;

    const GasPpm mean = s.mean();
    char row[160];
    const int len = snprintf(row, sizeof(row), "%lu,%.2f,%.2f,%.2f,%d,%.1f,%.1f,%.0f,%.0f,%.2f,%.2f",
             (unsigned long)run,
             s.peak.acetone, s.acetonePeakMv, s.acetoneMeanMv(), s.acetoneDetected ? 1 : 0,
             s.peak.h2, mean.h2, s.peak.co2, mean.co2, s.peak.ethanol, mean.ethanol);
    if (len <= 0 || len >= (int)sizeof(row)) return 0;   // never write a cut-off row

    return UsbDrive::appendLine(PATH, row) ? run : 0;
}

Summary summary() {
    Summary out = {};
    out.driveOk = UsbDrive::isFormatted();
    if (!out.driveOk) return out;

    char last[160];
    const uint32_t lines = UsbDrive::lastLine(PATH, last, sizeof(last));
    out.runs = lines ? lines - 1 : 0;                  // minus the header
    return out;
}

bool recent(uint8_t back, Sample& out) {
    out = {};
    if (back >= RECENT_MAX) return false;

    char row[160];
    const uint32_t lines = UsbDrive::lineFromEnd(PATH, back, row, sizeof(row));
    if (lines == 0 || back >= lines - 1) return false; // past the header

    out.run = strtoul(row, nullptr, 10);
    if (!out.run) return false;
    out.peak.acetone = fieldF(row, C_ACETONE);
    out.peak.h2      = fieldF(row, C_H2);
    out.peak.co2     = fieldF(row, C_CO2);
    out.peak.ethanol = fieldF(row, C_ETHANOL);
    return true;
}

}  // namespace RunLog
