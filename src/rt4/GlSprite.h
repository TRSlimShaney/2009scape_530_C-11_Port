#ifndef RT4_GLSPRITE_H
#define RT4_GLSPRITE_H

#include "jvm/jvm.h"
#include "rt4/Sprite.h"

namespace rt4 {

class SoftwareSprite;

class GlSprite : public Sprite {
public:
    int powerOfTwoWidth{};
    int powerOfTwoHeight{};
    int contextId{};
    int textureDataSize = 0;
    int textureId = -1;
    jvm::JArray<int> pixels;
    int displayListId = -1;
    int filterMode = 0;

    GlSprite(int innerWidth, int innerHeight, int xOffset, int yOffset, int width, int height, jvm::JArray<int> pixels);
    explicit GlSprite(jvm::Ref<SoftwareSprite> src);
    virtual ~GlSprite();

    using Sprite::renderAlpha;
    void setTextureFilter(int mode);
    void renderClipped(int x, int y, jvm::Ref<GlSprite> clipMask);
    void renderTiledAlpha(int x, int y, int alpha, int tilesX, int tilesY);
    void renderRotatedTransparent(int x, int y, int destWidth, int destHeight, int srcX, int srcY, int angle, int zoom, jvm::Ref<GlSprite> clipMask);
    virtual void renderHorizontalFlip(int x, int y) override;
    virtual void render(int x, int y) override;
    void renderRotatedFixed(int centerX, int centerY, int angle);
    virtual void renderResized(int x, int y, int destWidth, int destHeight) override;
    virtual void drawPixels(int x, int y) override;
    void finalize();
    virtual void drawRotatedScaled(int pivotX, int pivotY, int centerX, int centerY, int angle, int scale) override;
    virtual void renderAlpha(int x, int y, int destWidth, int destHeight, int alpha) override;
    void renderTiled(int x, int y, int tilesX, int tilesY);
    virtual void uploadPixels(jvm::JArray<int> srcPixels);
    virtual void renderAlpha(int x, int y, int alpha) override;
    void compileDisplayList();

protected:
    // Java's constructors call uploadPixels virtually, so a subclass's override (GlAlphaSprite's)
    // uploads the texture. A C++ base constructor would run GlSprite::uploadPixels instead: a subclass
    // that overrides it constructs through these, which only set the fields, then calls upload().
    struct Deferred {};
    GlSprite(Deferred, int innerWidth, int innerHeight, int xOffset, int yOffset, int width, int height, jvm::JArray<int> pixels);
    GlSprite(Deferred, jvm::Ref<SoftwareSprite> src);
    void upload();  // the rest of the Java constructors: uploadPixels(pixels), compileDisplayList()
};

} // namespace rt4

#endif
