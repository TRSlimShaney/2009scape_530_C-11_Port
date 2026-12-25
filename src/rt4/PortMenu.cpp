// See PortMenu.h.
#include "rt4/PortMenu.h"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <string>
#include <vector>
#include "platform/Overlay.h"
#include "platform/Platform.h"
#include "platform/Smaa.h"
#include "platform/Text.h"
#include "rt4/GameShell.h"
#include "rt4/GlRenderer.h"
#include "rt4/Preferences.h"
#include "rt4/SignLink.h"
#include "rt4/SmaaMenu.h"
#include "rt4/TextureDetail.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

constexpr jint PortMenu::UNLIMITED;

namespace {

using platform::Overlay;

struct Size { int width, height; };

const jint LIMITS[] = {0, 30, 60, 75, 100, 120, 144, 165, 240, PortMenu::UNLIMITED};  // 0: the display's rate
const Size SIZES[] = {{765, 503}, {1024, 768}, {1280, 720}, {1280, 960}, {1366, 768}, {1600, 900},
                      {1920, 1080}, {2560, 1440}, {3440, 1440}, {3840, 2160}};

enum SettingsRow { SMAA, TEXTURES, LIMIT, SIZE };  // in the order of rows()
enum Page { SETTINGS, WINDOW_SIZE };

struct Row {
    std::string label, value, hint;
    bool usable, steps, opens;  // steps: left and right change it. opens: leads to a page
};

Page s_page = SETTINGS;
int s_row = 0;
bool s_wasOpen = false;
std::string s_drawn;  // what the picture shows, to draw it only when that changes
// where the rows are in the window, for the mouse
int s_left, s_right, s_valueX, s_top, s_rowHeight;

bool fullScreen() { return GameShell::fullScreenFrame != nullptr; }

Size windowSize() {
    jvm::Ref<jext::java_awt_Dimension> d = fullScreen() ? GameShell::fullScreenFrame->getSize() : GameShell::frame->getSize();
    return Size{d->width, d->height};
}

std::string text(const Size& s) { return std::to_string(s.width) + " x " + std::to_string(s.height); }

// The sizes that fit the display.
std::vector<Size> sizes() {
    int width = 0, height = 0;
    platform::displayArea(width, height);
    std::vector<Size> r;
    for (const Size& s : SIZES)
        if (s.width <= width && s.height <= height) r.push_back(s);
    return r;
}

std::vector<Row> rows() {
    std::vector<Row> r;
    if (s_page == WINDOW_SIZE) {
        const Size now = windowSize();
        for (const Size& s : sizes())
            r.push_back(Row{text(s), s.width == now.width && s.height == now.height ? "Current" : "", "Enter: use this size", true, false, false});
        r.push_back(Row{"Back", "", "", true, false, false});
        return r;
    }
    std::string smaa = platform::Smaa::name(platform::Smaa::preset());
    smaa[0] = (char)std::toupper((unsigned char)smaa[0]);
    const bool hd = GlRenderer::enabled, can = SmaaMenu::supported();
    r.push_back(Row{"SMAA anti-aliasing", !hd ? "High Detail only" : can ? smaa : "Not supported",
                    "Smooths the edges of the 3D view", can, true, false});
    std::string detail = "High Detail only";
    if (hd) {
        detail = Preferences::textureDetail == 1 ? "Original" : std::to_string(Preferences::textureDetail) + "x (FSR)";
        if (Preferences::textureDetail != 1 && TextureDetail::percentage() < 100) detail += " - " + std::to_string(TextureDetail::percentage()) + "%";
    }
    r.push_back(Row{"Texture detail", detail, "Sharper textures up close, kept on disk once made", hd, true, false});
    std::string limit = std::to_string(Preferences::frameLimit);
    if (Preferences::frameLimit == 0) limit = "Display (" + std::to_string(GameShell::displayFps()) + ")";
    if (Preferences::frameLimit == PortMenu::UNLIMITED) limit = "Unlimited";
    r.push_back(Row{"Frame rate limit", limit, "The most frames drawn each second", true, true, false});
    r.push_back(Row{"Window size", fullScreen() ? "Full screen" : text(windowSize()), "Enter: choose a size", !fullScreen(), false, true});
    r.push_back(Row{"Close", "", "", true, false, false});
    return r;
}

void open(Page page) {
    s_page = page;
    s_row = 0;
    if (page == WINDOW_SIZE) {
        const std::vector<Row> r = rows();
        for (size_t i = 0; i < r.size(); i++)
            if (!r[i].value.empty()) s_row = (int)i;
    }
}

void back() {
    if (s_page == SETTINGS) {
        Overlay::close();
        return;
    }
    s_page = SETTINGS;
    s_row = SIZE;
}

void step(int by) {
    if (s_row == SMAA) {
        const int count = platform::Smaa::ULTRA + 1;
        SmaaMenu::set((platform::Smaa::Preset)((platform::Smaa::preset() + by + count) % count));
    } else if (s_row == TEXTURES) {
        const int at = Preferences::textureDetail / 2;  // 1, 2, 4 -> 0, 1, 2
        Preferences::textureDetail = 1 << ((at + by + 3) % 3);
        TextureDetail::apply();
        Preferences::write(GameShell::signLink);
    } else if (s_row == LIMIT) {
        const int count = (int)(sizeof LIMITS / sizeof *LIMITS);
        int at = 0;
        while (at < count - 1 && LIMITS[at] < Preferences::frameLimit) at++;
        Preferences::frameLimit = LIMITS[(at + by + count) % count];
        GameShell::instance->configureTargetFPS();
        Preferences::write(GameShell::signLink);
    }
}

// Enter, or a click on the row.
void choose() {
    const std::vector<Row> r = rows();
    const Row& row = r[s_row];
    if (!row.usable) return;
    if (row.steps) {
        step(1);
    } else if (row.opens) {
        open(WINDOW_SIZE);
    } else if (s_row == (int)r.size() - 1) {
        back();
    } else {
        const Size s = sizes()[s_row];
        Preferences::windowWidth = s.width;
        Preferences::windowHeight = s.height;
        GameShell::frame->setSize(s.width, s.height);
        Preferences::write(GameShell::signLink);
    }
}

void move(int by) {
    const std::vector<Row> r = rows();
    for (int i = 0, at = s_row; i < (int)r.size(); i++) {
        at = (at + by + (int)r.size()) % (int)r.size();
        if (!r[at].usable) continue;
        s_row = at;
        return;
    }
}

void input(const Overlay::Input& in) {
    switch (in.kind) {
        case Overlay::Input::KEY:
            if (in.x == Overlay::UP) move(-1);
            else if (in.x == Overlay::DOWN) move(1);
            else if (in.x == Overlay::ENTER) choose();
            else if (in.x == Overlay::BACK) back();
            else {
                const Row row = rows()[s_row];
                if (row.steps && row.usable) step(in.x == Overlay::LEFT ? -1 : 1);
            }
            return;
        case Overlay::Input::WHEEL:
            if (in.y != 0) move(in.y > 0 ? -1 : 1);
            return;
        default:
            break;
    }
    if (s_rowHeight == 0 || in.x < s_left || in.x >= s_right || in.y < s_top) return;
    const std::vector<Row> r = rows();
    const int at = (in.y - s_top) / s_rowHeight;
    if (at >= (int)r.size() || !r[at].usable) return;
    s_row = at;
    if (in.kind == Overlay::Input::MOVE) return;
    if (r[at].steps) step(in.kind == Overlay::Input::RIGHT_CLICK || (in.x >= s_valueX && in.x < s_valueX + s_rowHeight) ? -1 : 1);
    else if (in.kind == Overlay::Input::CLICK) choose();
}

// ---- drawing ----

const uint32_t PANEL = 0xF0181C24, LINE = 0xFFFFA81A, TEXT = 0xFFEDF0F5, VALUE = 0xFF8CCCFF, DARK = 0xFF0F0F14, GREY = 0xFF7D828F;
const char* const FONT = "SansSerif";

void fill(Overlay::Picture& p, int x, int y, int width, int height, uint32_t colour) {
    for (int j = std::max(y, 0); j < std::min(y + height, p.height); j++)
        for (int i = std::max(x, 0); i < std::min(x + width, p.width); i++) p.pixels[(size_t)j * p.width + i] = colour;
}

void write(Overlay::Picture& p, const std::string& s, int style, int size, int x, int y, uint32_t colour) {
    std::vector<uint8_t> mask;
    int width, height, baseline;
    if (s.empty() || !platform::renderText(FONT, style, size, s, mask, width, height, baseline)) return;
    for (int j = 0; j < height; j++) {
        for (int i = 0; i < width; i++) {
            if (mask[(size_t)j * width + i] >= 128 && x + i >= 0 && x + i < p.width && y + j >= 0 && y + j < p.height)
                p.pixels[(size_t)(y + j) * p.width + x + i] = colour;
        }
    }
}

} // namespace

