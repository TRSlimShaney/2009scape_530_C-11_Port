#ifndef RT4_SYNTHENVELOPE_H
#define RT4_SYNTHENVELOPE_H

#include "jvm/jvm.h"

namespace rt4 {

class Buffer;

class SynthEnvelope : public jvm::JObject {
public:
    int wavetable{};
    int minInterval{};
    int maxInterval{};
    int phase{};
    int level{};
    int slope{};
    int nextTime{};
    int time_{};
    int stages = 2;
    JArray<int> times;
    JArray<int> levels;

    SynthEnvelope();
    virtual ~SynthEnvelope();

    int nextLevel(int duration);
    void reset();
    void decodeStages(Ref<Buffer> buf);
    void decode(Ref<Buffer> buf);
};

} // namespace rt4

#endif
