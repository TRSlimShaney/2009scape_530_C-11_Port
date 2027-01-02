#ifndef RT4_LOCMODELS_H
#define RT4_LOCMODELS_H

#include <cstdint>
#include <memory>
#include <vector>

#include "core/Array.h"
#include "core/Grid.h"
#include "core/Object.h"

namespace rt4 {

class Client;
struct AnimationFrame;
class Entity;
class LocType;
struct LocSite;
class SoftwareIndexedSprite;

struct LocModel {
    Ref<Entity> entity;                 // null as long as it isn't loaded, or if there is none
    Ref<SoftwareIndexedSprite> shadow;  // on the ground, for ShadowMap; may be missing
};

// Not in the original: all that loading a map needs of a model, if that is only made when it is near (NearModels)
struct LocSize {
    int32_t id;  // of its type
    int8_t shape, rotation;
    int8_t exists, unused;
    int16_t minY, radius;  // as in Bounds, on level ground
};

// What objects look like
class LocModels {
    Client& client_;

public:
    explicit LocModels(Client& client);
    ~LocModels();

    struct Hidden;
    const std::unique_ptr<Hidden> hidden;  // what only LocModels.cpp knows

    // heightsAbove: of the ground (or the water) over it.
    // merges: light falls on it as on one surface with what it touches, if its type wishes that.
    // spareShadow: a shadow that isn't needed any more, or null
    LocModel getStill(const LocType& type, int shape, int rotation, const LocSite& site, const Grid<int>* heightsAbove, bool merges, bool castsShadow, const Ref<SoftwareIndexedSprite>& spareShadow);
    // The entity is only good until the next one is made.
    LocModel getMoving(const LocType& type, int shape, int rotation, const LocSite& site, const Grid<int>* heightsAbove, const AnimationFrame& at, bool castsShadow, const Ref<SoftwareIndexedSprite>& spareShadow);

    // For the pack of a place (PlaceFiles), which has to have what this is made of even if it is still here
    void keepSources(const LocType& type, int shape);

    // In SD. Making the model only for its size takes long, so the packs of places have the sizes of their objects.
    static bool isSizeEnough(const LocType& type);  // or how it stands on a slope matters
    const LocSize& sizeOf(const LocType& type, int shape, int rotation);
    std::vector<LocSize> sizes() const;  // that were asked for since clearSizes, or given
    void giveSizes(const std::vector<LocSize>& sizes);
    void clearSizes();

    void clear();
    void clearStill();    // those that don't move
    void clearSources();  // what they are made of
    void prepareStill(const LocType& type, int shape, int rotation);  // what getStill of a merging one begins with, in SD
    void clearDecorations(bool all);  // what decorates the ground; or only what isn't on the map any more
    void clean(int maxAge);
    void removeOld();
};

} // namespace rt4

#endif
