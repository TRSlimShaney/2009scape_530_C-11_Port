#ifndef RT4_JS5GLTEXTUREPROVIDER_H
#define RT4_JS5GLTEXTUREPROVIDER_H

#include "jvm/jvm.h"
#include "graphics/TextureProvider.h"

namespace rt4 {

class GlSolidColorTexture;
class GlTexture;
class Js5;
template <typename T> class LruHashTable;

class Js5GlTextureProvider : public TextureProvider {
public:
    bool lowDetail = false;
    int capacity = 50;
    Ref<Js5> sprites;
    Ref<Js5> textureDefs;
    Ref<LruHashTable<GlTexture>> glTextures;
    Ref<LruHashTable<GlSolidColorTexture>> solidColorSprites;
    Array<int8_t> animationTypes;
    Array<int8_t> brightnessValues;
    Array<int8_t> scrollSpeeds;
    Array<int16_t> averageColors;
    Array<int8_t> materialTypes;
    Array<bool> opaque;
    Array<bool> forceLowDetail;
    Array<bool> repeating;
    Array<bool> defined;
    Array<bool> flipped;

    Js5GlTextureProvider(Ref<Js5> textureDefs, Ref<Js5> textureConfig, Ref<Js5> sprites, int capacity, bool lowDetail);
    virtual ~Js5GlTextureProvider();

    void resetAnimatedTextures(int deltaTime);
    virtual Array<int> getPixels(int textureId) override;
    virtual void bindTexture(int textureId) override;
    Ref<GlTexture> getOrLoadGlTexture(int textureId);
    virtual int getAnimationType(int textureId) override;
    virtual int getMaterialType(int textureId) override;
    virtual int getTextureSpeed(int textureId) override;
    virtual bool isOpaque(int textureId) override;
    Ref<GlSolidColorTexture> getOrCreateSolidColorTexture(int textureId);
    virtual bool isTextureLoaded(int textureId) override;
    void setLowDetail(bool lowDetail);
    virtual bool isTextureFlipped(int textureId) override;
    virtual int getTextureBrightness(int textureId) override;
    void clear();
    virtual int getAverageColor(int textureId) override;
    virtual bool isLowDetail(int textureId) override;
    void setCapacity(int capacity);
    virtual bool isTextureRepeating(int textureId) override;
    virtual Array<int> getAnimatedPixels(int textureId, float animationProgress) override;
};

} // namespace rt4

#endif
