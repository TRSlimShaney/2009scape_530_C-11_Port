#include "graphics/SpriteTexture.h"

#include "client/Client.h"
#include <cstdint>
#include <vector>

#include "core/IntUtils.h"
#include "graphics/GlCleaner.h"
#include "graphics/GlRenderer.h"
#include "platform/OpenGL.h"

namespace rt4 {

SpriteTexture::SpriteTexture(Client& client, const int* argb, int spriteWidth, int spriteHeight)
    : client_(client), width(ints::roundUpToPowerOf2(spriteWidth)), height(ints::roundUpToPowerOf2(spriteHeight)),
      right((float)spriteWidth / (float)width), bottom((float)spriteHeight / (float)height),
      texture_(platform::OpenGl::newTexture()), list_(glGenLists(1)), context_(client_.glCleaner.contextId), bytes_(width * height * 4) {
    std::vector<uint8_t> rgba(bytes_);
    for (int y = 0; y < spriteHeight; y++) {
        uint8_t* to = rgba.data() + y * width * 4;
        for (int x = 0; x < spriteWidth; x++) {
            const int color = *argb++;
            *to++ = (uint8_t)(color >> 16);
            *to++ = (uint8_t)(color >> 8);
            *to++ = (uint8_t)color;
            *to++ = (uint8_t)(color >> 24);
        }
    }
    client_.gl.setTextureId(texture_);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
    client_.glCleaner.onCard2d += bytes_;

    glNewList(list_, GL_COMPILE);
    glBegin(GL_TRIANGLE_FAN);
    glTexCoord2f(right, 0.0f);
    glVertex2f((float)spriteWidth, 0.0f);
    glTexCoord2f(0.0f, 0.0f);
    glVertex2f(0.0f, 0.0f);
    glTexCoord2f(0.0f, bottom);
    glVertex2f(0.0f, (float)-spriteHeight);
    glTexCoord2f(right, bottom);
    glVertex2f((float)spriteWidth, (float)-spriteHeight);
    glEnd();
    glEndList();
}

SpriteTexture::~SpriteTexture() {
    client_.glCleaner.deleteTexture2d(texture_, bytes_, context_);
    client_.glCleaner.deleteList(list_, context_);
}

void SpriteTexture::setSmooth(bool smooth) const {
    if (smooth_ == (int)smooth) return;
    smooth_ = smooth;
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, smooth ? GL_LINEAR : GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, smooth ? GL_LINEAR : GL_NEAREST);
}

void SpriteTexture::choose(bool smooth) const {
    client_.gl.setTextureId(texture_);
    setSmooth(smooth);
}

void SpriteTexture::chooseForMask() const {
    glBindTexture(GL_TEXTURE_2D, texture_);
    setSmooth(false);
}

void SpriteTexture::draw(int x, int y) const {
    glTranslatef((float)x, (float)(client_.gl.canvasHeight - y), 0.0f);
    drawList();
    glLoadIdentity();
}

void SpriteTexture::drawList() const { glCallList(list_); }

} // namespace rt4
