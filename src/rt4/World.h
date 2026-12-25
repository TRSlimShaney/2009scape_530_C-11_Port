#ifndef RT4_WORLD_H
#define RT4_WORLD_H

#include "jvm/jvm.h"
#include "rt4/AbstractWorld.h"

namespace rt4 {

class JagString;
class WorldInfo;

class World : public AbstractWorld {
public:
    jvm::Ref<JagString> activity;
    int id{};
    jvm::Ref<JagString> hostname;

    World();
    virtual ~World();

    jvm::Ref<WorldInfo> getWorldInfo();
};

} // namespace rt4

#endif
