#ifndef RT4_GROUNDDECOR_H
#define RT4_GROUNDDECOR_H

#include "jvm/jvm.h"

namespace rt4 {

class Entity;

class GroundDecor : public jvm::JObject {
public:
    jvm::Ref<Entity> entity;
    int xFine{};
    int zFine{};
    int64_t key{};
    int yFine{};
    bool flat = false;

    GroundDecor();
    virtual ~GroundDecor();

};

} // namespace rt4

#endif
