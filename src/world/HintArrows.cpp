#include "world/HintArrows.h"

#include "client/Client.h"
#include "cache/Js5.h"
#include "client/Archives.h"
#include "core/ObjectCache.h"
#include "graphics/Model.h"
#include "graphics/RawModel.h"
#include "world/Player.h"
#include "world/SceneGraph.h"
#include "world/User.h"

namespace rt4 {

namespace {

ObjectCache<Ref<Model>> s_models(4);

} // namespace

void HintArrows::clean() { s_models.clean(5); }
void HintArrows::removeOld() { s_models.removeOld(); }
void HintArrows::clear() { s_models.clear(); }

Ref<Model> HintArrows::make(int modelId, int angle, int x, int y, int height, Model& body) {
    Ref<Model> model = s_models.get(modelId);
    if (model == nullptr) {
        const Ref<RawModel> raw = RawModel::create(theClient().archives.all[Archives::MODELS], modelId);
        if (raw == nullptr) return nullptr;
        model = raw->createModel(64, 768, -50, -10, -50);
        s_models.put(model, modelId);
    }
    model = model->copyForAnimation(true, true, true);
    if (angle != 0) model->rotateY(angle);
    const auto rise = [&](int atX, int atY) { return theClient().scene.getTileHeight(theClient().user.plane, x + atX, y + atY) - height; };
    const Bounds& area = body.bounds();
    if (rise(area.minX, area.minZ) != 0 || rise(area.maxX, area.maxZ) != 0) {
        for (int i = 0; i < model->vertexCount; i++) model->vertexY.at(i) += rise(model->vertexX.at(i), model->vertexZ.at(i));
        model->verticesChanged();
    }
    return model;
}

} // namespace rt4
