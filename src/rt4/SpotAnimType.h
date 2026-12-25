#ifndef RT4_SPOTANIMTYPE_H
#define RT4_SPOTANIMTYPE_H

#include "jvm/jvm.h"

namespace rt4 {

class Buffer;
class Model;

class SpotAnimType : public jvm::JObject {
public:
    jvm::JArray<int16_t> recol_s;
    jvm::JArray<int16_t> retex_s;
    jvm::JArray<int16_t> retex_d;
    int id{};
    int modelId{};
    jvm::JArray<int16_t> recol_d;
    bool alignToTerrain = false;
    int contrast = 0;
    int ambient = 0;
    int seqId = -1;
    int resizeY = 128;
    int resizeXZ = 128;
    int angle = 0;

    SpotAnimType();
    virtual ~SpotAnimType();

    void decode(jvm::Ref<Buffer> buffer);
    void decode(jvm::Ref<Buffer> buffer, int opcode);
    jvm::Ref<Model> constructModel(int nextFrame, int frame, int frameClock);
};

} // namespace rt4

#endif
