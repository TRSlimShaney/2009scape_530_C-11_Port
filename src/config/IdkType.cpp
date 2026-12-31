#include "config/IdkType.h"

#include "client/Client.h"
#include "cache/Js5.h"
#include "config/IdkTypeList.h"
#include "core/Buffer.h"
#include "graphics/RawModel.h"
#include "graphics/SimpleModels.h"

namespace rt4 {

namespace {

bool areReady(Client& client, ArrayView<const int> models) {
    bool isReady = true;
    for (const int model : models) isReady &= model == -1 || client.idkTypes.modelsArchive->isFileReady(model, 0);
    return isReady;
}

} // namespace

void IdkType::decodeField(int field, Buffer& buffer) {
    if (field == 1) feature = buffer.g1();
    else if (field == 2) models = buffer.g2s(buffer.g1());
    else if (field == 3) disable = true;
    else if (field >= 60 && field < 70) headModels.at(field - 60) = buffer.g2();
    else colors.decodeField(field, buffer);
}

bool IdkType::isBodyModelReady(Client& client) const { return models.empty() || areReady(client, models); }
bool IdkType::isHeadModelReady(Client& client) const { return areReady(client, headModels); }

Ref<RawModel> IdkType::getBodyModel(Client& client, bool isFar) const {
    if (models.empty()) return nullptr;
    const int count = models.length();
    UniqueArray<Ref<RawModel>> parts(count);
    for (int i = 0; i < count; i++) parts[i] = client.simpleModels.get(client.idkTypes.modelsArchive, models.at(i), isFar);
    const Ref<RawModel> whole = count == 1 ? parts[0] : makeRef<RawModel>(parts, count);
    colors.applyWithoutPalette(client, *whole);
    return whole;
}

Ref<RawModel> IdkType::getHeadModel(Client& client) const {
    int count = 0;
    UniqueArray<Ref<RawModel>> parts(headModels.length());
    for (const int model : headModels) {
        if (model != -1) parts[count++] = RawModel::create(client.idkTypes.modelsArchive, model);
    }
    const Ref<RawModel> whole = makeRef<RawModel>(parts, count);
    colors.applyWithoutPalette(client, *whole);
    return whole;
}

} // namespace rt4
