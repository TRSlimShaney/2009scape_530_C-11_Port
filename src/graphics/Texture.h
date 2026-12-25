#ifndef RT4_TEXTURE_H
#define RT4_TEXTURE_H

#include "jvm/jvm.h"

namespace rt4 {

class Buffer;
class Js5;
class TextureOp;
class TextureProvider;

class Texture : public Object {
public:
    static Array<int> brightnessMap;
    static constexpr int spriteGroupId = -1;
    static double brightness;
    static Ref<TextureProvider> provider;
    static int width;
    static Ref<Js5> spritesArchive;
    static int height;
    static Array<int> widthFractions;
    static int heightMask;
    static int widthMask;
    static int widthScale;
    static Array<int> heightFractions;
    Array<int> requiredTextureIds;
    Array<int> requiredSpriteIds;
    Ref<TextureOp> colorOp;
    Ref<TextureOp> alphaOp;
    Array<Ref<TextureOp>> operations;

    explicit Texture(Ref<Buffer> buf);
    virtual ~Texture();

    static void setBrightness(double value);
    static Ref<TextureOp> decodeTextureOp(Ref<Buffer> buf);
    static Ref<TextureOp> create(int type);
    static void setSize(int height, int newWidth);
    Array<int> generateArgbPixels(int texHeight, bool transpose, int texWidth, double brightnessValue, Ref<Js5> sprites, Ref<TextureProvider> texProvider, bool flipX);
    Array<int8_t> generateRgbaBytes(int texHeight, int texWidth, bool transpose, Ref<TextureProvider> texProvider, double brightnessValue, Ref<Js5> sprites);
    bool isReady(Ref<TextureProvider> texProvider, Ref<Js5> sprites);
};

} // namespace rt4

#endif
