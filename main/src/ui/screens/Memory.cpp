// "Get sample from memory": one of the newest saved runs on the USB drive at a
// time, with its peak readings. Click steps to the next older run and wraps
// around; hold goes back. (No Figma frame yet.)
#include "../Screens.h"
#include "../Gfx.h"
#include "../components/ValueFormat.h"

static const int16_t MEM_LEFT  = 20;
static const int16_t MEM_RIGHT = 220;

static void memRow(const char* name, float value, uint8_t decimals, int16_t y)
{
    char v[24];
    fmt::reading(value, decimals, 0.0f, "ppm", v, sizeof(v));
    gfx::textLeft(name, MEM_LEFT, y, theme::FONT_SMALL, theme::TEXT);
    gfx::textRight(v, MEM_RIGHT, y, theme::FONT_SMALL, theme::TEXT);
}

void screens::memory(const SavedSample& s)
{
    gfx::clear();
    const int16_t cx = tft.width() / 2;
    gfx::textCentered("Saved samples", cx, 44, theme::FONT_TITLE, theme::TEXT);

    if (!s.driveOk) {
        gfx::textCentered("USB drive not formatted", cx, 110, theme::FONT_SMALL, theme::WARN);
        gfx::textCentered("Format it as FAT from the PC", cx, 134, theme::FONT_TINY, theme::MUTED);
        gfx::textLeft("Hold to go back", 12, 231, theme::FONT_TINY, theme::MUTED);
        return;
    }
    if (s.shown == 0) {
        gfx::textCentered("No samples yet", cx, 110, theme::FONT_SMALL, theme::MUTED);
        gfx::textLeft("Hold to go back", 12, 231, theme::FONT_TINY, theme::MUTED);
        return;
    }

    char line[40];
    snprintf(line, sizeof(line), "%lu saved in RUNS.CSV", (unsigned long)s.count);
    gfx::textCentered(line, cx, 72, theme::FONT_SMALL, theme::MUTED);

    snprintf(line, sizeof(line), "Run %lu", (unsigned long)s.run);
    gfx::textLeft(line, MEM_LEFT, 104, theme::FONT_BODY, theme::TEXT);
    snprintf(line, sizeof(line), "%u of %u", (unsigned)(s.index + 1), (unsigned)s.shown);
    gfx::textRight(line, MEM_RIGHT, 104, theme::FONT_SMALL, theme::MUTED);

    memRow("Acetone", s.peak.acetonePpm, 2, 132);
    memRow("H2",      s.peak.h2Ppm,      0, 156);
    memRow("CO2",     s.peak.co2Ppm,     0, 180);
    memRow("Ethanol", s.peak.ethanolPpm, 2, 204);

    gfx::textLeft(s.shown > 1 ? "Click: older   Hold: back" : "Hold to go back",
                  12, 231, theme::FONT_TINY, theme::MUTED);
}
