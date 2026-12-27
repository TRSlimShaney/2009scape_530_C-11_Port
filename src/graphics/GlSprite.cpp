#include "graphics/GlSprite.h"

#include "client/Client.h"
#include <cmath>
#include <vector>

#include "core/Arithmetic.h"
#include "core/Object.h"
#include "graphics/GlRaster.h"
#include "graphics/GlRenderer.h"
#include "graphics/HudFilter.h"
#include "graphics/SoftwareSprite.h"
#include "platform/OpenGL.h"

namespace rt4 {

namespace {

// The pixels with an opacity, also if the sprite has none
std::vector<int> argb(const SoftwareSprite& sprite) {
    std::vector<int> pixels(sprite.pixels.begin(), sprite.pixels.end());
    if (!sprite.hasOpacity()) {
        for (int& pixel : pixels)
            if (pixel != 0) pixel |= (int)0xFF000000;
    }
    return pixels;
}

// A rectangle on the screen, with the texture from 0, 0 to right, bottom
void rectangle(Client& client, int x, int y, int width, int height, float right, float bottom) {
    const float left = (float)x, top = (float)(client.gl.canvasHeight - y);
    glBegin(GL_TRIANGLE_FAN);
    glTexCoord2f(right, 0.0f);
    glVertex2f(left + (float)width, top);
    glTexCoord2f(0.0f, 0.0f);
    glVertex2f(left, top);
    glTexCoord2f(0.0f, bottom);
    glVertex2f(left, top - (float)height);
    glTexCoord2f(right, bottom);
    glVertex2f(left + (float)width, top - (float)height);
    glEnd();
}

void setOpacity(int alpha) { glColor4f(1.0f, 1.0f, 1.0f, (float)alpha / 256.0f); }

} // namespace

GlSprite::GlSprite(Client& client, const SoftwareSprite& sprite) : Sprite(sprite), texture_(client, argb(sprite).data(), sprite.width, sprite.height) {}

void GlSprite::render(Client& client, int x, int y) {
    client.gl.begin2DReplace();
    texture_.choose();
    const HudFilter filter(client, 0, 0, width, height, 0);
    texture_.draw(x + xOffset, y + yOffset);
}

void GlSprite::renderAlpha(Client& client, int x, int y, int alpha) {
    client.gl.begin2DModulate();
    texture_.choose();
    const HudFilter filter(client, 0, 0, width, height, HudFilter::Sharp::TINT);
    setOpacity(alpha);
    texture_.draw(x + xOffset, y + yOffset);
}

void GlSprite::renderHorizontalFlip(Client& client, int x, int y) {
    client.gl.begin2DReplace();
    texture_.choose();
    const HudFilter filter(client, 0, 0, width, height, 0);
    const float left = (float)(x + xOffset), top = (float)(client.gl.canvasHeight - y - yOffset);
    glBegin(GL_TRIANGLE_FAN);
    glTexCoord2f(0.0f, 0.0f);
    glVertex2f(left + (float)width, top);
    glTexCoord2f(texture_.right, 0.0f);
    glVertex2f(left, top);
    glTexCoord2f(texture_.right, texture_.bottom);
    glVertex2f(left, top - (float)height);
    glTexCoord2f(0.0f, texture_.bottom);
    glVertex2f(left + (float)width, top - (float)height);
    glEnd();
}

void GlSprite::renderResized(Client& client, int x, int y, int boxWidth, int boxHeight) {
    if (boxWidth <= 0 || boxHeight <= 0) return;
    client.gl.begin2DReplace();
    texture_.choose(true);
    const Stretched to = stretch(x, y, boxWidth, boxHeight);
    rectangle(client, to.x, to.y, to.width, to.height, texture_.right, texture_.bottom);
}

void GlSprite::renderAlpha(Client& client, int x, int y, int boxWidth, int boxHeight, int alpha) {
    if (boxWidth <= 0 || boxHeight <= 0) return;
    client.gl.begin2DModulate();
    texture_.choose();
    const HudFilter filter(client, 0, 0, width, height, HudFilter::Sharp::TINT);
    setOpacity(alpha);
    const Stretched to = stretch(x, y, boxWidth, boxHeight);
    rectangle(client, to.x, to.y, to.width, to.height, texture_.right, texture_.bottom);
}

void GlSprite::renderAngled(Client& client, int x, int y, int angle, int zoom) {
    client.gl.begin2DReplace();
    texture_.choose();
    const HudFilter filter(client, 0, 0, width, height, 0);
    // In 16ths of a pixel, as in the software renderer
    const int centerX = (x << 4) + ((innerWidth << 3) & 0xF), centerY = (y << 4) + ((innerHeight << 3) & 0xF);
    const int pivotX = (innerWidth << 3) - (xOffset << 4), pivotY = (innerHeight << 3) - (yOffset << 4);
    glTranslatef((float)centerX / 16.0f, (float)client.gl.canvasHeight - (float)centerY / 16.0f, 0.0f);
    glRotatef((float)angle * 0.005493164f, 0.0f, 0.0f, 1.0f);
    if (zoom != 4096) glScalef((float)zoom / 4096.0f, (float)zoom / 4096.0f, 0.0f);
    glTranslatef((float)-pivotX / 16.0f, (float)pivotY / 16.0f, 0.0f);
    texture_.drawList();
    glLoadIdentity();
}

void GlSprite::renderRotatedFixed(Client& client, int centerX, int centerY, int angle) {
    client.gl.begin2DReplace();
    texture_.choose(true);
    const HudFilter filter(client, 0, 0, width, height, 0);
    glTranslatef((float)centerX / 16.0f, (float)client.gl.canvasHeight - (float)centerY / 16.0f, 0.0f);
    glRotatef((float)-angle * 0.005493164f, 0.0f, 0.0f, 1.0f);
    glTranslatef((float)(xOffset - 15), (float)(15 - yOffset), 0.0f);
    texture_.drawList();
    glLoadIdentity();
}

void GlSprite::tile(Client& client, int x, int y, int tilesX, int tilesY) {
    rectangle(client, x + xOffset, y + yOffset, width * tilesX, height * tilesY, texture_.right * (float)tilesX, texture_.bottom * (float)tilesY);
}

void GlSprite::renderTiled(Client& client, int x, int y, int tilesX, int tilesY) {
    client.gl.begin2DReplace();
    texture_.choose();
    const HudFilter filter(client, 0, 0, width, height, HudFilter::Sharp::TILE);
    tile(client, x, y, tilesX, tilesY);
}

void GlSprite::renderTiledAlpha(Client& client, int x, int y, int alpha, int tilesX, int tilesY) {
    client.gl.begin2DModulate();
    texture_.choose();
    const HudFilter filter(client, 0, 0, width, height, HudFilter::Sharp::TINT | HudFilter::Sharp::TILE);
    setOpacity(alpha);
    tile(client, x, y, tilesX, tilesY);
}

void GlSprite::renderClipped(Client& client, int x, int y, const Ref<GlSprite>& clipMask) {
    if (clipMask == nullptr) return;
    client.gl.begin2DReplace();
    texture_.choose();
    const HudFilter filter(client, 0, 0, width, height, HudFilter::Sharp::MASK);
    const SpriteMask mask(clipMask);
    // The original leaves the offset out of the mask's place.
    const auto corner = [&](int dx, int dy) {
        mask.at(client, x + dx, y + dy);
        glTexCoord2f(dx == 0 ? 0.0f : texture_.right, dy == 0 ? 0.0f : texture_.bottom);
        glVertex2f((float)(x + xOffset + dx), (float)(client.gl.canvasHeight - y - yOffset - dy));
    };
    glBegin(GL_TRIANGLE_FAN);
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
    corner(width, 0);
    corner(0, 0);
    corner(0, height);
    corner(width, height);
    glEnd();
}

void GlSprite::renderRotated(Client& client, int x, int y, int width, int height, int anchorX, int anchorY, int angle, int zoom, const Ref<GlSprite>& clipMask) {
    if (clipMask == nullptr) return;
    client.gl.begin2DReplace();
    texture_.choose(true);
    const HudFilter filter(client, 0, 0, this->width, this->height, HudFilter::Sharp::MASK);
    const SpriteMask mask(clipMask);
    const int sine = (truncToInt(std::sin((double)angle / 326.11) * 65536.0) * zoom) >> 8;
    const int cosine = (truncToInt(std::cos((double)angle / 326.11) * 65536.0) * zoom) >> 8;
    const int halfWidth = width / 2, halfHeight = height / 2;
    // sideX, sideY: -1 for the left and the top, 1 for the right and the bottom
    const auto corner = [&](int sideX, int sideY) {
        const int fromX = sideX * halfWidth, fromY = sideY * halfHeight;
        const int right = sideX < 0 ? 0 : 1, below = sideY < 0 ? 0 : 1;
        glMultiTexCoord2f(GL_TEXTURE1, right ? clipMask->texture_.right : 0.0f, below ? clipMask->texture_.bottom : 0.0f);
        glTexCoord2f((float)((anchorX << 16) + fromY * sine + fromX * cosine) / ((float)texture_.width * 65536.0f),
                     (float)((anchorY << 16) + (fromY * cosine - fromX * sine)) / ((float)texture_.height * 65536.0f));
        glVertex2f((float)(x + right * width), (float)(client.gl.canvasHeight - y - below * height));
    };
    glBegin(GL_TRIANGLE_FAN);
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
    corner(1, -1);
    corner(-1, -1);
    corner(-1, 1);
    corner(1, 1);
    glEnd();
}

SpriteMask::SpriteMask(const Ref<GlSprite>& mask) : mask_(mask) {
    glActiveTexture(GL_TEXTURE1);
    glEnable(GL_TEXTURE_2D);
    mask_->texture_.chooseForMask();
    glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_RGB, GL_REPLACE);
    glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE0_RGB, GL_PREVIOUS);
}

SpriteMask::~SpriteMask() {
    glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_RGB, GL_MODULATE);
    glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE0_RGB, GL_TEXTURE);
    glDisable(GL_TEXTURE_2D);
    glActiveTexture(GL_TEXTURE0);
}

void SpriteMask::at(Client& client, int x, int y) const {
    glMultiTexCoord2f(GL_TEXTURE1, (float)(x - client.glRaster.clipLeft) / (float)mask_->texture_.width,
                      (float)(y - client.glRaster.clipTop) / (float)mask_->texture_.height);
}

} // namespace rt4
