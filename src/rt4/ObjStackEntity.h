#ifndef RT4_OBJSTACKENTITY_H
#define RT4_OBJSTACKENTITY_H

#include "jvm/jvm.h"

namespace rt4 {

class Entity;

class ObjStackEntity : public jvm::JObject {
public:
    jvm::Ref<Entity> secondary;
    int zFine{};
    jvm::Ref<Entity> tertiary;
    jvm::Ref<Entity> primary;
    int yFine{};
    int heightOffset{};
    int xFine{};
    int64_t key{};

    ObjStackEntity();
    virtual ~ObjStackEntity();

};

} // namespace rt4

#endif
