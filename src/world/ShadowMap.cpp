#include "core/Arithmetic.h"
#include "client/Client.h"
#include "world/ShadowMap.h"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <memory>
#include <vector>

#include "graphics/Atmosphere.h"
#include "core/Owned.h"
#include "graphics/GlBuffer.h"
#include "graphics/GlCleaner.h"
#include "graphics/GlRenderer.h"
#include "graphics/Materials.h"
#include "graphics/SoftwareIndexedSprite.h"
#include "graphics/Sprites.h"
#include "platform/OpenGL.h"
#include "world/GroundTile.h"
#include "world/SceneRenderer.h"

namespace rt4 {

namespace {

const int PARTS = 13;        // on each side of the map, of 8 tiles
const int PART_SIZE = 128;   // in pixels
const int STRIDE = PARTS * PART_SIZE + 2;  // with a border all around

Owned<GlBuffer> upload(Client& client, const void* from, int size) {
    Array<int8_t> bytes(size);
    std::memcpy(bytes.data(), from, size);
    Owned<GlBuffer> buffer = makeOwned<GlBuffer>();
    buffer->upload(client, bytes, size);
    return buffer;
}

// A part of the map, with a texture over its ground
class Part {
    Client& client_;

public:
    explicit Part(Client& client) : client_(client), texture_(platform::OpenGl::newTexture()), context_(client_.glCleaner.contextId) {
        client_.glCleaner.onCardTexture += BYTES;
        client_.gl.setTextureId(texture_);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    }
    ~Part() { client_.glCleaner.deleteTexture(texture_, BYTES, context_); }
    Part(const Part&) = delete;
    Part& operator=(const Part&) = delete;

    static const int BYTES = PART_SIZE * PART_SIZE;
    bool isOutdated = true;

    void setGround(const Grid<int>& heights, int fromX, int fromY) {
        struct { float u, v, x, height, y; } vertices[9][9];
        int indices[8][8][6];
        for (int y = 0; y <= 8; y++) {
            for (int x = 0; x <= 8; x++) vertices[y][x] = {x / 8.0f, y / 8.0f, x * 128.0f, (float)heights.at(fromX + x, fromY + y), y * 128.0f};
        }
        for (int i = 0; i < 8; i++) {
            for (int j = 0; j < 8; j++) {
                const int at = i * 9 + j, triangles[] = {at + 9, at, at + 1, at + 9, at + 1, at + 10};
                std::copy(triangles, triangles + 6, indices[i][j]);
            }
        }
        vertices_ = upload(client_, vertices, sizeof vertices);
        indices_ = upload(client_, indices, sizeof indices);
    }

    void draw(const int8_t* counts, uint8_t* pixels) {  // counts: from its first pixel on; pixels: room for as many as it has
        if (isOutdated) updateTexture(counts, pixels);
        isOutdated = false;
        client_.gl.setTextureId(texture_);
        vertices_->bindArray(client_);
        glInterleavedArrays(GL_T2F_V3F, 20, vertices_->at(0));
        client_.gl.normalArrayChanged(false);
        indices_->bindElementArray(client_);
        glDrawElements(GL_TRIANGLES, 384, GL_UNSIGNED_INT, indices_->at(0));
    }

private:
    void updateTexture(const int8_t* counts, uint8_t* pixels) {
        // Of how many pixels are in shadow in each row. As in the original, the texture stays if only their
        // places change.
        Wrapping hash;
        for (int y = 0; y < PART_SIZE; y++) {
            const int8_t* const row = counts + y * STRIDE;
            hash = hash * 255 + (PART_SIZE - (int)std::count(row, row + PART_SIZE, 0));
        }
        if (hash == hash_) return;
        hash_ = hash;
        for (int y = 0; y < PART_SIZE; y++) {
            for (int x = 0; x < PART_SIZE; x++) {
                const int8_t* const count = counts + y * STRIDE + x;
                const int shaded = *count != 0 ? 4 : (count[-1] != 0) + (count[1] != 0) + (count[-STRIDE] != 0) + (count[STRIDE] != 0);
                pixels[y * PART_SIZE + x] = (uint8_t)(shaded * 17);
            }
        }
        client_.gl.setTextureId(texture_);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_ALPHA, PART_SIZE, PART_SIZE, 0, GL_ALPHA, GL_UNSIGNED_BYTE, pixels);
    }

