#ifndef RT4_TEXTURES_H
#define RT4_TEXTURES_H

#include <memory>

#include "core/Array.h"
#include "core/UniqueArray.h"
#include "core/Object.h"
#include "core/ObjectCache.h"
#include "graphics/Materials.h"

namespace rt4 {

class GlTexture;
class Js5;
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
class Textures : public Object {
public:
    // Archives: one with a file for each texture, one with all the infos, and the sprites
    Textures(const Ref<Js5>& definitions, const Ref<Js5>& infos, const Ref<Js5>& sprites, int capacity, bool lowDetail);
    ~Textures() override;

    int count() const { return infos_.length(); }
    const TextureInfo& info(int id) const { return infos_[id]; }
    int getSize(int id) const { return lowDetail_ || infos_[id].small ? 64 : 128; }
    bool isLowDetail() const { return lowDetail_; }
    void setLowDetail(bool lowDetail);
    void setCapacity(int capacity);
    void clear();

    bool isReady(int id);
    // 0xRRGGBB, or null if it isn't ready
    Array<int> getPixels(int id);
    // For the software renderer: moved as far as scroll has
    ArrayView<const int> getMovingPixels(int id, float brightness);
    void scroll(int time);  // those drawn since the last time
    // For OpenGL, with its material; its average color if it isn't ready
    void bind(int id);

    const Ref<Js5>& definitions() const { return definitions_; }
    const Ref<Js5>& sprites() const { return sprites_; }

private:
    Ref<GlTexture> find(int id);

    const Ref<Js5> definitions_, sprites_;
    UniqueArray<TextureInfo> infos_;
    bool lowDetail_;
    std::unique_ptr<ObjectCache<Ref<GlTexture>>> textures_;
    std::unique_ptr<ObjectCache<Ref<SolidColorTexture>>> solidColors_;
};

} // namespace rt4

#endif
