// Not in the original: something small on a slope, as grass. There it would be a model of its own, whose vertices have moved with
// the ground. Here all of a kind share one, and are only drawn with a lean: a console hasn't the memory for hundreds of them.
#ifndef RT4_LEANINGMODEL_H
#define RT4_LEANINGMODEL_H

#include "graphics/SoftwareModel.h"
#include "world/Entity.h"

namespace rt4 {

class LeaningModel : public Entity {
public:
    LeaningModel(const Ref<SoftwareModel>& model, int leanX, int leanZ) : model(model), leanX(leanX), leanZ(leanZ) {}

    const Ref<SoftwareModel> model;
    const int leanX, leanZ;  // see ModelView

    virtual void updateModel(Client&, int, int, int, int, int) override {}
    virtual void render(Client& client, int yaw, int pitchSin, int pitchCos, int cameraYawSin, int cameraYawCos, int x, int y, int z, int64_t key, int) override {
        model->renderLeaning(client, yaw, pitchSin, pitchCos, cameraYawSin, cameraYawCos, x, y, z, key, leanX, leanZ);
    }
    virtual int getMinY() override { return model->getMinY(); }
};

} // namespace rt4

#endif
