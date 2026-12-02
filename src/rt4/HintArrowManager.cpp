// rt4/HintArrowManager.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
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

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- HintArrowManager ------------------------------------------------------

jvm::Ref<SoftLruHashTable> HintArrowManager::models;

HintArrowManager::HintArrowManager() {
}

HintArrowManager::~HintArrowManager() {
}

// client!mh.c (II)V
void HintArrowManager::clean() {
    HintArrowManager::models->clean(5);
}

// client!og.a (I)V
void HintArrowManager::removeSoft() {
    HintArrowManager::models->removeSoft();
}

// client!oi.b (I)V
void HintArrowManager::clear() {
    HintArrowManager::models->clear();
}

// client!rm.a (ZIIIILclient!ak;I)Lclient!ak;
jvm::Ref<Model> HintArrowManager::getModel(jint rotation, jint y, jint modelId, jint x, jvm::Ref<Model> baseModel, jint baseHeight) {
    jlong cacheKey = (jlong)modelId;
    jvm::Ref<Model> model = jvm::jcast<Model>(HintArrowManager::models->get(cacheKey));
    if (model == nullptr) {
        jvm::Ref<RawModel> rawModel = RawModel::create(client::js5Archive7, modelId);
        if (rawModel == nullptr) {
            return nullptr;
        }
        model = rawModel->createModel(64, 768, -50, -10, -50);
        HintArrowManager::models->put(model, cacheKey);
    }
    jint minX = baseModel->getMinX();
    jint maxX = baseModel->getMaxX();
    jint minZ = baseModel->getMinZ();
    jint maxZ = baseModel->getMaxZ();
    model = model->copyForAnimation(true, true, true);
    if (rotation != 0) {
        model->rotateY(rotation);
    }
    jint i = 0;
    if (GlRenderer::enabled) {
        jvm::Ref<GlModel> glModel = jvm::jcast<GlModel>(model);
        if ((baseHeight != SceneGraph::getTileHeight(Player::plane, x + minX, y + minZ)) || (baseHeight != SceneGraph::getTileHeight(Player::plane, x + maxX, maxZ + y))) {
            for (i = 0; i < glModel->vertexCount; i++) {
                glModel->vertexY[i] += SceneGraph::getTileHeight(Player::plane, glModel->vertexX[i] + x, glModel->vertexZ[i] + y) - baseHeight;
            }
            glModel->vertexBuffer->valid = false;
            glModel->bounds->valid = false;
        }
    } else {
        jvm::Ref<SoftwareModel> swModel = jvm::jcast<SoftwareModel>(model);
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
    models = jvm::jnew<SoftLruHashTable>(4);
}


} // namespace rt4
