// See PadKeys.h.
#include "gamepad/PadKeys.h"

#include <cstdint>
#include <string>

#include "platform/Overlay.h"
#include "client/Client.h"
#include "client/GameShell.h"
#include "config/ConsoleProfile.h"
#include "config/VarcDomain.h"
#include "core/Text.h"
#include "gamepad/PadDraw.h"
#include "gamepad/PadFocus.h"
#include "graphics/Fonts.h"
#include "graphics/SoftwareFont.h"
#include "net/LoginManager.h"
#include "ui/NativeLayout.h"
#include "ui/InterfaceList.h"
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
const int GAP = 3, PAD = 8;
const int FIELD = 174;            // the scripts' variable for the field that is typed in
const int FIRST_STRING = 32 - 1;  // and what is in each

// A console's are larger, for a television. They cover the fields then, so what is typed is shown above them.
struct Layout { int width, height, textTop, line; };
Layout layout() { return ConsoleProfile::isOn() ? Layout{40, 29, 5, 30} : Layout{26, 26, 4, 0}; }

} // namespace

char PadKeys::key(int row, int column, bool upper, bool symbols) { return (symbols ? SYMBOLS : upper ? UPPER : LOWER)[row][column]; }

struct PadKeys::Hidden {
    bool open = false, upper = false, symbols = false;
    int row = 1, column = 0;
    Field field = NO_FIELD;
};

namespace {

typedef PadKeys::Hidden Hidden;

int componentOf(Client& client, PadKeys::Field field) { return client.login.loginScreenId << 16 | (field == PadKeys::NAME ? 336 : 342); }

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

bool PadKeys::isField(int component) { return component == componentOf(client_, NAME) || component == componentOf(client_, PASSWORD); }

void PadKeys::follow() {
    Hidden& my = *hidden;
    const bool isAsked = Gamepad::inUse() && client_.state == Client::TITLE && client_.interfaces.topLevelInterface == client_.login.loginScreenId;
    const int number = isAsked ? client_.varcs.varcs[FIELD] : NO_FIELD;
    const Field field = number == NAME || number == PASSWORD ? (Field)number : NO_FIELD;
    if (field == my.field) return;
    my.field = field;
    if (field == NO_FIELD) return close();
    open();
    client_.padFocus.moveTo(componentOf(client_, field));
}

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
            if (my.field != NAME) close();  // the password is next
            return;
        case Gamepad::B:
        case Gamepad::VIEW: close(); return;
        default: return;
    }
}

void PadKeys::draw() {
    Hidden& my = *hidden;
    if (!active()) return;
    const Layout key = layout();
    const bool isLarge = ConsoleProfile::isOn();
    const SoftwareFont& small = *client_.fonts.p11FullSoftware;
    const auto write = [&](const Text& s, int x, int y, int color, bool isShadowed) {
        if (isLarge) small.renderDoubled(client_, s, x, y + 16, color);
        else PadDraw::text(client_, FontMetrics::escape(s), x, y, color, isShadowed);
    };
    const int line = my.field != NO_FIELD ? key.line : 0;
    const int width = COLUMNS * (key.width + GAP) - GAP + PAD * 2, height = line + ROWS * (key.height + GAP) + PAD * 2 + PadDraw::HEIGHT * 2 + 6;
    const int margin = client_.state == Client::PLAYING ? 168 + (ConsoleProfile::isNative() ? +NativeLayout::EDGE : 0) : isLarge ? 24 : 8;  // above the chat, or what a television shows
    const int left = (client_.canvasWidth - width) / 2, top = client_.canvasHeight - height - margin, keysTop = top + PAD + line;
    PadDraw::fill(client_, left, top, width, height, 0x14181C, 235);
    PadDraw::frame(client_, left, top, width, height, 0x606468);
    if (line != 0) {
        const Text& typed = client_.varcs.varcstrs[FIRST_STRING + my.field];
        std::string shown = typed.isMissing() ? "" : my.field == PASSWORD ? std::string((size_t)typed.length(), '*') : typed.toUtf8();
        shown = (my.field == PASSWORD ? "Password: " : "Username: ") + shown + "_";
        write(PadDraw::string(shown), left + PAD + 4, top + PAD + 3, 0xFFC83C, true);
    }
    for (int row = 0; row < ROWS; row++) {
        for (int column = 0; column < COLUMNS; column++) {
            const int x = left + PAD + column * (key.width + GAP), y = keysTop + row * (key.height + GAP);
            const bool at = row == my.row && column == my.column;
            PadDraw::fill(client_, x, y, key.width, key.height, at ? 0xFFC83C : 0x30363C, 256);
            const Text s = PadDraw::string(std::string(1, this->key(row, column, my.upper, my.symbols)));
            write(s, x + (key.width - (isLarge ? small.doubledWidth(s) : PadDraw::textWidth(client_, FontMetrics::escape(s)))) / 2, y + key.textTop, at ? 0x101010 : 0xFFFFFF, !at);
        }
    }
    struct Hint { Gamepad::Button button; const char* text; };
    static const Hint HINTS[2][4] = {{{Gamepad::A, "Type"}, {Gamepad::X, "Erase"}, {Gamepad::Y, "Space"}, {Gamepad::B, "Close"}},
                                     {{Gamepad::LB, "Capital"}, {Gamepad::RB, "Symbols"}, {Gamepad::RT, "Enter"}, {Gamepad::BUTTONS, ""}}};
    for (int hints = 0; hints < 2; hints++) {
        int x = left + PAD;
        const int y = keysTop + ROWS * (key.height + GAP) + hints * (PadDraw::HEIGHT + 3) + 1;
        for (const Hint& h : HINTS[hints]) {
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
