#include "config/SpotAnimType.h"

#include "client/Client.h"
#include "cache/Js5.h"
#include "config/SeqType.h"
#include "config/SeqTypeList.h"
#include "config/SpotAnimTypeList.h"
#include "core/Buffer.h"
#include "graphics/Model.h"
#include "graphics/RawModel.h"

namespace rt4 {

void SpotAnimType::decodeField(int field, Buffer& buffer) {
    switch (field) {
        case 1: modelId = buffer.g2(); break;
        case 2: seqId = buffer.g2(); break;
        case 4: resizeXZ = buffer.g2(); break;
        case 5: resizeY = buffer.g2(); break;
        case 6: angle = buffer.g2(); break;
        case 7: ambient = buffer.g1(); break;
        case 8: contrast = buffer.g1(); break;
        case 9: alignToTerrain = true; break;
        default: colors.decodeField(field, buffer); break;
    }
}

Ref<Model> SpotAnimType::getModel(Client& client, int nextFrame, int frame, int time) const {
    Ref<Model> still = client.spotAnimTypes.models.get(id);
    if (still == nullptr) {
        const Ref<RawModel> raw = RawModel::create(client.spotAnimTypes.modelsArchive, modelId);
        if (raw == nullptr) return nullptr;
        colors.applyWithoutPalette(client, *raw);
        still = raw->createModel(client, ambient + 64, contrast + 850, -30, -50, -30);
        client.spotAnimTypes.models.put(still, id);
    }
    const bool moves = seqId != -1 && frame != -1;
    const Ref<Model> model = moves ? client.seqTypes.get(seqId)->animateSpotAnim(client, still, frame, nextFrame, time) : still->copyForAnimation(client, true, true, true);
    if (resizeXZ != 128 || resizeY != 128) model->resize(resizeXZ, resizeY, resizeXZ);
    if (angle == 90) model->rotateCounterClockwise();
    else if (angle == 180) model->rotate180();
    else if (angle == 270) model->rotateClockwise();
    return model;
}

} // namespace rt4
