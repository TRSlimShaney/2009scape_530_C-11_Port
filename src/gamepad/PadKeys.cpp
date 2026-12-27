// See PadKeys.h.
#include "gamepad/PadKeys.h"

#include <cstdint>
#include <string>

#include "platform/Overlay.h"
#include "client/Client.h"
#include "client/GameShell.h"
#include "core/Text.h"
#include "gamepad/PadDraw.h"
#include "ui/Keyboard.h"

namespace rt4 {

const int PadKeys::ROWS;
const int PadKeys::COLUMNS;

namespace {

using platform::Gamepad;
using platform::Overlay;

const char* const LOWER[] = {"1234567890", "qwertyuiop", "asdfghjkl'", "zxcvbnm,.?"};
const char* const UPPER[] = {"1234567890", "QWERTYUIOP", "ASDFGHJKL\"", "ZXCVBNM;:!"};
const char* const SYMBOLS[] = {"!\"#$%&'()*", "+-=/\\_@~^|", "<>[]{};:,.", "0123456789"};
const int KEY = 26, GAP = 3, PAD = 8;

bool s_open = false, s_upper = false, s_symbols = false;
int s_row = 1, s_column = 0;

} // namespace

char PadKeys::key(int row, int column, bool upper, bool symbols) { return (symbols ? SYMBOLS : upper ? UPPER : LOWER)[row][column]; }

bool PadKeys::active() { return s_open && Gamepad::inUse() && (theClient().state == Client::PLAYING || theClient().state == Client::TITLE); }

void PadKeys::open() {
    s_open = true;
    s_upper = s_symbols = false;
}

void PadKeys::close() { s_open = false; }

void PadKeys::script(int id) {
    // for an amount (109), a name or a line of text
    if ((id == 108 || id == 109 || id == 110) && Gamepad::inUse()) {
        open();
        if (id == 109) s_row = 0;
    }
}

void PadKeys::move(int way) {
    if (way == Overlay::UP) s_row = (s_row + ROWS - 1) % ROWS;
    if (way == Overlay::DOWN) s_row = (s_row + 1) % ROWS;
    if (way == Overlay::LEFT) s_column = (s_column + COLUMNS - 1) % COLUMNS;
    if (way == Overlay::RIGHT) s_column = (s_column + 1) % COLUMNS;
}

void PadKeys::button(Gamepad::Button button) {
    switch (button) {
        case Gamepad::A:
            theClient().keyboard.type(-1, (uint8_t)key(s_row, s_column, s_upper, s_symbols));
            s_upper = false;
            return;
        case Gamepad::X: theClient().keyboard.type(Keyboard::KEY_BACK_SPACE, -1); return;
        case Gamepad::Y: theClient().keyboard.type(-1, ' '); return;
        case Gamepad::LB: s_upper = !s_upper; s_symbols = false; return;
        case Gamepad::RB: s_symbols = !s_symbols; return;
        case Gamepad::RT:
            theClient().keyboard.type(Keyboard::KEY_ENTER, -1);
            close();
            return;
        case Gamepad::B:
        case Gamepad::VIEW: close(); return;
        default: return;
    }
}

void PadKeys::draw() {
    if (!active()) return;
    const int width = COLUMNS * (KEY + GAP) - GAP + PAD * 2, height = ROWS * (KEY + GAP) + PAD * 2 + PadDraw::HEIGHT * 2 + 6;
    const int left = (theClient().canvasWidth - width) / 2, top = theClient().canvasHeight - height - (theClient().state == Client::PLAYING ? 168 : 8);  // above the chat
    PadDraw::fill(left, top, width, height, 0x14181C, 235);
    PadDraw::frame(left, top, width, height, 0x606468);
    for (int row = 0; row < ROWS; row++) {
        for (int column = 0; column < COLUMNS; column++) {
            const int x = left + PAD + column * (KEY + GAP), y = top + PAD + row * (KEY + GAP);
            const bool at = row == s_row && column == s_column;
            PadDraw::fill(x, y, KEY, KEY, at ? 0xFFC83C : 0x30363C, 256);
            const Text s = PadDraw::string(std::string(1, key(row, column, s_upper, s_symbols)));
            PadDraw::text(s, x + (KEY - PadDraw::textWidth(s)) / 2, y + 4, at ? 0x101010 : 0xFFFFFF, !at);
        }
    }
    struct Hint { Gamepad::Button button; const char* text; };
    static const Hint HINTS[2][4] = {{{Gamepad::A, "Type"}, {Gamepad::X, "Erase"}, {Gamepad::Y, "Space"}, {Gamepad::B, "Close"}},
                                     {{Gamepad::LB, "Capital"}, {Gamepad::RB, "Symbols"}, {Gamepad::RT, "Enter"}, {Gamepad::BUTTONS, ""}}};
    for (int line = 0; line < 2; line++) {
        int x = left + PAD;
        const int y = top + PAD + ROWS * (KEY + GAP) + line * (PadDraw::HEIGHT + 3) + 1;
        for (const Hint& h : HINTS[line]) {
            if (h.button == Gamepad::BUTTONS) break;
            x += PadDraw::button(h.button, x, y) + 4;
            const Text s = PadDraw::string(h.text);
            PadDraw::text(s, x, y, 0xC8C8C8);
            x += PadDraw::textWidth(s) + 10;
        }
    }
    PadDraw::changed(left, top, width, height);
}

} // namespace rt4
