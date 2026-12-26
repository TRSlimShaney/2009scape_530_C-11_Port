#include "world/HintArrowManager.h"

#include "cache/Js5.h"
#include "client/client.h"
#include "graphics/Model.h"
#include "graphics/RawModel.h"
#include "world/Player.h"
#include "world/SceneGraph.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

ObjectCache<Ref<Model>> HintArrowManager::models(4);

void HintArrowManager::clean() {
    models.clean(5);
}

void HintArrowManager::removeOld() {
    models.removeOld();
}

void HintArrowManager::clear() {
    models.clear();
}

Ref<Model> HintArrowManager::getModel(int rotation, int y, int modelId, int x, Ref<Model> baseModel, int baseHeight) {
    int64_t cacheKey = (int64_t)modelId;
    Ref<Model> model = models.get(cacheKey);
    if (model == nullptr) {
        Ref<RawModel> rawModel = RawModel::create(client::js5Archive7, modelId);
        if (rawModel == nullptr) {
            return nullptr;
        }
        model = rawModel->createModel(64, 768, -50, -10, -50);
        models.put(model, cacheKey);
    }
    const Bounds& area = baseModel->bounds();
    const auto rise = [&](int atX, int atY) { return SceneGraph::getTileHeight(Player::plane, x + atX, y + atY) - baseHeight; };
    const bool isOnSlope = rise(area.minX, area.minZ) != 0 || rise(area.maxX, area.maxZ) != 0;
    model = model->copyForAnimation(true, true, true);
    if (rotation != 0) {
        model->rotateY(rotation);
    }
    if (isOnSlope) {
        for (int i = 0; i < model->vertexCount; i++) {
            model->vertexY[i] += rise(model->vertexX[i], model->vertexZ[i]);
        }
        model->verticesChanged();
    }
    return model;
}

} // namespace rt4
