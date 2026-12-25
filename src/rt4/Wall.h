#ifndef RT4_WALL_H
#define RT4_WALL_H

#include "jvm/jvm.h"

namespace rt4 {

class Entity;

class Wall : public jvm::JObject {
public:
    int zFine{};
    jvm::Ref<Entity> primary;
    jvm::Ref<Entity> secondary;
    int xFine{};
    int primaryFlags{};
    int yFine{};
    int secondaryFlags{};
    int64_t key = INT64_C(0);

    Wall();
    virtual ~Wall();

};

} // namespace rt4

#endif
