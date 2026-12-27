#ifndef RT4_COMPONENTASSETS_H
#define RT4_COMPONENTASSETS_H

#include "core/ObjectCache.h"
#include "core/Object.h"

namespace rt4 {

class Font;
class Model;
class Sprite;

// The pictures, models and fonts that components show, the ones used last
class ComponentAssets {
public:
    ComponentAssets();
    ~ComponentAssets();

    bool loadFailed = false;  // the last one asked for isn't there yet
    ObjectCache<Ref<Sprite>> sprites{200};
    ObjectCache<Ref<Model>> models{50};
    ObjectCache<Ref<Font>> fonts{20};

    void clean();  // some of what wasn't used lately
    void removeOld();
    void clear();
};

} // namespace rt4

#endif