void PortMenu::draw() {
    const std::vector<Row> r = rows();
    const Size window = windowSize();
    const std::string title = s_page == SETTINGS ? "Port settings" : "Window size";
    std::string state = title + text(window) + "/" + std::to_string(s_row);
    for (const Row& row : r) state += "/" + row.label + "=" + row.value + (row.usable ? "" : "!");
    if (state == s_drawn) return;
    s_drawn = state;

    // everything in units of the text's size, which follows the window's
    const int size = std::max(13, std::min(window.height / 45, window.width / 50));
    const int pad = size, rowHeight = size * 2, head = size * 3, foot = size * 5 / 2;
    Overlay::Picture p;
    p.width = std::min(size * 34, window.width);
    p.height = std::min(head + rowHeight * (int)r.size() + foot, window.height);
    p.x = (window.width - p.width) / 2;
    p.y = (window.height - p.height) / 2;
    p.pixels.assign((size_t)p.width * p.height, PANEL);
    const int valueX = p.width * 53 / 100;
    s_left = p.x;
    s_right = p.x + p.width;
    s_valueX = p.x + valueX;
    s_top = p.y + head;
    s_rowHeight = rowHeight;

    fill(p, 0, 0, p.width, std::max(2, size / 6), LINE);
    write(p, title, 1, size * 4 / 3, pad, size * 3 / 4, LINE);
    for (size_t i = 0; i < r.size(); i++) {
        const Row& row = r[i];
        const bool picked = (int)i == s_row;
        const int y = head + (int)i * rowHeight, textY = y + (rowHeight - size) / 2 - size / 8;
        if (picked) fill(p, pad / 2, y, p.width - pad, rowHeight - 2, LINE);
        write(p, row.label, 0, size, pad, textY, picked ? DARK : row.usable ? TEXT : GREY);
        const uint32_t colour = picked ? DARK : row.usable ? VALUE : GREY;
        write(p, row.value, 0, size, valueX + rowHeight, textY, colour);
        if (picked && row.steps) write(p, "<", 1, size, valueX + size / 2, textY, colour);
        if ((picked && row.steps) || row.opens) write(p, ">", 1, size, p.width - pad - size, textY, colour);
    }
    const std::string hint = r[s_row].hint.empty() ? "Esc: back    F10: close" : r[s_row].hint;
    write(p, hint, 0, std::max(11, size * 4 / 5), pad, p.height - foot + size * 3 / 4, GREY);
    Overlay::show(p);
}

void PortMenu::frame() {
    if (GameShell::frame == nullptr) return;
    const bool isOpen = Overlay::isOpen();
    if (isOpen && !s_wasOpen) {
        open(SETTINGS);
        while (!rows()[s_row].usable) s_row++;  // Close always is
        s_drawn.clear();
        s_rowHeight = 0;
    }
    s_wasOpen = isOpen;
    if (!isOpen) return;
    Overlay::Input in;
    while (Overlay::isOpen() && Overlay::next(in)) input(in);
    if (!Overlay::isOpen()) return;
    // the mode can change under the menu (full screen losing focus)
    if (s_page == WINDOW_SIZE && fullScreen()) open(SETTINGS);
    s_row = std::min(s_row, (int)rows().size() - 1);
    draw();
}

void PortMenu::applySaved() {
    TextureDetail::apply();
    if (Preferences::frameLimit != 0) GameShell::instance->configureTargetFPS();
    if (Preferences::windowWidth == 0 || GameShell::frame == nullptr) return;
    int width = 0, height = 0;
    platform::displayArea(width, height);
    if (Preferences::windowWidth <= width && Preferences::windowHeight <= height)
        GameShell::frame->setSize(Preferences::windowWidth, Preferences::windowHeight);
}

} // namespace rt4
