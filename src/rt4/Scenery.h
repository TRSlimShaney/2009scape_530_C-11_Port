#ifndef RT4_SCENERY_H
#define RT4_SCENERY_H

#include "jvm/jvm.h"

namespace rt4 {

class Entity;

class Scenery : public jvm::JObject {
public:
    int yMin{};
    jvm::Ref<Entity> entity;
    int yMax{};
    int xFine{};
    int xMin{};
    int zFine{};
    int drawPriority{};
    int yFine{};
    int drawCycle{};
    int level{};
    int xMax{};
    int orientation{};
    int64_t key = INT64_C(0);

    Scenery();
    virtual ~Scenery();

};

} // namespace rt4

#endif
