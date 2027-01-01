#ifndef RT4_TEXTURES_H
#define RT4_TEXTURES_H

#include <memory>

#include "cache/Js5.h"
#include "core/Array.h"
#include "core/UniqueArray.h"
#include "core/Object.h"
#include "core/ObjectCache.h"
#include "graphics/Materials.h"
#include "graphics/Texels.h"
#include "graphics/Texture.h"

namespace rt4 {

class Client;
class GlTexture;
class SolidColorTexture;

// What is known of a texture without its own file
struct TextureInfo {
    bool exists = false;
    bool repeating = false;
    bool opaque = false;
    bool small = false;  // 64 pixels wide and high, whatever the detail
    bool flipped = false;
    int light = 0;       // how much lighter it makes the color it's combined with, in 256ths
    int grayness = 0;    // how much of that color it takes away, down to its light only, in 256ths
    Materials::Type material = Materials::NONE;
    int materialArgument = 0;
    int averageColor = 0;  // its place in Rasteriser::palette
};

// The game's textures, made as they are needed; the ones used last are kept.
class Textures {
    Client& client_;

public:
    // Archives: one with a file for each texture, one with all the infos, and the sprites
    Textures(Client& client, Js5& definitions, Js5& infos, Js5& sprites, int capacity, bool lowDetail);
    ~Textures();

    int count() const { return infos_.length(); }
    const TextureInfo& info(int id) const;  // one that doesn't exist, where a model has a number too high
    int getSize(int id) const { return lowDetail_ || info(id).small ? 64 : 128; }
    bool isLowDetail() const { return lowDetail_; }
    void setLowDetail(bool lowDetail);
    void setCapacity(int capacity);
    void clear();

    bool isReady(int id);
    bool prepareMedia(int id, const float* brightnesses, int count);  // not in the original: for rt4-media
    // 0xRRGGBB, or null if it isn't ready
    Array<int> getPixels(int id);
    // For the software renderer: moved as far as scroll has
    Texels getMovingPixels(int id, float brightness);
    bool moves(int id);  // not in the original
    void scroll(int time);  // those drawn since the last time
    // For OpenGL, with its material; its average color if it isn't ready
    void bind(int id);

    // Not in the original: what the textures are made of, for MediaFiles; null without those
    MediaFiles* media() const { return definitions_.media(); }
    int source();
    Js5& definitions() const { return definitions_; }
    Js5& sprites() const { return sprites_; }

    TextureBrightness brightness;  // while they are drawn: one that is made from another takes over that one's

private:
    Ref<GlTexture> find(int id);

    Js5 &definitions_, &sprites_;
    UniqueArray<TextureInfo> infos_;
    bool lowDetail_;
    std::unique_ptr<ObjectCache<Ref<GlTexture>>> textures_;
    std::unique_ptr<ObjectCache<Ref<SolidColorTexture>>> solidColors_;
};

} // namespace rt4

#endif
