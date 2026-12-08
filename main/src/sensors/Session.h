#ifndef ENOSE_SESSION_H
#define ENOSE_SESSION_H

/* Peak and mean of every gas over one breath (the SENSING state).
 * reset() on entering SENSING, add() every loop while sensing. */

#include "SensorArray.h"

struct Session {
    GasPpm   peak;
    GasPpm   sum;
    uint32_t n;
    float    acetonePeakMv;
    float    acetoneSumMv;
    bool     acetoneDetected;

    void reset();
    void add(const SensorArray& s);
    GasPpm mean() const;
    float  acetoneMeanMv() const { return n ? acetoneSumMv / n : 0.0f; }
};

#endif
