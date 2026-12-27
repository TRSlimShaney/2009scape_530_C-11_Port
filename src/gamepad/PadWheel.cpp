// See PadWheel.h.
#include "gamepad/PadWheel.h"

#include "client/Client.h"
#include <algorithm>
#include <cmath>
#include "platform/Gamepad.h"
#include "client/GameShell.h"
#include "core/Text.h"
#include "gamepad/PadDraw.h"
#include "gamepad/PadFocus.h"

namespace rt4 {

namespace {

using platform::Gamepad;

const double PI = 3.14159265358979;
// by the names of their buttons in the game
const char* const TABS[] = {"Inventory", "Worn Equipment", "Prayer List", "Magic Spellbook", "Combat Styles", "Stats", "Quest List",
                            "Friends List", "Ignore List", "Clan Chat", "Options", "Emotes", "Music Player", "Log Out"};
const int COUNT = (int)(sizeof TABS / sizeof *TABS);

bool s_open = false;
int s_at = -1;

} // namespace

bool PadWheel::active() { return s_open; }

void PadWheel::open() {
    s_open = true;
    s_at = -1;
}

void PadWheel::cancel() { s_open = false; }

int PadWheel::pick(double x, double y, int count) {
    if (x * x + y * y < 0.2) return -1;
    double a = std::atan2(x, y);
    if (a < 0) a += 2 * PI;
    return (int)std::floor(a / (2 * PI) * count + 0.5) % count;
}

void PadWheel::frame() {
    if (!s_open) return;
    const Gamepad::Stick s = Gamepad::leftStick();
    const int at = pick(s.x, s.y, COUNT);
    if (at != -1) s_at = at;  // the last one stays as the stick springs back
    if (Gamepad::held(Gamepad::LT)) return;
    s_open = false;
    if (s_at != -1) PadFocus::openTab(PadDraw::string(TABS[s_at]));
}

void PadWheel::draw() {
    if (!s_open) return;
    const int w = 230, h = 155, x0 = theClient().canvasWidth / 2, y0 = theClient().canvasHeight / 2;
    for (int i = 0; i < COUNT; i++) {
        const double a = i * 2 * PI / COUNT;
        const Text s = PadDraw::string(TABS[i]);
        const int width = PadDraw::textWidth(s) + 14, x = x0 + (int)(std::sin(a) * w) - width / 2, y = y0 - (int)(std::cos(a) * h) - 11;
        PadDraw::fill(x, y, width, 22, i == s_at ? 0xFFC83C : 0x14181C, i == s_at ? 256 : 220);
        PadDraw::frame(x, y, width, 22, i == s_at ? 0xFFFFFF : 0x606468);
        PadDraw::text(s, x + 7, y + 3, i == s_at ? 0x101010 : 0xFFFFFF, i != s_at);
    }
    PadDraw::changed(x0 - w - 60, y0 - h - 14, w * 2 + 120, h * 2 + 28);
}

} // namespace rt4
