#ifndef RT4_LOCMODELS_H
#define RT4_LOCMODELS_H

#include "core/Array.h"
#include "core/Grid.h"
#include "core/Object.h"

namespace rt4 {

struct AnimationFrame;
class Entity;
class LocType;
struct LocSite;
class SoftwareIndexedSprite;

struct LocModel {
    Ref<Entity> entity;                 // null as long as it isn't loaded, or if there is none
    Ref<SoftwareIndexedSprite> shadow;  // on the ground, for ShadowMap; may be missing
};

// What objects look like
class LocModels {
public:
    // heightsAbove: of the ground (or the water) over it.
    // merges: light falls on it as on one surface with what it touches, if its type wishes that.
    // spareShadow: a shadow that isn't needed any more, or null
    static LocModel getStill(const LocType& type, int shape, int rotation, const LocSite& site, const Grid<int>* heightsAbove, bool merges, bool castsShadow, const Ref<SoftwareIndexedSprite>& spareShadow);
    // The entity is only good until the next one is made.
    static LocModel getMoving(const LocType& type, int shape, int rotation, const LocSite& site, const Grid<int>* heightsAbove, const AnimationFrame& at, bool castsShadow, const Ref<SoftwareIndexedSprite>& spareShadow);

    static void clear();
    static void clean(int maxAge);
    static void removeOld();
};

} // namespace rt4

#endif
