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

struct HintArrows::Hidden {
    ObjectCache<Ref<Model>> models{4};
};

namespace {

typedef HintArrows::Hidden Hidden;

} // namespace

HintArrows::HintArrows(Client& client) : client_(client), hidden(new Hidden()) {}
HintArrows::~HintArrows() = default;

void HintArrows::clean() { Hidden& my = *hidden; my.models.clean(5); }
void HintArrows::removeOld() { Hidden& my = *hidden; my.models.removeOld(); }
void HintArrows::clear() { Hidden& my = *hidden; my.models.clear(); }

Ref<Model> HintArrows::make(int modelId, int angle, int x, int y, int height, Model& body) {
    Hidden& my = *hidden;
    Ref<Model> model = my.models.get(modelId);
    if (model == nullptr) {
        const Ref<RawModel> raw = RawModel::create(client_.archives.all[Archives::MODELS], modelId);
        if (raw == nullptr) return nullptr;
        model = raw->createModel(client_, 64, 768, -50, -10, -50);
        my.models.put(model, modelId);
    }
    model = model->copyForAnimation(client_, true, true, true);
    if (angle != 0) model->rotateY(angle);
    const auto rise = [&](int atX, int atY) { return client_.scene.getTileHeight(client_.user.plane, x + atX, y + atY) - height; };
    const Bounds& area = body.bounds();
    if (rise(area.minX, area.minZ) != 0 || rise(area.maxX, area.maxZ) != 0) {
        model->needVertices();
        for (int i = 0; i < model->vertexCount; i++) model->vertexY.at(i) += rise(model->vertexX.at(i), model->vertexZ.at(i));
        model->verticesChanged();
    }
    return model;
}

} // namespace rt4
