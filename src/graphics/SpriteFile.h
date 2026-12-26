#ifndef RT4_SPRITEFILE_H
#define RT4_SPRITEFILE_H

#include <cstdint>
#include <vector>

#include "core/Array.h"
#include "graphics/SpriteSize.h"

namespace rt4 {

class IndexedSprite;
class Js5;
class SoftwareIndexedSprite;
class SoftwareSprite;
class Sprite;

// A file of sprites from the cache, and the sprites that can be made from it. All of them are null if
// the file is not there yet.
class SpriteFile {
public:
    struct Frame : SpriteSize {
        Array<int8_t> pixels;     // colors of the palette, 0 for nothing
        Array<int8_t> opacities;  // null if all of it is opaque
    };

    std::vector<Frame> frames;
    Array<int> palette;

    SpriteFile(const Ref<Js5>& js5, int group);
    // For an archive where the id is that of a file in its only group, or of a group with one file
    static SpriteFile byId(const Ref<Js5>& js5, int id);

    bool isLoaded() const { return !frames.empty(); }

    // The ones for the current renderer. sprite and sprites leave out the opacities.
    Ref<Sprite> sprite() const;
    Array<Ref<Sprite>> sprites() const;
    Array<Ref<Sprite>> alphaSprites() const;
    Ref<IndexedSprite> indexedSprite() const;
    Array<Ref<IndexedSprite>> indexedSprites() const;

    Ref<SoftwareSprite> softwareSprite() const;
    Array<Ref<SoftwareSprite>> softwareSprites() const;
    Ref<SoftwareSprite> softwareAlphaSprite() const;
    Ref<SoftwareIndexedSprite> softwareIndexedSprite() const;
    Array<Ref<SoftwareIndexedSprite>> softwareIndexedSprites() const;

private:
    SpriteFile() {}
    void decode(const Array<int8_t>& data);
};

} // namespace rt4

#endif
