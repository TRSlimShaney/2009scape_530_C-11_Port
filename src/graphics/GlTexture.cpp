#include "graphics/GlTexture.h"

#include "client/Client.h"
#include <algorithm>
#include <vector>
#include <cstdint>

#include "cache/MediaFiles.h"
#include "core/Arithmetic.h"
#include "core/Buffer.h"
#include "graphics/GlCleaner.h"
#include "graphics/GlRenderer.h"
#include "graphics/Materials.h"
#include "graphics/Rasteriser.h"
#include "graphics/TextureDetail.h"
#include "graphics/Textures.h"

namespace rt4 {

void GlTextureHandle::create() {
    reset();
    id_ = platform::OpenGl::newTexture();
    context_ = client_.glCleaner.contextId;
}

void GlTextureHandle::setBytes(int bytes) {
    client_.glCleaner.onCardTexture += bytes - bytes_;
    bytes_ = bytes;
}

void GlTextureHandle::reset() {
    if (id_ != -1) client_.glCleaner.deleteTexture(id_, bytes_, context_);
    id_ = -1;
    bytes_ = 0;
}

namespace {

void setFilters(GLint smaller) {
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, smaller);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
}

// Each pixel becomes the average of the 3 by 3 around it; the other side is next to the edge.
Array<int> blur(const Array<int>& pixels, int size) {
    Array<int> blurred(size * size);
    const int mask = size - 1;
    for (int y = 0; y < size; y++) {
        const int* const rows[] = {&pixels[((y - 1) & mask) * size], &pixels[y * size], &pixels[((y + 1) & mask) * size]};
        for (int x = 0; x < size; x++) {
            int red = 0, green = 0, blue = 0;
            for (const int* row : rows)
                for (int i = x - 1; i <= x + 1; i++) {
                    const int pixel = row[i & mask];
                    red += (pixel >> 16) & 0xFF;
                    green += (pixel >> 8) & 0xFF;
                    blue += pixel & 0xFF;
                }
            blurred[y * size + x] = (red / 9) << 16 | (green / 9) << 8 | (blue / 9);
        }
    }
    return blurred;
}

// spare: for the next one, as large as the largest so far
template <typename T>
void move(Array<T>& pixels, Array<T>& spare, int size, int offsetX, int offsetY) {
    if (spare == nullptr || spare.length() < pixels.length()) spare = Array<T>(pixels.length());
    for (int y = 0; y < size; y++) {
        const T* const from = &pixels[((y + offsetY) & (size - 1)) * size];
        T* const to = &spare[y * size];
        for (int x = 0; x < size; x++) to[x] = from[(x + offsetX) & (size - 1)];
    }
    std::swap(pixels, spare);
}

} // namespace

GlTexture::GlTexture(Client& client, int id, const Array<int8_t>& data) : id(id), handle_(client) {
    Buffer buffer(data);
    texture_.reset(new Texture(buffer));
    blurred_ = buffer.g1() == 1;
    transposed_ = buffer.g1() == 1;
    repeatsX_ = buffer.g1() == 1;
    repeatsY_ = buffer.g1() == 1;
    static const GLenum COMBINES[] = {GL_MODULATE, GL_ADD, GL_SUBTRACT, GL_ADD_SIGNED};
    colorCombine_ = COMBINES[buffer.g1() & 0x3];
    scrollX_ = buffer.g1b();
    scrollY_ = buffer.g1b();
    const int mipmaps = (buffer.g1() >> 4) & 0xF;
    mipmaps_ = mipmaps == 1 ? DRAWN : mipmaps == 2 ? GENERATED : NO_MIPMAPS;
}

GlTexture::~GlTexture() = default;

Array<int> GlTexture::getPixels(Textures& textures, int size) const {
    return isReady(textures) ? texture_->drawArgb(size, transposed_, false, 1.0, &textures) : Array<int>();
}

