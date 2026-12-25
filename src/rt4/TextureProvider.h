#ifndef RT4_TEXTUREPROVIDER_H
#define RT4_TEXTUREPROVIDER_H

#include "jvm/jvm.h"

namespace rt4 {

class TextureProvider : public virtual jvm::JObject {
public:
    virtual ~TextureProvider();

    virtual bool isOpaque(int textureId) = 0;
    virtual void bindTexture(int textureId) = 0;
    virtual int getAnimationType(int textureId) = 0;
    virtual int getTextureSpeed(int textureId) = 0;
    virtual bool isTextureLoaded(int textureId) = 0;
    virtual bool isTextureFlipped(int textureId) = 0;
    virtual jvm::JArray<int> getAnimatedPixels(int textureId, float progress) = 0;
    virtual bool isLowDetail(int textureId) = 0;
    virtual int getAverageColor(int textureId) = 0;
    virtual jvm::JArray<int> getPixels(int textureId) = 0;
    virtual bool isTextureRepeating(int textureId) = 0;
    virtual int getMaterialType(int textureId) = 0;
    virtual int getTextureBrightness(int textureId) = 0;
};

} // namespace rt4

#endif
