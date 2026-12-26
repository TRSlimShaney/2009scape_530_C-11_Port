#ifndef RT4_GLSPRITE_H
#define RT4_GLSPRITE_H

#include "core/Object.h"
#include "graphics/Sprite.h"
#include "graphics/SpriteTexture.h"

namespace rt4 {

class SoftwareSprite;

// A sprite on the graphics card
class GlSprite : public Sprite {
public:
    explicit GlSprite(const SoftwareSprite& sprite);

    virtual void render(int x, int y) override;
    virtual void renderAlpha(int x, int y, int alpha) override;
    virtual void renderHorizontalFlip(int x, int y) override;
    virtual void renderResized(int x, int y, int boxWidth, int boxHeight) override;
    virtual void renderAlpha(int x, int y, int boxWidth, int boxHeight, int alpha) override;
    virtual void renderAngled(int x, int y, int angle, int zoom) override;
    virtual void drawPixels(int x, int y) override { render(x, y); }

    // Next to and below itself, for one whose size is a power of two
    void renderTiled(int x, int y, int tilesX, int tilesY);
    void renderTiledAlpha(int x, int y, int alpha, int tilesX, int tilesY);
    // mask: a sprite at the corner of the clip; only where that has pixels is this one drawn. Nothing
    // is without one.
    void renderClipped(int x, int y, const Ref<GlSprite>& mask);
    // As SoftwareSprite's renderRotated
    void renderRotated(int x, int y, int width, int height, int anchorX, int anchorY, int angle, int zoom, const Ref<GlSprite>& mask);
    // centerX, centerY: in 16ths of a pixel
    void renderRotatedFixed(int centerX, int centerY, int angle);

private:
    friend class SpriteMask;
    void tile(int x, int y, int tilesX, int tilesY);

    SpriteTexture texture_;
};

// While one exists, what is drawn is only drawn where the mask, a sprite at the corner of the clip, has
// pixels. Its texture coordinates go to GL_TEXTURE1.
class SpriteMask {
public:
    explicit SpriteMask(const Ref<GlSprite>& mask);
    ~SpriteMask();
    SpriteMask(const SpriteMask&) = delete;
    SpriteMask& operator=(const SpriteMask&) = delete;

    void at(int x, int y) const;  // the texture coordinates of a place on the screen

private:
    const Ref<GlSprite> mask_;
};

} // namespace rt4

#endif