Array<int8_t> GlTexture::drawRgba(Textures& textures, int size) const { return texture_->drawRgba(size, transposed_, 0.7, &textures); }

namespace {

int numberOf(int id, int size, float brightness) { return (id * 2 + (size == 128)) * 16 + truncToInt(brightness * 10.0f + 0.5f); }

} // namespace

Texels GlTexture::keptPixels(Textures& textures, int size, float brightness) const {
    if (textures.media() == nullptr) return nullptr;
    const Array<int8_t> bytes = textures.media()->read(MediaFiles::SD_TEXTURE, numberOf(id, size, brightness), textures.source());
    if (bytes == nullptr) return nullptr;
    MediaBytes from(bytes);
    int32_t count = 0;
    from.one(count);
    Texels kept;
    from.all(kept.colors, count);
    from.all(kept.places, size * size);
    return kept;
}

Texels GlTexture::keep(Textures& textures, int size, float brightness, const Array<int>& pixels) const {
    if (textures.media() == nullptr) return pixels;
    Texels made = Texels::ofPixels(pixels);
    MediaBytes out;
    int32_t count = made.colors.length();
    out.one(count);
    out.all(made.colors, count);
    out.all(made.places, size * size);
    textures.media()->write(MediaFiles::SD_TEXTURE, numberOf(id, size, brightness), textures.source(), out.bytes.data(), (int)out.bytes.size());
    return made;
}

Array<int8_t> GlTexture::keptRgba(Textures& textures, int size) const {
    MediaFiles* const media = textures.media();
    if (media == nullptr) return nullptr;
    const int number = id * 2 + (size == 128), source = textures.source();
    const Array<int8_t> kept = media->read(MediaFiles::HD_TEXTURE, number, source);
    if (kept != nullptr) return kept;
    std::vector<int8_t> all;
    for (int levelSize = size; levelSize > 0; levelSize = mipmaps_ == DRAWN ? levelSize >> 1 : 0) {
        const Array<int8_t> level = drawRgba(textures, levelSize);
        all.insert(all.end(), level.begin(), level.end());
    }
    media->write(MediaFiles::HD_TEXTURE, number, source, all.data(), (int)all.size());
    const Array<int8_t> made((int)all.size());
    std::copy(all.begin(), all.end(), made.begin());
    return made;
}

bool GlTexture::prepareMedia(Textures& textures, int size, const float* brightnesses, int count) {
    if (!isReady(textures)) return false;
    for (int i = 0; i < count; i++) if (keptPixels(textures, size, brightnesses[i]) == nullptr) getMovingPixels(textures, size, brightnesses[i]);
    return keptRgba(textures, size) != nullptr;
}

Texels GlTexture::getMovingPixels(Textures& textures, int size, float brightness) {
    drawn_ = true;
    if (moving_ == nullptr || movingBrightness_ != brightness) {
        moving_ = keptPixels(textures, size, brightness);
        movingBrightness_ = brightness;
        if (moving_ != nullptr) return moving_;
        if (!isReady(textures)) return nullptr;
        Array<int> pixels = texture_->drawArgb(size, transposed_, true, (double)brightness, &textures);
        if (blurred_) pixels = blur(pixels, size);
        moving_ = keep(textures, size, brightness, pixels);
    }
    return moving_;
}

void GlTexture::scroll(Client& client, int time) {
    if (!drawn_) return;
    drawn_ = false;
    if (moving_ == nullptr || (scrollX_ == 0 && scrollY_ == 0)) return;
    const int size = moving_.length() == 64 * 64 ? 64 : 128;
    const int offsetX = time * scrollX_, offsetY = time * scrollY_;
    // as in the original, a small one may get the array of a large one here
    if (moving_.places != nullptr) move(moving_.places, client.gl.scrolledPlaces, size, offsetX, offsetY);
    else move(moving_.colors, client.gl.scrolledPixels, size, offsetX, offsetY);
}