    int texture_, context_;
    int hash_ = -1;
    Owned<GlBuffer> vertices_, indices_;
};

} // namespace

struct ShadowMap::Hidden {
    std::vector<int8_t> counts;  // empty if there is no shadow map
    std::unique_ptr<Part> parts[PARTS][PARTS];
    uint8_t pixels[Part::BYTES];  // on their way to a texture
};

namespace {

typedef ShadowMap::Hidden Hidden;

int8_t* countAt(Hidden& my, int x, int y) { return &my.counts[y * STRIDE + x]; }

// Of the pixels in a rectangle
void setOutdated(Hidden& my, int x, int y, int width, int height) {
    for (int column = (x - 1) >> 7; column <= (x + width - 2) >> 7; column++) {
        for (int row = (y - 1) >> 7; row <= (y + height - 2) >> 7; row++) my.parts[column][row]->isOutdated = true;
    }
}

// Where something at a height throws its shadow, in pixels
int shadowAt(int fine, int height, int light) { return ((fine - ((height * light) >> 8)) >> 3) + 1; }

// The part of a shadow that is on the map
struct Overlap {
    int x, y, width, height;
    const int8_t* pixels;  // of the shadow, at x and y
    int stride;

    Overlap(Client& client, const SoftwareIndexedSprite& shadow, int fineX, int up, int fineY)
        : x(shadowAt(fineX, up, client.atmosphere.lightX) + shadow.xOffset), y(shadowAt(fineY, up, client.atmosphere.lightZ) + shadow.yOffset),
          width(shadow.width), height(shadow.height), pixels(shadow.pixels.data()), stride(shadow.width) {
        const int left = std::max(1 - x, 0), top = std::max(1 - y, 0);
        x += left;
        y += top;
        width = std::min(width - left, STRIDE - 1 - x);
        height = std::min(height - top, STRIDE - 1 - y);
        pixels += top * stride + left;
    }
    bool isEmpty() const { return width <= 0 || height <= 0; }
};

void change(Client& client, Hidden& my, const Ref<SoftwareIndexedSprite>& shadow, int fineX, int up, int fineY, int by) {
    if (shadow == nullptr || my.counts.empty()) return;
    const Overlap part(client, *shadow, fineX, up, fineY);
    if (part.isEmpty()) return;
    for (int y = 0; y < part.height; y++) {
        int8_t* const to = countAt(my, part.x, part.y + y);
        const int8_t* const from = part.pixels + y * part.stride;
        for (int x = 0; x < part.width; x++) to[x] = (int8_t)(to[x] + from[x] * by);
    }
    setOutdated(my, part.x, part.y, part.width, part.height);
}

} // namespace

ShadowMap::ShadowMap(Client& client) : client_(client), hidden(new Hidden()) {}
ShadowMap::~ShadowMap() = default;

void ShadowMap::setup() {
    Hidden& my = *hidden;
    my.counts.assign(STRIDE * STRIDE, 0);
    for (auto& column : my.parts) {
        for (std::unique_ptr<Part>& part : column) part.reset(new Part(client_));
    }
}

void ShadowMap::destroy() {
    Hidden& my = *hidden;
    my.counts.clear();
    for (auto& column : my.parts) {
        for (std::unique_ptr<Part>& part : column) part.reset();
    }
    client_.sprites.floorShadows.clear();
}

void ShadowMap::clear() {
    Hidden& my = *hidden;
    if (my.counts.empty()) return;
    std::fill(my.counts.begin(), my.counts.end(), 0);
    setOutdated(my, 1, 1, STRIDE - 2, STRIDE - 2);
}

