#ifndef RT4_SPOTANIMTYPE_H
#define RT4_SPOTANIMTYPE_H

#include <cstdint>

#include "config/ConfigType.h"
#include "core/Array.h"

namespace rt4 {

class Buffer;
class Model;

class SpotAnimType : public ConfigType {
public:
    Array<int16_t> recol_s;
    Array<int16_t> retex_s;
    Array<int16_t> retex_d;
    int modelId{};
    Array<int16_t> recol_d;
    bool alignToTerrain = false;
    int contrast = 0;
    int ambient = 0;
    int seqId = -1;
    int resizeY = 128;
    int resizeXZ = 128;
    int angle = 0;

    Ref<Model> constructModel(int nextFrame, int frame, int frameClock);

protected:
    void decodeField(int field, Buffer& buffer) override;
};

} // namespace rt4

#endif
