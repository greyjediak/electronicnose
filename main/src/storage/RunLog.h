#ifndef ENOSE_RUNLOG_H
#define ENOSE_RUNLOG_H

/* One row per breath in RUNS.CSV on the USB drive (see UsbDrive).
 *
 *   save(session)   appends the session's peak/mean of every gas; writes the
 *                   header first if the file is new. Returns the run number
 *                   (1, 2, ...) or 0 if the save failed.
 *   summary()       is the drive there, and how many runs are saved.
 *   recent(back)    one of the newest RECENT_MAX rows (back 0 = newest), for the memory screen.
 *
 * The column layout lives only in RunLog.cpp (HEADER and save()). */

#include <Arduino.h>
#include "../sensors/Session.h"

namespace RunLog {

constexpr const char* PATH = "/RUNS.CSV";
constexpr uint8_t RECENT_MAX = 10;   // memory screen cycles through this many

struct Summary {
    bool     driveOk;    // FAT filesystem present
    uint32_t runs;       // rows saved so far
};

struct Sample {
    uint32_t run;        // run number from the file
    GasPpm   peak;       // peak ppm of each gas
};

uint32_t save(const Session& s);
Summary  summary();
bool     recent(uint8_t back, Sample& out);   // false if there is no such row

}  // namespace RunLog

#endif
