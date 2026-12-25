#ifndef RT4_SPOTANIMTYPE_H
#define RT4_SPOTANIMTYPE_H

#include "jvm/jvm.h"

namespace rt4 {

class Buffer;
class Model;

class SpotAnimType : public jvm::JObject {
public:
    JArray<int16_t> recol_s;
    JArray<int16_t> retex_s;
    JArray<int16_t> retex_d;
    int id{};
    int modelId{};
    JArray<int16_t> recol_d;
    bool alignToTerrain = false;
    int contrast = 0;
    int ambient = 0;
    int seqId = -1;
    int resizeY = 128;
    int resizeXZ = 128;
    int angle = 0;

    SpotAnimType();
    virtual ~SpotAnimType();

    void decode(Ref<Buffer> buffer);
    void decode(Ref<Buffer> buffer, int opcode);
    Ref<Model> constructModel(int nextFrame, int frame, int frameClock);
};

} // namespace rt4

#endif
