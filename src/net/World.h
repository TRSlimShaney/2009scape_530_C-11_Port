#ifndef RT4_WORLD_H
#define RT4_WORLD_H

#include "jvm/jvm.h"
#include "config/AbstractWorld.h"

namespace rt4 {

class JagString;
class WorldInfo;

class World : public AbstractWorld {
public:
    Ref<JagString> activity;
    int id{};
    Ref<JagString> hostname;

    World();
    virtual ~World();

    Ref<WorldInfo> getWorldInfo();
};

} // namespace rt4

#endif
