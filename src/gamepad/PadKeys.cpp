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

} // namespace

char PadKeys::key(int row, int column, bool upper, bool symbols) { return (symbols ? SYMBOLS : upper ? UPPER : LOWER)[row][column]; }

struct PadKeys::Hidden {
    bool open = false, upper = false, symbols = false;
    int row = 1, column = 0;
};

namespace {

typedef PadKeys::Hidden Hidden;

} // namespace

PadKeys::PadKeys(Client& client) : client_(client), hidden(new Hidden()) {}
PadKeys::~PadKeys() = default;

bool PadKeys::active() { Hidden& my = *hidden; return my.open && Gamepad::inUse() && (client_.state == Client::PLAYING || client_.state == Client::TITLE); }

void PadKeys::open() {
    Hidden& my = *hidden;
    my.open = true;
    my.upper = my.symbols = false;
}

void PadKeys::close() { Hidden& my = *hidden; my.open = false; }

void PadKeys::script(int id) {
    Hidden& my = *hidden;
    // for an amount (109), a name or a line of text
    if ((id == 108 || id == 109 || id == 110) && Gamepad::inUse()) {
        open();
        if (id == 109) my.row = 0;
    }
}

void PadKeys::move(int way) {
    Hidden& my = *hidden;
    if (way == Overlay::UP) my.row = (my.row + ROWS - 1) % ROWS;
    if (way == Overlay::DOWN) my.row = (my.row + 1) % ROWS;
    if (way == Overlay::LEFT) my.column = (my.column + COLUMNS - 1) % COLUMNS;
    if (way == Overlay::RIGHT) my.column = (my.column + 1) % COLUMNS;
}

void PadKeys::button(Gamepad::Button button) {
    Hidden& my = *hidden;
    switch (button) {
        case Gamepad::A:
            client_.keyboard.type(-1, (uint8_t)key(my.row, my.column, my.upper, my.symbols));
            my.upper = false;
            return;
        case Gamepad::X: client_.keyboard.type(Keyboard::KEY_BACK_SPACE, -1); return;
        case Gamepad::Y: client_.keyboard.type(-1, ' '); return;
        case Gamepad::LB: my.upper = !my.upper; my.symbols = false; return;
        case Gamepad::RB: my.symbols = !my.symbols; return;
        case Gamepad::RT:
            client_.keyboard.type(Keyboard::KEY_ENTER, -1);
            close();
            return;
        case Gamepad::B:
        case Gamepad::VIEW: close(); return;
        default: return;
    }
}

void PadKeys::draw() {
    Hidden& my = *hidden;
    if (!active()) return;
    const int width = COLUMNS * (KEY + GAP) - GAP + PAD * 2, height = ROWS * (KEY + GAP) + PAD * 2 + PadDraw::HEIGHT * 2 + 6;
    const int left = (client_.canvasWidth - width) / 2, top = client_.canvasHeight - height - (client_.state == Client::PLAYING ? 168 : 8);  // above the chat
    PadDraw::fill(client_, left, top, width, height, 0x14181C, 235);
    PadDraw::frame(client_, left, top, width, height, 0x606468);
    for (int row = 0; row < ROWS; row++) {
        for (int column = 0; column < COLUMNS; column++) {
            const int x = left + PAD + column * (KEY + GAP), y = top + PAD + row * (KEY + GAP);
            const bool at = row == my.row && column == my.column;
            PadDraw::fill(client_, x, y, KEY, KEY, at ? 0xFFC83C : 0x30363C, 256);
            const Text s = PadDraw::string(std::string(1, key(row, column, my.upper, my.symbols)));
            PadDraw::text(client_, s, x + (KEY - PadDraw::textWidth(client_, s)) / 2, y + 4, at ? 0x101010 : 0xFFFFFF, !at);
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
            x += PadDraw::button(client_, h.button, x, y) + 4;
            const Text s = PadDraw::string(h.text);
            PadDraw::text(client_, s, x, y, 0xC8C8C8);
            x += PadDraw::textWidth(client_, s) + 10;
        }
    }
    PadDraw::changed(client_, left, top, width, height);
}

} // namespace rt4
