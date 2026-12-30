#include "graphics/Flames.h"

#include <algorithm>
#include <cmath>
#include <vector>

#include "cache/Js5.h"
#include "client/Client.h"
#include "core/Arithmetic.h"
#include "core/Array.h"
#include "core/Random.h"
#include "graphics/SoftwareBlit.h"
#include "graphics/SoftwareIndexedSprite.h"
#include "graphics/SoftwareSprite.h"
#include "graphics/SpriteFile.h"

namespace rt4 {

namespace {

const int WIDTH = 128, HEIGHT = 256, SIZE = WIDTH * HEIGHT;

} // namespace

struct Flames::Hidden {
    int runesId;
    UniqueArray<Ref<SoftwareIndexedSprite>> runes;
    Ref<SoftwareSprite> picture;
    int updates = 0;  // since the last time it was drawn
    std::vector<int> heat;     // 0 to 255
    std::vector<int> cooling;  // how fast each place cools down; it moves up with the flames
    int coolingOffset = 0;
    int shifts[HEIGHT];  // how far each row is to the right
    int shiftPhase = 0;
    int sparks = 0;
    int colors[256];  // by heat
};

namespace {

typedef Flames::Hidden Hidden;

void makeColors(Hidden& my) {
    const int main[] = {0xBF6428, 0xEC963A, 0xF2D766, 0xFFF2BA};
    for (int i = 0; i < 3; i++) {
        float channel[3], step[3];
        for (int c = 0; c < 3; c++) {
            channel[c] = (float)((main[i] >> (16 - c * 8)) & 0xFF);
            step[c] = ((float)((main[i + 1] >> (16 - c * 8)) & 0xFF) - channel[c]) / 64.0f;
        }
        for (int j = 0; j < 64; j++) {
            my.colors[i * 64 + j] = truncToInt(channel[0]) << 16 | truncToInt(channel[1]) << 8 | truncToInt(channel[2]);
            for (int c = 0; c < 3; c++) channel[c] += step[c];
        }
    }
    std::fill(my.colors + 192, my.colors + 255, main[3]);  // and black for 255, as in the original
}

// New random cooling, with none where the rune is
void makeCooling(Hidden& my, const SoftwareIndexedSprite* rune) {
    my.cooling.assign(SIZE, 0);
    for (int i = 0; i < 5000; i++) {
        const int at = truncToInt(256.0 * randomDouble() * 128.0);
        my.cooling[at] = truncToInt(randomDouble() * 284.0);
    }
    std::vector<int> smooth(SIZE);
    for (int i = 0; i < 20; i++) {
        for (int y = 1; y < HEIGHT - 1; y++)
            for (int x = 1; x < WIDTH - 1; x++) {
                const int at = y * WIDTH + x;
                smooth[at] = (my.cooling[at + WIDTH] + my.cooling[at - 1] + my.cooling[at + 1] + my.cooling[at - WIDTH]) / 4;
            }
        my.cooling.swap(smooth);
    }
    if (rune == nullptr) return;
    for (int y = 0; y < rune->height; y++)
        for (int x = 0; x < rune->width; x++)
            if (rune->pixels[y * rune->width + x] != 0) my.cooling[(rune->yOffset + y + 16) * WIDTH + rune->xOffset + x + 16] = 0;
}

// Each of count values becomes the average of those up to radius from it; the next one is step further on.
void blur(const int* from, int* to, int count, int step, int radius) {
    int sum = 0;
    for (int i = -radius; i < count; i++) {
        if (i + radius < count) sum += from[(i + radius) * step];
        if (i - radius - 1 >= 0) sum -= from[(i - radius - 1) * step];
        if (i >= 0) to[i * step] = sum / (radius * 2 + 1);
    }
}

void burn(Client& client, Hidden& my, int updates) {
    updates = std::min(updates, 10);
    my.coolingOffset += updates * WIDTH;
    if (my.coolingOffset > SIZE) {
        my.coolingOffset -= SIZE;
        makeCooling(my, my.runes[truncToInt(randomDouble() * 12.0)].get());
    }

    // The heat goes up a row with each update, and new heat comes in at the bottom.
    const int kept = HEIGHT - updates;
    for (int i = 0; i < kept * WIDTH; i++)
        my.heat[i] = std::max(my.heat[i + updates * WIDTH] - updates * my.cooling[(my.coolingOffset + i) & (SIZE - 1)] / 6, 0);
    for (int y = kept; y < HEIGHT; y++)
        for (int x = 0; x < WIDTH; x++) {
            const bool hot = truncToInt(randomDouble() * 100.0) < 50;
            my.heat[y * WIDTH + x] = hot && x > 10 && x < 118 ? 255 : 0;
        }

    std::copy(my.shifts + updates, my.shifts + HEIGHT, my.shifts);
    for (int y = kept; y < HEIGHT; y++, my.shiftPhase++) {
        const double phase = my.shiftPhase;
        my.shifts[y] = truncToInt(std::sin(phase / 14.0) * 16.0 + std::sin(phase / 15.0) * 14.0 + std::sin(phase / 16.0) * 12.0);
    }

    my.sparks += updates;
    const int radius = (updates + (client.cycle & 0x1)) / 2;
    if (radius <= 0) return;
    for (; my.sparks > 0; my.sparks--) {
        const int x = truncToInt(randomDouble() * 124.0) + 2;
        const int y = truncToInt(randomDouble() * 128.0) + 128;
        my.heat[y * WIDTH + x] = 192;
    }
    std::vector<int> rows(SIZE);
    for (int y = 0; y < HEIGHT; y++) blur(&my.heat[y * WIDTH], &rows[y * WIDTH], WIDTH, 1, radius);
    for (int x = 0; x < WIDTH; x++) blur(&rows[x], &my.heat[x], HEIGHT, WIDTH, radius);
}

} // namespace

Flames::Flames(Client& client) : client_(client), hidden(new Hidden()) {}
Flames::~Flames() = default;

void Flames::init(Js5& archive) { Hidden& my = *hidden; my.runesId = archive.getGroupId("runes"); }
bool Flames::isReady(Js5& archive) { Hidden& my = *hidden; return archive.isFileReady(my.runesId); }

void Flames::load(Js5& archive) {
    Hidden& my = *hidden;
    my.runes = SpriteFile::byId(archive, my.runesId).softwareIndexedSprites();
    makeColors(my);
    makeCooling(my, nullptr);
    my.heat.assign(SIZE, 0);
    my.picture = makeRef<SoftwareSprite>(WIDTH, HEIGHT - 2);
}

void Flames::unload() {
    Hidden& my = *hidden;
    my.runes.clear();
    my.picture = nullptr;
    std::vector<int>().swap(my.heat);
    std::vector<int>().swap(my.cooling);
}

void Flames::update() { Hidden& my = *hidden; my.updates++; }

void Flames::render(int x, int y) {
    Hidden& my = *hidden;
    if (my.picture == nullptr) return;
    if (my.updates > 0) burn(client_, my, my.updates);
    my.updates = 0;
    for (int row = 0; row < HEIGHT - 2; row++) {
        const int* const screen = blit::targetRow(client_, x, y + row);
        int* const to = my.picture->pixels.data() + row * WIDTH;
        std::copy(screen, screen + WIDTH, to);
        const int shift = std::max((HEIGHT - 1 - row) * my.shifts[row + 1] / HEIGHT, 0);
        for (int i = 0; i < WIDTH - shift; i++) {
            const int heat = my.heat[row * WIDTH + shift + i];
            if (heat != 0) to[i] = blit::mix(my.colors[heat], std::min(heat + 18, 255), to[i], std::min(238 - heat, 255));
        }
    }
    my.picture->drawPixels(client_, x, y);
}

} // namespace rt4
