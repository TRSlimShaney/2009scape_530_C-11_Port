#ifndef RT4_PARTICLENODE_H
#define RT4_PARTICLENODE_H

#include "jvm/jvm.h"

namespace rt4 {

class ParticleNode : public jvm::JObject {
public:
    ParticleNode();
    virtual ~ParticleNode();

};

} // namespace rt4

#endif
