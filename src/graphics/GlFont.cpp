#include "graphics/GlFont.h"

#include "client/Client.h"
#include <algorithm>
#include <cstdint>
#include <vector>

#include "core/Array.h"
#include "core/Errors.h"
#include "core/IntUtils.h"
#include "graphics/GlCleaner.h"
#include "graphics/GlRaster.h"
#include "graphics/GlRenderer.h"
#include "graphics/GlSprite.h"
#include "graphics/HudFilter.h"
#include "graphics/SpriteFile.h"
#include "platform/OpenGL.h"

namespace rt4 {

GlFont::GlFont(Client& client, const Array<int8_t>& data, const SpriteFile& sprites) : Font(data, sprites), client_(client), texture_(platform::OpenGl::newTexture()), context_(client_.glCleaner.contextId) {
    int cell = 0;
    for (const Glyph& glyph : glyphs_) cell = std::max(cell, std::max(glyph.width, glyph.height));
    textureSize_ = ints::roundUpToPowerOf2(cell * 16);
    cell = textureSize_ / 16;

    std::vector<uint8_t> texture(textureSize_ * textureSize_ * 2);  // brightness and opacity
    for (int i = 0; i < 256; i++) {
        const int8_t* from = sprites.frames[i].pixels.data();
        for (int y = 0; y < glyphs_[i].height; y++) {
            uint8_t* to = texture.data() + ((i / 16 * cell + y) * textureSize_ + i % 16 * cell) * 2;
            for (int x = 0; x < glyphs_[i].width; x++, to += 2) to[0] = to[1] = *from++ == 0 ? 0 : 255;
        }
    }
    client_.gl.setTextureId(texture_);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_LUMINANCE_ALPHA, textureSize_, textureSize_, 0, GL_LUMINANCE_ALPHA, GL_UNSIGNED_BYTE, texture.data());
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    client_.glCleaner.onCard2d += (int)texture.size();

    for (int i = 0; i < 256; i++) {
        const float width = (float)glyphs_[i].width, height = (float)glyphs_[i].height;
        const float left = (float)(i % 16) / 16.0f, top = (float)(i / 16) / 16.0f;
        const float right = left + width / (float)textureSize_, bottom = top + height / (float)textureSize_;
        lists_[i] = glGenLists(1);
        glNewList(lists_[i], GL_COMPILE);
        glBegin(GL_TRIANGLE_FAN);
        glTexCoord2f(right, top);
        glVertex2f(width, 0.0f);
        glTexCoord2f(left, top);
        glVertex2f(0.0f, 0.0f);
        glTexCoord2f(left, bottom);
        glVertex2f(0.0f, -height);
        glTexCoord2f(right, bottom);
        glVertex2f(width, -height);
        glEnd();
        glEndList();
    }
}

GlFont::~GlFont() {
    client_.glCleaner.deleteTexture2d(texture_, textureSize_ * textureSize_ * 2, context_);
    for (int list : lists_) client_.glCleaner.deleteList(list, context_);
}

void GlFont::setLineMask(Client& client, const Ref<GlSprite>& mask) {
    if (mask->height != client.glRaster.clipBottom - client.glRaster.clipTop) throw ArgumentError();
    client.gl.lineMask = mask;
}

void GlFont::clearLineMask(Client& client) { client.gl.lineMask = nullptr; }

void GlFont::drawGlyph(Client& client, int character, int x, int y, int color, int alpha) {
    const Glyph& glyph = glyphs_[character];
    const int cell = textureSize_ / 16, column = character % 16, row = character / 16;
    const bool masked = client_.gl.lineMask != nullptr && alpha == 256;
    client_.gl.begin2DModulate();
    client_.gl.setTextureId(texture_);
    const HudFilter filter(client_, column * cell, row * cell, glyph.width, glyph.height, HudFilter::Sharp::TINT | (masked ? HudFilter::Sharp::MASK : 0));
    glColor4ub((uint8_t)(color >> 16), (uint8_t)(color >> 8), (uint8_t)color, (uint8_t)std::min(alpha, 255));
    if (!masked) {
        glTranslatef((float)x, (float)(client_.gl.canvasHeight - y), 0.0f);
        glCallList(lists_[character]);
        glLoadIdentity();
        return;
    }
    const SpriteMask mask(client_.gl.lineMask);
    const auto corner = [&](int dx, int dy) {
        mask.at(client_, x + dx, y + dy);
        glTexCoord2f((float)column / 16.0f + (float)dx / (float)textureSize_, (float)row / 16.0f + (float)dy / (float)textureSize_);
        glVertex2f((float)(x + dx), (float)(client_.gl.canvasHeight - y - dy));
    };
    glBegin(GL_TRIANGLE_FAN);
    corner(glyph.width, 0);
    corner(0, 0);
    corner(0, glyph.height);
    corner(glyph.width, glyph.height);
    glEnd();
}

} // namespace rt4
