#ifndef RT4_RANDOMUTILS_H
#define RT4_RANDOMUTILS_H

#include "jvm/jvm.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

class RandomUtils : public jvm::JObject {
public:
    RandomUtils();
    virtual ~RandomUtils();

    static int shuffle(int value, int range);
    static int nextInt(int bound, jvm::Ref<jvm::JRandom> random_);
};

} // namespace rt4

#endif
