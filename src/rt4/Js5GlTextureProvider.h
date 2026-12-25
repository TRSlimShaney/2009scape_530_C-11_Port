#ifndef RT4_JS5GLTEXTUREPROVIDER_H
#define RT4_JS5GLTEXTUREPROVIDER_H

#include "jvm/jvm.h"
#include "rt4/TextureProvider.h"

namespace rt4 {

class GlSolidColorTexture;
class GlTexture;
class Js5;
class LruHashTable;

class Js5GlTextureProvider : public TextureProvider {
public:
    bool lowDetail = false;
    int capacity = 50;
    jvm::Ref<Js5> sprites;
    jvm::Ref<Js5> textureDefs;
    jvm::Ref<LruHashTable> glTextures;
    jvm::Ref<LruHashTable> solidColorSprites;
    jvm::JArray<int8_t> animationTypes;
    jvm::JArray<int8_t> brightnessValues;
    jvm::JArray<int8_t> scrollSpeeds;
    jvm::JArray<int16_t> averageColors;
    jvm::JArray<int8_t> materialTypes;
    jvm::JArray<bool> opaque;
    jvm::JArray<bool> forceLowDetail;
    jvm::JArray<bool> repeating;
    jvm::JArray<bool> defined;
    jvm::JArray<bool> flipped;

    Js5GlTextureProvider(jvm::Ref<Js5> textureDefs, jvm::Ref<Js5> textureConfig, jvm::Ref<Js5> sprites, int capacity, bool lowDetail);
    virtual ~Js5GlTextureProvider();

    void resetAnimatedTextures(int deltaTime);
    virtual jvm::JArray<int> getPixels(int textureId) override;
    virtual void bindTexture(int textureId) override;
    jvm::Ref<GlTexture> getOrLoadGlTexture(int textureId);
    virtual int getAnimationType(int textureId) override;
    virtual int getMaterialType(int textureId) override;
    virtual int getTextureSpeed(int textureId) override;
    virtual bool isOpaque(int textureId) override;
    jvm::Ref<GlSolidColorTexture> getOrCreateSolidColorTexture(int textureId);
    virtual bool isTextureLoaded(int textureId) override;
    void setLowDetail(bool lowDetail);
    virtual bool isTextureFlipped(int textureId) override;
    virtual int getTextureBrightness(int textureId) override;
    void clear();
    virtual int getAverageColor(int textureId) override;
    virtual bool isLowDetail(int textureId) override;
    void setCapacity(int capacity);
    virtual bool isTextureRepeating(int textureId) override;
    virtual jvm::JArray<int> getAnimatedPixels(int textureId, float animationProgress) override;
};

} // namespace rt4

#endif
