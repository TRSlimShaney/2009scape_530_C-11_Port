#ifndef RT4_GLTEXTURE_H
#define RT4_GLTEXTURE_H

#include "jvm/jvm.h"
#include "platform/TextureCache.h"
#include "core/SecondaryNode.h"

namespace rt4 {

class Buffer;
class Js5;
class Texture;
class TextureProvider;

class GlTexture : public SecondaryNode {
public:
    static JArray<int> scrollBuffer;
    float animationProgress{};
    int contextId{};
    JArray<int> animatedPixels;
    int textureId = -1;
    bool animationDirty = false;
    int textureSize = 0;
    Ref<Texture> texture;
    bool blurred{};
    bool mirrored{};
    bool wrapS{};
    bool wrapT{};
    int scrollSpeedU{};
    int scrollSpeedV{};
    int combineRgbMode{};
    int mipmapMode{};
    std::shared_ptr<platform::TextureCache::Job> enlarging;  // not in Java: TextureDetail's

    explicit GlTexture(Ref<Buffer> buf);
    virtual ~GlTexture();

    JArray<int> getAnimatedPixels(Ref<TextureProvider> provider, float progress, Ref<Js5> archive, bool lowDetail);
    bool bind(Ref<Js5> archive, Ref<TextureProvider> provider, bool lowDetail);
    JArray<int> getPixels(bool lowDetail, Ref<TextureProvider> provider, Ref<Js5> archive);
    bool isReady(Ref<TextureProvider> provider, Ref<Js5> archive);
    void scrollAnimation(int clock_);
    void finalize();
};

} // namespace rt4

#endif
