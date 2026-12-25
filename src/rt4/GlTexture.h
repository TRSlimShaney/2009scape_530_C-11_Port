#ifndef RT4_GLTEXTURE_H
#define RT4_GLTEXTURE_H

#include "jvm/jvm.h"
#include "platform/TextureCache.h"
#include "rt4/SecondaryNode.h"

namespace rt4 {

class Buffer;
class Js5;
class Texture;
class TextureProvider;

class GlTexture : public SecondaryNode {
public:
    static jvm::JArray<int> scrollBuffer;
    float animationProgress{};
    int contextId{};
    jvm::JArray<int> animatedPixels;
    int textureId = -1;
    bool animationDirty = false;
    int textureSize = 0;
    jvm::Ref<Texture> texture;
    bool blurred{};
    bool mirrored{};
    bool wrapS{};
    bool wrapT{};
    int scrollSpeedU{};
    int scrollSpeedV{};
    int combineRgbMode{};
    int mipmapMode{};
    std::shared_ptr<platform::TextureCache::Job> enlarging;  // not in Java: TextureDetail's

    explicit GlTexture(jvm::Ref<Buffer> buf);
    virtual ~GlTexture();

    jvm::JArray<int> getAnimatedPixels(jvm::Ref<TextureProvider> provider, float progress, jvm::Ref<Js5> archive, bool lowDetail);
    bool bind(jvm::Ref<Js5> archive, jvm::Ref<TextureProvider> provider, bool lowDetail);
    jvm::JArray<int> getPixels(bool lowDetail, jvm::Ref<TextureProvider> provider, jvm::Ref<Js5> archive);
    bool isReady(jvm::Ref<TextureProvider> provider, jvm::Ref<Js5> archive);
    void scrollAnimation(int clock_);
    void finalize();
};

} // namespace rt4

#endif
