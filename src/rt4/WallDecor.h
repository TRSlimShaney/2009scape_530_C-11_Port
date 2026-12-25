#ifndef RT4_WALLDECOR_H
#define RT4_WALLDECOR_H

#include "jvm/jvm.h"

namespace rt4 {

class Entity;

class WallDecor : public jvm::JObject {
public:
    int zFine{};
    jvm::Ref<Entity> secondary;
    int xFine{};
    int orientation{};
    int yOffset{};
    int yFine{};
    jvm::Ref<Entity> primary;
    int xOffset{};
    int flags{};
    int64_t key = INT64_C(0);

    WallDecor();
    virtual ~WallDecor();

};

} // namespace rt4

#endif
