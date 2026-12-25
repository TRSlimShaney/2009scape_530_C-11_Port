#ifndef RT4_ISAACRANDOM_H
#define RT4_ISAACRANDOM_H

#include "jvm/jvm.h"

namespace rt4 {

class IsaacRandom : public jvm::JObject {
public:
    int c{};
    int b{};
    int count{};
    JArray<int> rsl;
    JArray<int> mem;
    int a{};
    static constexpr int GOLDEN_RATIO = -1640531527;

    explicit IsaacRandom(JArray<int> seed);
    virtual ~IsaacRandom();

    void init();
    int getNextKey();
    void isaac();
};

} // namespace rt4

#endif
