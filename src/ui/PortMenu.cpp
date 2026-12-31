#include "ui/PortMenu.h"

#include <algorithm>
#include <cstdint>
#include <string>
#include <vector>

#include "client/Client.h"
#include "client/GameShell.h"
#include "config/Preferences.h"
#include "config/SeqType.h"
#include "graphics/TextureDetail.h"
#include "platform/Gamepad.h"
#include "platform/Overlay.h"
#include "platform/Platform.h"
#include "platform/Scaling.h"
#include "platform/Text.h"
#include "ui/DisplayMode.h"
#include "ui/PortMenuPages.h"
#include "config/SeqTypeList.h"

namespace rt4 {

constexpr int PortMenu::UNLIMITED;

namespace {

using platform::Gamepad;
using platform::Overlay;
typedef PortMenuPages Pages;
typedef Pages::Row Row;

// Where the rows are in the window, for the mouse
struct Layout {
    int left, right, valueX, top;
    int rowHeight;  // 0 until it has been drawn
};

// ---- Input -------------------------------------------------------------------------------------

void choose(const Row& row) {
    if (!row.isUsable) return;
    if (row.choose) row.choose();
    else if (row.change) row.change(1);
    else if (row.follow) row.follow();
}

// To the next row that can be used
void move(Client& client, int by) {
    const std::vector<Row> rows = client.portMenuPages.rows();
    const int count = (int)rows.size();
    int to = client.portMenuPages.row;
    do to = (to + by + count) % count;
    while (!rows[to].isUsable && to != client.portMenuPages.row);
    client.portMenuPages.row = to;
}

void press(Client& client, int key) {
    const Row row = client.portMenuPages.rows()[client.portMenuPages.row];
    switch (key) {
    case Overlay::UP: move(client, -1); break;
    case Overlay::DOWN: move(client, 1); break;
    case Overlay::ENTER: choose(row); break;
    case Overlay::BACK: client.portMenuPages.back(); break;
    case Overlay::ERASE:
        if (row.field == nullptr) {
            if (client.portMenuPages.page != Pages::EDIT_SERVER) client.portMenuPages.back();
        } else if (!row.field->text.empty()) {
            row.field->text.pop_back();
        }
        break;
    default:  // left and right
        if (!row.isUsable) break;
        if (row.change) row.change(key == Overlay::LEFT ? -1 : 1);
        else if (row.follow && key == Overlay::RIGHT) row.follow();
        break;
    }
}

void type(Client& client, char c) {
    Pages::Field* const field = client.portMenuPages.rows()[client.portMenuPages.row].field;
    if (field != nullptr && field->text.size() < field->most && field->takes(c)) field->text += c;
}

} // namespace

struct PortMenu::Hidden {
    bool wasOpen = false;
    std::string drawn;  // what the picture shows, to draw it only when that changes
    Layout layout = {};
};

namespace {

typedef PortMenu::Hidden Hidden;

void useMouse(Client& client, Hidden& my, Overlay::Input::Kind kind, int x, int y) {
    const Layout& l = my.layout;
    if (l.rowHeight == 0 || x < l.left || x >= l.right || y < l.top) return;
    const std::vector<Row> rows = client.portMenuPages.rows();
    const int at = (y - l.top) / l.rowHeight;
    if (at >= (int)rows.size() || !rows[at].isUsable) return;
    client.portMenuPages.row = at;
    if (kind == Overlay::Input::MOVE) return;
    const Row& row = rows[at];
    const bool isRight = kind == Overlay::Input::RIGHT_CLICK;
    if (row.change) row.change(isRight || (x >= l.valueX && x < l.valueX + l.rowHeight) ? -1 : 1);  // that is where its < is
    else if (row.follow && (isRight || x >= l.right - 2 * l.rowHeight)) row.follow();
    else if (!isRight && row.field == nullptr) choose(row);
}

void take(Client& client, Hidden& my, const Overlay::Input& in) {
    switch (in.kind) {
    case Overlay::Input::KEY: press(client, in.x); break;
    case Overlay::Input::TEXT: type(client, (char)in.x); break;
    case Overlay::Input::WHEEL: if (in.y != 0) move(client, in.y > 0 ? -1 : 1); break;
    default: useMouse(client, my, in.kind, in.x, in.y); break;
    }
}

// ---- Drawing -----------------------------------------------------------------------------------

const uint32_t PANEL = 0xF0181C24, LINE = 0xFFFFA81A, TEXT = 0xFFEDF0F5, VALUE = 0xFF8CCCFF, DARK = 0xFF0F0F14, GREY = 0xFF7D828F;
const char* const FONT = "SansSerif";
enum Style { PLAIN, BOLD };

void fill(Overlay::Picture& p, int x, int y, int width, int height, uint32_t color) {
    const int right = std::min(x + width, p.width), bottom = std::min(y + height, p.height);
    for (int row = std::max(y, 0); row < bottom; row++) {
        for (int column = std::max(x, 0); column < right; column++) p.pixels[(size_t)row * p.width + column] = color;
    }
}

void write(Overlay::Picture& p, const std::string& text, Style style, int size, int x, int y, uint32_t color) {
    std::vector<uint8_t> mask;
    int width, height, baseline;
    if (text.empty() || !platform::renderText(FONT, style, size, text, mask, width, height, baseline)) return;
    for (int row = std::max(-y, 0); row < std::min(height, p.height - y); row++) {
        for (int column = std::max(-x, 0); column < std::min(width, p.width - x); column++) {
            if (mask[(size_t)row * width + column] >= 128) p.pixels[(size_t)(y + row) * p.width + x + column] = color;
        }
    }
}

// The end of what is being typed, as much as there is room for
std::string shownText(const Pages::Field& field) {
    const size_t ROOM = 24;
    return field.text.size() <= ROOM ? field.text : field.text.substr(field.text.size() - ROOM);
}

std::string hintOf(const Row& row) {
    std::string hint = row.hint.empty() ? "Esc: back    F10: close" : row.hint;
    if (!Gamepad::inUse()) return hint;
    // By the controller's names for the keys
    const std::string NAMES[][2] = {{"Enter:", std::string(Gamepad::nameOf(Gamepad::A)) + ":"}, {"Esc:", std::string(Gamepad::nameOf(Gamepad::B)) + ":"}, {"F10:", std::string(Gamepad::nameOf(Gamepad::MENU)) + ":"}};
    for (const auto& name : NAMES) {
        const size_t at = hint.find(name[0]);
        if (at != std::string::npos) hint.replace(at, name[0].size(), name[1]);
    }
    return hint;
}

void drawRow(Overlay::Picture& p, const Row& row, bool isPicked, int y, int rowHeight, int size, int valueX) {
    const int margin = size, textY = y + (rowHeight - size) / 2 - size / 8;
    const uint32_t labelColor = isPicked ? DARK : row.isUsable ? TEXT : GREY, color = isPicked ? DARK : row.isUsable ? VALUE : GREY;
    if (isPicked) fill(p, margin / 2, y, p.width - margin, rowHeight - 2, LINE);
    write(p, row.label, PLAIN, size, margin, textY, labelColor);
    write(p, row.field == nullptr ? row.value : shownText(*row.field) + (isPicked ? "_" : ""), PLAIN, size, valueX + rowHeight, textY, color);
    const bool showsChange = isPicked && row.change;
    if (showsChange) write(p, "<", BOLD, size, valueX + size / 2, textY, color);
    if (showsChange || row.follow) write(p, ">", BOLD, size, p.width - margin - size, textY, color);
}

void draw(Client& client, Hidden& my) {
    const std::vector<Row> rows = client.portMenuPages.rows();
    const Pages::Size window = client.portMenuPages.windowSize();
    std::string state = client.portMenuPages.title() + std::to_string(window.width) + " x " + std::to_string(window.height) + "/" + std::to_string(client.portMenuPages.row) + (Gamepad::inUse() ? "pad" : "") + std::to_string(client.displayMode.getWindowMode());
    for (const Row& row : rows) state += "/" + row.label + "=" + row.value + (row.isUsable ? "" : "!");
    if (state == my.drawn) return;
    my.drawn = state;

    // Everything is in units of the text's size, which follows the window's.
    const int size = std::max(13, std::min(window.height / 45, window.width / 50));
    const int rowHeight = size * 2, head = size * 3, foot = size * 5 / 2;
    Overlay::Picture p;
    p.width = std::min(size * 34, window.width);
    p.height = std::min(head + rowHeight * (int)rows.size() + foot, window.height);
    p.x = (window.width - p.width) / 2;
    p.y = (window.height - p.height) / 2;
    p.pixels.assign((size_t)p.width * p.height, PANEL);
    const int valueX = p.width * 53 / 100;
    my.layout = Layout{p.x, p.x + p.width, p.x + valueX, p.y + head, rowHeight};

    fill(p, 0, 0, p.width, std::max(2, size / 6), LINE);
    write(p, client.portMenuPages.title(), BOLD, size * 4 / 3, size, size * 3 / 4, LINE);
    for (int i = 0; i < (int)rows.size(); i++) drawRow(p, rows[i], i == client.portMenuPages.row, head + i * rowHeight, rowHeight, size, valueX);
    write(p, hintOf(rows[client.portMenuPages.row]), PLAIN, std::max(11, size * 4 / 5), size, p.height - foot + size * 3 / 4, GREY);
    Overlay::show(p);
}

} // namespace

PortMenu::PortMenu(Client& client) : client_(client), hidden(new Hidden()) {}
PortMenu::~PortMenu() = default;

void PortMenu::frame() {
    Hidden& my = *hidden;
    if (client_.mainWindow == nullptr) return;
    const bool isOpen = Overlay::isOpen();
    if (isOpen && !my.wasOpen) {
        client_.portMenuPages.open(Pages::SETTINGS);
        while (!client_.portMenuPages.rows()[client_.portMenuPages.row].isUsable) client_.portMenuPages.row++;  // Close always is
        my.drawn.clear();
        my.layout.rowHeight = 0;
    }
    my.wasOpen = isOpen;
    if (!isOpen) return;
    Overlay::Input in;
    while (Overlay::isOpen() && Overlay::next(in)) take(client_, my, in);
    if (!Overlay::isOpen()) return;
    // the mode can change under the menu (full screen losing focus)
    if (client_.portMenuPages.page == Pages::WINDOW_SIZE && client_.portMenuPages.isFullScreen()) client_.portMenuPages.open(Pages::DISPLAY);
    client_.portMenuPages.row = std::min(client_.portMenuPages.row, (int)client_.portMenuPages.rows().size() - 1);
    draw(client_, my);
}

void PortMenu::applySaved() {
    client_.textureDetail.apply();
    platform::Scaling::enable(client_.preferences.sdScaling);
    if (client_.preferences.tweening != 0) client_.seqTypes.setTweening(client_.preferences.tweening);
    if (client_.preferences.frameLimit != 0) client_.configureTargetFPS();
    if (client_.preferences.windowWidth == 0 || client_.mainWindow == nullptr) return;
    int width = 0, height = 0;
    platform::displayArea(width, height);
    if (client_.preferences.windowWidth <= width && client_.preferences.windowHeight <= height) client_.mainWindow->setSize(client_.preferences.windowWidth, client_.preferences.windowHeight);
}

} // namespace rt4
