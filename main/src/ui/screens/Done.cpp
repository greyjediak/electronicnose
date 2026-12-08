// Done: "Done!" + full green bar. Figma: figma/done.png
#include "../Screens.h"
#include "../components/ProgressBar.h"

static ProgressBar doneBar(19, 129, 202, 17, theme::GOOD);

void screens::done(uint32_t run)
{
    gfx::clear();
    gfx::textCentered("Done!", tft.width() / 2, 104, theme::FONT_BIG, theme::TEXT);
    doneBar.draw(1.0f);
    if (run) {
        char msg[32];
        snprintf(msg, sizeof(msg), "Saved as run %lu", (unsigned long)run);
        gfx::textCentered(msg, tft.width() / 2, 176, theme::FONT_SMALL, theme::MUTED);
    }
}
