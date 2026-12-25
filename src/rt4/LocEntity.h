#ifndef RT4_LOCENTITY_H
#define RT4_LOCENTITY_H

#include "jvm/jvm.h"

namespace rt4 {

class Entity;
class SoftwareIndexedSprite;

class LocEntity : public jvm::JObject {
public:
    jvm::Ref<SoftwareIndexedSprite> sprite;
    jvm::Ref<Entity> model;

    LocEntity();
    virtual ~LocEntity();

};

} // namespace rt4

#endif