void GlTexture::upload(Client& client, Textures& textures, int size) {
    handle_.create();
    client.gl.setTextureId(handle_.id());
    // Not in the original: the texture detail setting, which makes the image larger
    Array<int8_t> rgba;
    const int scale = mipmaps_ == GENERATED ? client.textureDetail.create(*this, size, textures, rgba) : 1;
    const int8_t* kept = nullptr;  // the next smaller one
    if (scale == 1 && rgba == nullptr) {
        rgba = keptRgba(textures, size);
        if (rgba == nullptr) rgba = drawRgba(textures, size);
        else kept = rgba.data();
    }
    int bytes = size * size * 4 * scale * scale;
    if (mipmaps_ == GENERATED) {
        if (scale == 1) {
            glTexStorage2D(GL_TEXTURE_2D, 4, GL_RGBA8, size, size);
            glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, size, size, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
            glGenerateMipmap(GL_TEXTURE_2D);
        }
        setFilters(GL_LINEAR_MIPMAP_LINEAR);
        bytes = bytes * 4 / 3;
    } else if (mipmaps_ == DRAWN) {
        int level = 0;
        for (int levelSize = size; levelSize > 0; levelSize >>= 1) {
            if (level > 0 && kept == nullptr) rgba = drawRgba(textures, levelSize);
            glTexImage2D(GL_TEXTURE_2D, level++, GL_RGBA, levelSize, levelSize, 0, GL_RGBA, GL_UNSIGNED_BYTE, kept != nullptr ? kept : rgba.data());
            if (kept != nullptr) kept += levelSize * levelSize * 4;
        }
        setFilters(GL_LINEAR_MIPMAP_LINEAR);
        bytes = bytes * 4 / 3;
    } else {
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, size, size, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
        setFilters(GL_LINEAR);
    }
    handle_.setBytes(bytes);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, repeatsX_ ? GL_REPEAT : GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, repeatsY_ ? GL_REPEAT : GL_CLAMP_TO_EDGE);
}

bool GlTexture::bind(Client& client, Textures& textures, int size) {
    if (!wasReady_ && !isReady(textures)) return false;
    wasReady_ = true;
    const int replaced = client.materials.replaced();
    if ((replaced & Materials::TEXTURE) == 0) {
        if (!handle_.exists() || TextureDetail::finished(*this)) upload(client, textures, size);
        else client.gl.setTextureId(handle_.id());
    }
    if ((replaced & Materials::COLORS) == 0) client.gl.setColorCombine(colorCombine_);
    if ((replaced & Materials::ALPHA) == 0) client.gl.setAlphaCombine(GL_MODULATE);
    if ((replaced & Materials::MATRIX) == 0) {
        const auto moved = [size, &client](int speed) { return (float)(speed * client.gl.animationClock) / (float)size; };
        if (scrollX_ == 0 && scrollY_ == 0) client.gl.resetTextureMatrix();
        else client.gl.translateTextureMatrix(moved(scrollX_), moved(scrollY_), 0.0f);
    }
    return true;
}

SolidColorTexture::SolidColorTexture(Client& client, int hsl) : handle_(client) {
    handle_.create();
    client.gl.setTextureId(handle_.id());
    const int rgb = client.rasteriser.palette[hsl];
    const uint8_t rgba[4] = {(uint8_t)(rgb >> 16), (uint8_t)(rgb >> 8), (uint8_t)rgb, 255};
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
    setFilters(GL_LINEAR);
    handle_.setBytes((int)sizeof rgba);
}

void SolidColorTexture::bind(Client& client) const {
    const int replaced = client.materials.replaced();
    if ((replaced & Materials::TEXTURE) == 0) client.gl.setTextureId(handle_.id());
    if ((replaced & Materials::COLORS) == 0) client.gl.setColorCombine(GL_MODULATE);
    if ((replaced & Materials::ALPHA) == 0) client.gl.setAlphaCombine(GL_MODULATE);
}

} // namespace rt4
