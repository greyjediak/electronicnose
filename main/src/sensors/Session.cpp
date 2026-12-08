#include "Session.h"

void Session::reset()
{
    peak = {};
    sum  = {};
    n = 0;
    acetonePeakMv = 0.0f;
    acetoneSumMv  = 0.0f;
    acetoneDetected = false;
}

void Session::add(const SensorArray& s)
{
    const GasPpm p = s.ppm();
    peak.h2      = max(peak.h2,      p.h2);
    peak.co2     = max(peak.co2,     p.co2);
    peak.acetone = max(peak.acetone, p.acetone);
    peak.ethanol = max(peak.ethanol, p.ethanol);

    sum.h2 += p.h2;  sum.co2 += p.co2;  sum.acetone += p.acetone;  sum.ethanol += p.ethanol;
    n++;

    const float mv = s.acetoneMv();
    acetonePeakMv = max(acetonePeakMv, mv);
    acetoneSumMv += mv;
    if (s.acetonePresent()) acetoneDetected = true;
}

GasPpm Session::mean() const
{
    if (!n) return {};
    return { sum.h2 / n, sum.co2 / n, sum.acetone / n, sum.ethanol / n };
}