void ShadowMap::setGround(const Grid<int>& heights) {
    Hidden& my = *hidden;
    if (my.counts.empty()) return;
    for (int column = 0; column < PARTS; column++) {
        for (int row = 0; row < PARTS; row++) my.parts[column][row]->setGround(heights, column * 8, row * 8);
    }
}

void ShadowMap::addFloor(int x, int y, int height, int shape, int rotation, bool isUnderlaySolid, bool isOverlaySolid) {
    Hidden& my = *hidden;
    if (my.counts.empty()) return;
    if (shape == GroundTile::PLAIN || isUnderlaySolid == isOverlaySolid) {
        if (isOverlaySolid) change(client_, my, client_.sprites.floorShadows[GroundTile::PLAIN], x * 128, height, y * 128, 1);
        return;
    }
    const int left = shadowAt(x * 128, height, client_.atmosphere.lightX), top = shadowAt(y * 128, height, client_.atmosphere.lightZ);
    if (left <= 0 || top <= 0 || left + 16 >= STRIDE || top + 16 >= STRIDE) return;
    const int8_t* const overlay = client_.sprites.floorShadows[shape]->pixels.data();
    for (int row = 0; row < 16; row++) {
        for (int column = 0; column < 16; column++) {
            const int fromColumn[] = {column, 15 - row, 15 - column, row}, fromRow[] = {15 - row, 15 - column, row, column};
            const int8_t pixel = overlay[fromRow[rotation] * 16 + fromColumn[rotation]];
            *countAt(my, left + column, top + row) += isOverlaySolid ? pixel : 1 - pixel;
        }
    }
    setOutdated(my, left, top, 16, 16);
}

void ShadowMap::addObject(const Ref<SoftwareIndexedSprite>& shadow, int fineX, int height, int fineY) { Hidden& my = *hidden; change(client_, my, shadow, fineX, height, fineY, 1); }

void ShadowMap::removeObject(const Ref<SoftwareIndexedSprite>& shadow, int fineX, int height, int fineY) { Hidden& my = *hidden; change(client_, my, shadow, fineX, height, fineY, -1); }

bool ShadowMap::wouldShow(const Ref<SoftwareIndexedSprite>& shadow, int fineX, int height, int fineY) {
    Hidden& my = *hidden;
    if (shadow == nullptr || my.counts.empty()) return false;
    const Overlap part(client_, *shadow, fineX, height, fineY);
    if (part.isEmpty()) return false;
    for (int y = 0; y < part.height; y += 8) {
        const int8_t* const row = countAt(my, part.x, part.y + y);
        for (int x = 0; x < part.width; x += 8) {
            if (row[x] == 0) return true;
        }
        if (row[part.width - 1] == 0) return true;
    }
    return false;
}

void ShadowMap::draw() {
    Hidden& my = *hidden;
    if (my.counts.empty()) return;
    client_.gl.setColorCombine(GL_REPLACE);
    client_.gl.setAlphaCombine(GL_REPLACE);
    client_.gl.resetTextureMatrix();
    client_.gl.setLightingEnabled(false);
    client_.materials.clear();
    glDepthMask(false);
    for (int column = 0; column < PARTS; column++) {
        for (int row = 0; row < PARTS; row++) {
            if (!client_.sceneRenderer.isAnyInView(column * 8, column * 8 + 7, row * 8, row * 8 + 7)) continue;
            glPushMatrix();
            glTranslatef(column * 1024.0f, 0.0f, row * 1024.0f);
            my.parts[column][row]->draw(countAt(my, column * PART_SIZE + 1, row * PART_SIZE + 1), my.pixels);
            glPopMatrix();
        }
    }
    glEnableClientState(GL_COLOR_ARRAY);
    glDepthMask(true);
    client_.gl.restoreLighting();
}

} // namespace rt4
