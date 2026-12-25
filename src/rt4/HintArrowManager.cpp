#include "rt4/HintArrowManager.h"

#include "rt4/GlBoundingBox.h"
#include "rt4/GlBuffer.h"
#include "rt4/GlModel.h"
#include "rt4/GlRenderer.h"
#include "rt4/Js5.h"
#include "rt4/Model.h"
#include "rt4/Player.h"
#include "rt4/RawModel.h"
#include "rt4/SceneGraph.h"
#include "rt4/SoftLruHashTable.h"
#include "rt4/SoftwareModel.h"
#include "rt4/client.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

Ref<SoftLruHashTable> HintArrowManager::models;

HintArrowManager::HintArrowManager() {
}

HintArrowManager::~HintArrowManager() {
}

void HintArrowManager::clean() {
    models->clean(5);
}

void HintArrowManager::removeSoft() {
    models->removeSoft();
}

void HintArrowManager::clear() {
    models->clear();
}

Ref<Model> HintArrowManager::getModel(int rotation, int y, int modelId, int x, Ref<Model> baseModel, int baseHeight) {
    int64_t cacheKey = (int64_t)modelId;
    Ref<Model> model = jcast<Model>(models->get(cacheKey));
    if (model == nullptr) {
        Ref<RawModel> rawModel = RawModel::create(client::js5Archive7, modelId);
        if (rawModel == nullptr) {
            return nullptr;
        }
        model = rawModel->createModel(64, 768, -50, -10, -50);
        models->put(model, cacheKey);
    }
    int minX = baseModel->getMinX();
    int maxX = baseModel->getMaxX();
    int minZ = baseModel->getMinZ();
    int maxZ = baseModel->getMaxZ();
    model = model->copyForAnimation(true, true, true);
    if (rotation != 0) {
        model->rotateY(rotation);
    }
    int i = 0;
    if (GlRenderer::enabled) {
        Ref<GlModel> glModel = jcast<GlModel>(model);
        if ((baseHeight != SceneGraph::getTileHeight(Player::plane, x + minX, y + minZ)) || (baseHeight != SceneGraph::getTileHeight(Player::plane, x + maxX, maxZ + y))) {
            for (i = 0; i < glModel->vertexCount; i++) {
                glModel->vertexY[i] += SceneGraph::getTileHeight(Player::plane, glModel->vertexX[i] + x, glModel->vertexZ[i] + y) - baseHeight;
            }
            glModel->vertexBuffer->valid = false;
            glModel->bounds->valid = false;
        }
    } else {
        Ref<SoftwareModel> swModel = jcast<SoftwareModel>(model);
        if ((baseHeight != SceneGraph::getTileHeight(Player::plane, minX + x, minZ + y)) || (baseHeight != SceneGraph::getTileHeight(Player::plane, x + maxX, maxZ + y))) {
            for (i = 0; i < swModel->vertexCount; i++) {
                swModel->vertexY[i] += SceneGraph::getTileHeight(Player::plane, x + swModel->vertexX[i], swModel->vertexZ[i] + y) - baseHeight;
            }
            swModel->boundsValid = false;
        }
    }
    return model;
}

// static initializers, in Java's textual order
void HintArrowManager::clinit() {
    models = jnew<SoftLruHashTable>(4);
}

} // namespace rt4
