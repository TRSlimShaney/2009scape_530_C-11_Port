#ifndef RT4_PARTICLESYSTEM_H
#define RT4_PARTICLESYSTEM_H

#include "jvm/jvm.h"
#include "rt4/ParticleNode.h"

namespace rt4 {

class ParticleSystem : public ParticleNode {
public:
    ParticleSystem();
    virtual ~ParticleSystem();

    static void load();
    static void quit();
    void update();

    static void clinit();
};

} // namespace rt4

#endif
