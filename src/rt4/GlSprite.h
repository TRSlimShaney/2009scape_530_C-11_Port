// rt4/GlSprite.java -> C++11. Hand-ported.
#ifndef RT4_GLSPRITE_H
#define RT4_GLSPRITE_H

#include "jvm/jvm.h"
#include "rt4/Sprite.h"

namespace rt4 {

class SoftwareSprite;

// client!cf
class GlSprite : public Sprite {  // Java class
public:
    jint powerOfTwoWidth{};  // client!cf.O I
    jint powerOfTwoHeight{};  // client!cf.cb I
    jint contextId{};  // client!cf.db I
    jint textureDataSize = 0;  // client!cf.L I
    jint textureId = -1;  // client!cf.ab I
    jvm::JArray<jint> pixels;
    jint displayListId = -1;  // client!cf.Z I
    jint filterMode = 0;  // client!cf.bb I

    GlSprite(jint innerWidth, jint innerHeight, jint xOffset, jint yOffset, jint width, jint height, jvm::JArray<jint> pixels);  // client!cf.<init> (IIIIII[I)V
    explicit GlSprite(jvm::Ref<SoftwareSprite> src);  // client!cf.<init> (Lclient!mm;)V
    virtual ~GlSprite();

    using Sprite::renderAlpha;
    void setTextureFilter(jint mode);  // client!cf.d (I)V
    void renderClipped(jint x, jint y, jvm::Ref<GlSprite> clipMask);  // client!cf.a (IILclient!cf;)V
    void renderTiledAlpha(jint x, jint y, jint alpha, jint tilesX, jint tilesY);  // client!cf.c (IIIII)V
    void renderRotatedTransparent(jint x, jint y, jint destWidth, jint destHeight, jint srcX, jint srcY, jint angle, jint zoom, jvm::Ref<GlSprite> clipMask);  // client!cf.a (IIIIIIIILclient!cf;)V
    virtual void renderHorizontalFlip(jint x, jint y) override;  // client!cf.d (II)V
    virtual void render(jint x, jint y) override;  // client!cf.e (II)V
    void renderRotatedFixed(jint centerX, jint centerY, jint angle);  // client!cf.b (IIIIII)V
    virtual void renderResized(jint x, jint y, jint destWidth, jint destHeight) override;  // client!cf.a (IIII)V
    virtual void drawPixels(jint x, jint y) override;  // client!cf.c (II)V
    void finalize();  // client!cf.finalize ()V
    virtual void drawRotatedScaled(jint pivotX, jint pivotY, jint centerX, jint centerY, jint angle, jint scale) override;  // client!cf.a (IIIIII)V
    virtual void renderAlpha(jint x, jint y, jint destWidth, jint destHeight, jint alpha) override;  // client!cf.b (IIIII)V
    void renderTiled(jint x, jint y, jint tilesX, jint tilesY);  // client!cf.b (IIII)V
    virtual void uploadPixels(jvm::JArray<jint> srcPixels);  // client!cf.a ([I)V
    virtual void renderAlpha(jint x, jint y, jint alpha) override;  // client!cf.a (III)V
    void compileDisplayList();  // client!cf.a ()V

protected:
    // Java's constructors call uploadPixels virtually, so a subclass's override (GlAlphaSprite's)
    // uploads the texture. A C++ base constructor would run GlSprite::uploadPixels instead: a subclass
    // that overrides it constructs through these, which only set the fields, then calls upload().
    struct Deferred {};
    GlSprite(Deferred, jint innerWidth, jint innerHeight, jint xOffset, jint yOffset, jint width, jint height, jvm::JArray<jint> pixels);
    GlSprite(Deferred, jvm::Ref<SoftwareSprite> src);
    void upload();  // the rest of the Java constructors: uploadPixels(pixels), compileDisplayList()
};

} // namespace rt4

#endif
