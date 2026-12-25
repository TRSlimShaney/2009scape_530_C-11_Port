#ifndef RT4_TEXTURE_H
#define RT4_TEXTURE_H

#include "jvm/jvm.h"

namespace rt4 {

class Buffer;
class Js5;
class TextureOp;
class TextureProvider;

class Texture : public jvm::JObject {
public:
    static jvm::JArray<int> brightnessMap;
    static constexpr int spriteGroupId = -1;
    static double brightness;
    static jvm::Ref<TextureProvider> provider;
    static int width;
    static jvm::Ref<Js5> spritesArchive;
    static int height;
    static jvm::JArray<int> widthFractions;
    static int heightMask;
    static int widthMask;
    static int widthScale;
    static jvm::JArray<int> heightFractions;
    jvm::JArray<int> requiredTextureIds;
    jvm::JArray<int> requiredSpriteIds;
    jvm::Ref<TextureOp> colorOp;
    jvm::Ref<TextureOp> alphaOp;
    jvm::JArray<jvm::Ref<TextureOp> > operations;

    explicit Texture(jvm::Ref<Buffer> buf);
    virtual ~Texture();

    static void setBrightness(double value);
    static jvm::Ref<TextureOp> decodeTextureOp(jvm::Ref<Buffer> buf);
    static jvm::Ref<TextureOp> create(int type);
    static void setSize(int height, int newWidth);
    jvm::JArray<int> generateArgbPixels(int texHeight, bool transpose, int texWidth, double brightnessValue, jvm::Ref<Js5> sprites, jvm::Ref<TextureProvider> texProvider, bool flipX);
    jvm::JArray<int8_t> generateRgbaBytes(int texHeight, int texWidth, bool transpose, jvm::Ref<TextureProvider> texProvider, double brightnessValue, jvm::Ref<Js5> sprites);
    bool isReady(jvm::Ref<TextureProvider> texProvider, jvm::Ref<Js5> sprites);

    static void clinit();
};

} // namespace rt4

#endif
