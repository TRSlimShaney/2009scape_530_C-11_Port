#ifndef RT4_WORLD_H
#define RT4_WORLD_H

#include "core/Text.h"
#include "jvm/jvm.h"
#include "config/AbstractWorld.h"

namespace rt4 {

class WorldInfo;

class World : public AbstractWorld {
public:
    Text activity;
    int id{};
    Text hostname;

    World();
    virtual ~World();

    Ref<WorldInfo> getWorldInfo();
};

} // namespace rt4

#endif
