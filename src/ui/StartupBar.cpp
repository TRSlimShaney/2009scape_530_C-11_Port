#include "ui/StartupBar.h"

#include "client/Client.h"
#include <cstdint>
#include <string>
#include <vector>

#include "client/GameShell.h"
#include "platform/Text.h"
#include "platform/Window.h"

namespace rt4 {

namespace {

const int BLACK = 0, RED = 140 << 16 | 17 << 8 | 17, WHITE = 0xFFFFFF;
const char* const FONT = "Helvetica";
const int BOLD = 1, SIZE = 13;

// Its letters stand on y. middle: of the text
void write(platform::Window& window, const Text& text, int middle, int y) {
    std::vector<uint8_t> mask;
    int width, height, baseline;
    const std::string utf8 = text.toUtf8();
    if (!platform::renderText(FONT, BOLD, SIZE, utf8, mask, width, height, baseline)) return;
    const int x = middle - platform::textWidth(FONT, BOLD, SIZE, utf8) / 2;
    for (int row = 0; row < height; row++) {
        const auto start = mask.begin() + (size_t)row * width;
        for (int column = 0; column < width; column++) if (start[column] >= 128) window.fillOnCanvas({x + column, y - baseline + row, 1, 1}, WHITE);
    }
}

} // namespace

void StartupBar::draw(bool isEverything, const Text& title, const Text& text, int percent) {
    platform::Window* const window = theClient().window();
    if (window == nullptr) return;
    if (isEverything) window->fillOnCanvas({0, 0, theClient().canvasWidth, theClient().canvasHeight}, BLACK);
    const int middle = theClient().canvasWidth / 2, x = middle - 152, y = theClient().canvasHeight / 2 - 18;
    window->fillOnCanvas({x, y, 304, 34}, RED);
    window->fillOnCanvas({x + 1, y + 1, 302, 32}, BLACK);
    window->fillOnCanvas({x + 2, y + 2, percent * 3, 30}, RED);
    write(*window, text, x + 152, y + 22);
    if (!title.isMissing()) write(*window, title, middle, theClient().canvasHeight / 2 - 26);
}

} // namespace rt4
