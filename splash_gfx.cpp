// The splash screen of the graphical menu
#include "menu_gfx.h"
#if FRENS_GFX_MENU
#include "splash_picture.h"
#include "repo_code.h"

void splashPage(MenuGfx::Splash &page)
{
    static const MenuGfx::Credit credits[] = {
        {"Based on", "MAME, D. Olafson"},
        {nullptr, "Quench, S. Humbert"},
        {"68000", "Karl Stenerud"},
        {"Z80", "J. Buchmueller, A. Holub"},
        {"YM3812", "M. Okazaki, G. Sanderson"},
        {"Pico port", "@frenskefrens"},
        {"HDMI driver", "fliperama86"},
        {"NES/WII controllers", "@PaintYourDragon"},
        {nullptr, "@adafruit"},
    };
    page.picture = &splashPicture;
    page.clip = &splashPictureClip;
    page.title = "Pico-Toaplan";
    page.subtitle = "Toaplan arcade games";
    page.credits = credits;
    page.creditCount = sizeof(credits) / sizeof(credits[0]);
    page.link = "github.com/PicoPlus-devel/pico-toaplan";
    page.repo = &repoCode;
}
#endif
