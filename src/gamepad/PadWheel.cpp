// See PadWheel.h.
#include "gamepad/PadWheel.h"

#include "client/Client.h"
#include <algorithm>
#include <cmath>
#include "platform/Gamepad.h"
#include "client/GameShell.h"
#include "config/ConsoleProfile.h"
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
int count() { return (int)(sizeof TABS / sizeof *TABS) - (ConsoleProfile::isOn() ? 1 : 0); }  // a console logs out from the port's menu

} // namespace

struct PadWheel::Hidden {
    bool open = false;
    int at = -1;
};

namespace {

typedef PadWheel::Hidden Hidden;

} // namespace

PadWheel::PadWheel(Client& client) : client_(client), hidden(new Hidden()) {}
PadWheel::~PadWheel() = default;

bool PadWheel::active() { Hidden& my = *hidden; return my.open; }

void PadWheel::open() {
    Hidden& my = *hidden;
    my.open = true;
    my.at = -1;
}

void PadWheel::cancel() { Hidden& my = *hidden; my.open = false; }

int PadWheel::pick(double x, double y, int count) {
    if (x * x + y * y < 0.2) return -1;
    double a = std::atan2(x, y);
    if (a < 0) a += 2 * PI;
    return (int)std::floor(a / (2 * PI) * count + 0.5) % count;
}

void PadWheel::frame() {
    Hidden& my = *hidden;
    if (!my.open) return;
    const Gamepad::Stick s = Gamepad::leftStick();
    const int at = pick(s.x, s.y, count());
    if (at != -1) my.at = at;  // the last one stays as the stick springs back
    if (Gamepad::held(Gamepad::LT)) return;
    my.open = false;
    if (my.at != -1) client_.padFocus.openTab(PadDraw::string(TABS[my.at]));
}

void PadWheel::draw() {
    Hidden& my = *hidden;
    if (!my.open) return;
    const int w = 230, h = 155, x0 = client_.canvasWidth / 2, y0 = client_.canvasHeight / 2;
    for (int i = 0; i < count(); i++) {
        const double a = i * 2 * PI / count();
        const Text s = PadDraw::string(TABS[i]);
        const int width = PadDraw::textWidth(client_, s) + 14, x = x0 + (int)(std::sin(a) * w) - width / 2, y = y0 - (int)(std::cos(a) * h) - 11;
        PadDraw::fill(client_, x, y, width, 22, i == my.at ? 0xFFC83C : 0x14181C, i == my.at ? 256 : 220);
        PadDraw::frame(client_, x, y, width, 22, i == my.at ? 0xFFFFFF : 0x606468);
        PadDraw::text(client_, s, x + 7, y + 3, i == my.at ? 0x101010 : 0xFFFFFF, i != my.at);
    }
    PadDraw::changed(client_, x0 - w - 60, y0 - h - 14, w * 2 + 120, h * 2 + 28);
}

} // namespace rt4
