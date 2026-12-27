#ifndef RT4_SPOTANIMTYPE_H
#define RT4_SPOTANIMTYPE_H

#include "config/ConfigType.h"
#include "config/ModelColors.h"

namespace rt4 {

class Client;
class Buffer;
class Model;

// An effect, such as a spell's: a model with an animation.
class SpotAnimType : public ConfigType {
public:
    int modelId = 0;
    int seqId = -1;
    ModelColors colors;
    int resizeXZ = 128;
    int resizeY = 128;
    int angle = 0;  // 0, 90, 180 or 270
    int ambient = 0;
    int contrast = 0;
    bool alignToTerrain = false;

    Ref<Model> getModel(Client& client, int nextFrame, int frame, int time) const;  // null as long as it isn't loaded

protected:
    void decodeField(int field, Buffer& buffer) override;
};

} // namespace rt4

#endif
