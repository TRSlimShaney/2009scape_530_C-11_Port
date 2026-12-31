#include "world/PlayerAppearance.h"

#include "client/Client.h"
#include "client/MemoryMeter.h"
#include "config/BasType.h"
#include "config/BasTypeList.h"
#include "config/IdkType.h"
#include "config/IdkTypeList.h"
#include "config/NpcType.h"
#include "config/NpcTypeList.h"
#include "config/ObjType.h"
#include "config/ObjTypeList.h"
#include "core/Arithmetic.h"
#include "core/Array.h"
#include "core/UniqueArray.h"
#include "core/ObjectCache.h"
#include "graphics/GlModel.h"
#include "graphics/GlRenderer.h"
#include "graphics/RawModel.h"
#include "graphics/SimpleModel.h"
#include "graphics/SoftwareModel.h"
#include "world/NearModels.h"
#include "world/PlayerColors.h"

namespace rt4 {

const int PlayerAppearance::MALE_FEATURES[FEATURES] = {0, 1, 2, 3, 4, 5, 6, 14};
const int PlayerAppearance::FEMALE_FEATURES[FEATURES] = {7, 8, 9, 10, 11, 12, 13, 15};
const int PlayerAppearance::FEATURE_PARTS[FEATURES] = {8, 11, 4, 6, 9, 7, 10, 0};

namespace {

const int FAR_PERCENT = 30;  // of the triangles
const int64_t FAR_KEY = 0x4641524641524641;  // tells those models from the others

class Crc64 {
public:
    void add(int byte) {
        value_ ^= (uint64_t)byte & 0xFF;
        for (int bit = 0; bit < 8; bit++) value_ = (value_ & 1) != 0 ? (value_ >> 1) ^ 0xC96C5795D7870F42ull : value_ >> 1;
    }
    int64_t value() const { return (int64_t)value_; }

private:
    uint64_t value_ = ~(uint64_t)0;
};

// Both also start to load what is missing.
bool isBodyReady(Client& client, const PlayerAppearance::Parts& parts, bool female) {
    bool isReady = true;
    for (const int part : parts) {
        const int id = part & PlayerAppearance::ID;
        if ((part & PlayerAppearance::OBJ) != 0) isReady &= client.objTypes.get(id)->isWearModelReady(client, female);
        else if ((part & PlayerAppearance::KIT) != 0) isReady &= client.idkTypes.get(id)->isBodyModelReady(client);
    }
    return isReady;
}

bool isHeadReady(Client& client, const PlayerAppearance::Parts& parts, bool female) {
    bool isReady = true;
    for (const int part : parts) {
        const int id = part & PlayerAppearance::ID;
        if ((part & PlayerAppearance::OBJ) != 0) isReady &= client.objTypes.get(id)->isHeadModelReady(client, female);
        else if ((part & PlayerAppearance::KIT) != 0) isReady &= client.idkTypes.get(id)->isHeadModelReady(client);
    }
    return isReady;
}

Ref<Model> animateHead(Client& client, const Ref<Model>& model, const AnimationFrame& at) {
    return at.seq == nullptr ? model : at.seq->animateEntity(client, model, at.frame, at.nextFrame, at.time);
}

} // namespace

struct PlayerModels::Hidden {
    bool hasAnimationFailed = false;  // the last one asked for
    ObjectCache<Ref<Model>> bodies{260};
    ObjectCache<Ref<Model>> heads{5};
    int game = 0;
};

namespace {

typedef PlayerModels::Hidden Hidden;

} // namespace

PlayerModels::PlayerModels() : hidden(new Hidden()) {}
PlayerModels::~PlayerModels() = default;

void PlayerModels::useColorsOf(int game) { Hidden& my = *hidden; my.game = game; }

int PlayerModels::colorCount(int part) { Hidden& my = *hidden; return (int)PlayerColors::of(my.game).to[part].size(); }

void PlayerModels::clean() {
    Hidden& my = *hidden;
    my.bodies.clean(5);
    my.heads.clean(5);
}

void PlayerModels::removeOld() {
    Hidden& my = *hidden;
    my.bodies.removeOld();
    my.heads.removeOld();
}

void PlayerModels::removeUnused() { hidden->bodies.removeUnused(); }

void PlayerModels::clear() {
    Hidden& my = *hidden;
    my.bodies.clear();
    my.heads.clear();
}

int PlayerModels::count() { Hidden& my = *hidden; return my.bodies.size(); }

void PlayerAppearance::updateChecksum(Client& client) {
    PlayerModels::Hidden& my = *client.playerModels.hidden;
    const int64_t previous = checksum;
    Crc64 crc;
    crc.add(basId_ >> 8);
    crc.add(basId_);
    for (const int part : parts_) {
        for (int shift = 24; shift >= 0; shift -= 8) crc.add(part >> shift);
    }
    for (const int color : colors) crc.add(color);
    crc.add(gender ? 1 : 0);
    checksum = crc.value();
    if (previous != 0 && checksum != previous) my.bodies.remove(previous);
}

// The first kit there is for each feature
PlayerAppearance::Parts PlayerAppearance::usualParts(Client& client, bool female) {
    Parts parts{{}};
    for (int i = 0; i < FEATURES; i++) {
        for (int id = 0; id < client.idkTypes.count; id++) {
            const Ref<IdkType> type = client.idkTypes.get(id);
            if (type == nullptr || type->disable || type->feature != (female ? FEMALE_FEATURES : MALE_FEATURES)[i]) continue;
            parts[FEATURE_PARTS[i]] = KIT | id;
            break;
        }
    }
    return parts;
}

void PlayerAppearance::set(Client& client, const Colors& newColors, int newNpcId, bool female, const Parts& newParts, int newBasId) {
    basId_ = newBasId;
    npcId = newNpcId;
    gender = female;
    colors = newColors;
    parts_ = newParts;
    updateChecksum(client);
}

void PlayerAppearance::setGender(Client& client, bool female) {
    gender = female;
    updateChecksum(client);
}

void PlayerAppearance::setColor(Client& client, int part, int color) {
    colors[part] = color;
    updateChecksum(client);
}

void PlayerAppearance::setKit(Client& client, int feature, int kit) {
    for (int i = 0; i < FEATURES; i++) {
        if (feature != MALE_FEATURES[i] && feature != FEMALE_FEATURES[i]) continue;
        int& part = parts_[FEATURE_PARTS[i]];
        if (part == 0 || client.idkTypes.get(kit) == nullptr) return;
        part = KIT | kit;
        updateChecksum(client);
        return;
    }
}

int PlayerAppearance::getAppearanceHash(Client& client) const {
    if (npcId != -1) return client.npcTypes.get(npcId)->id + 305419896;
    return Wrapping(colors[0] << 25) + (colors[4] << 20) + (parts_[0] << 15) + (parts_[8] << 10) + (parts_[11] << 5) + parts_[1];
}

void PlayerAppearance::recolor(Client& client, RawModel& model) const {
    PlayerModels::Hidden& my = *client.playerModels.hidden;
    const PlayerColors& all = PlayerColors::of(my.game);
    for (size_t i = 0; i < colors.size(); i++) {
        const int color = colors[i];
        if (color < (int)all.to[i].size()) model.recolor(all.from[i], all.to[i][color]);
        if (color < (int)all.to2[i].size()) model.recolor(all.from2[i], all.to2[i][color]);
    }
}

Ref<Model> PlayerAppearance::makeBody(Client& client, const Parts& parts, bool isFar) const {
    const Ref<BasType> bas = basId_ == -1 ? Ref<BasType>() : client.basTypes.get(basId_);
    UniqueArray<Ref<RawModel>> models((int)parts.size());
    for (int i = 0; i < models.length(); i++) {
        const int id = parts[i] & ID;
        if ((parts[i] & OBJ) != 0) models.at(i) = client.objTypes.get(id)->getBodyModel(client, gender);
        else if ((parts[i] & KIT) != 0) models.at(i) = client.idkTypes.get(id)->getBodyModel(client);
        if (bas != nullptr && models.at(i) != nullptr) bas->parts[i].place(*models.at(i));
    }
    Ref<RawModel> whole = makeRef<RawModel>(models, models.length());
    recolor(client, *whole);
    if (isFar) whole = SimpleModel::make(*whole, FAR_PERCENT);
    const Ref<Model> model = whole->createModel(client, 64, 850, -30, -50, -30);
    if (client.gl.enabled) castRef<GlModel>(model)->release(client, GlModel::NORMALS, true);
    if (client.nearModels.isOn()) {
        if (client.gl.enabled) castRef<GlModel>(model)->packToMove();
        else castRef<SoftwareModel>(model)->packToMove();
    }
    return model;
}

Ref<Model> PlayerAppearance::getBodyModel(Client& client, const BodyPose& pose) {
    PlayerModels::Hidden& my = *client.playerModels.hidden;
    if (npcId != -1) return client.npcTypes.get(npcId)->getBodyModel(client, pose);
    Parts parts = parts_;
    int64_t key = checksum;
    // Some animations put something in the hands, or nothing.
    const auto hold = [&](int part, int obj, int shift) {
        if (obj < 0) return;
        parts[part] = obj == 65535 ? 0 : OBJ | obj;
        key ^= (int64_t)((uint64_t)(obj == 65535 ? 0xFFFFFFFFu : (uint32_t)parts[part]) << shift);
    };
    if (pose.action.seq != nullptr) {
        hold(5, pose.action.seq->mainhand, 32);
        hold(3, pose.action.seq->offhand, 0);
    }
    if (pose.isFar) key ^= FAR_KEY;
    Ref<Model> model = my.bodies.get(key);
    if (model == nullptr && (!isBodyReady(client, parts, gender) || (pose.waitsForRoom && !client.memoryMeter.hasRoomForModel()))) {
        if (lastKey_ != -1) model = my.bodies.get(lastKey_);
        if (model == nullptr) return nullptr;
    }
    if (model == nullptr) {
        model = makeBody(client, parts, pose.isFar);
        my.bodies.put(model, key);
        lastKey_ = key;
    }
    const Ref<BasType> bas = basId_ == -1 ? Ref<BasType>() : client.basTypes.get(basId_);
    const Ref<Model> animated = animateBody(client, model, pose, bas.get(), my.hasAnimationFailed);
    if (animated == nullptr && client.nearModels.isOn()) return model->copyForEntity(client, true, true, true);  // it may be packed
    return animated == nullptr ? model : animated;
}

Ref<Model> PlayerAppearance::getHeadModel(Client& client, const AnimationFrame& at) {
    PlayerModels::Hidden& my = *client.playerModels.hidden;
    if (npcId != -1) return client.npcTypes.get(npcId)->getHeadModel(client, at);
    Ref<Model> model = my.heads.get(checksum);
    if (model == nullptr) {
        if (!isHeadReady(client, parts_, gender)) return nullptr;
        UniqueArray<Ref<RawModel>> models((int)parts_.size());
        for (int i = 0; i < models.length(); i++) {
            const int id = parts_[i] & ID;
            if ((parts_[i] & OBJ) != 0) models.at(i) = client.objTypes.get(id)->getHeadModel(client, gender);
            else if ((parts_[i] & KIT) != 0) models.at(i) = client.idkTypes.get(id)->getHeadModel(client);
        }
        const Ref<RawModel> whole = makeRef<RawModel>(models, models.length());
        recolor(client, *whole);
        model = whole->createModel(client, 64, 768, -50, -10, -50);
        my.heads.put(model, checksum);
    }
    return animateHead(client, model, at);
}

Ref<Model> PlayerAppearance::getHeadModel(Client& client, int jaw, int beard, int hair, const AnimationFrame& at) const {
    PlayerModels::Hidden& my = *client.playerModels.hidden;
    const int64_t key = (int64_t)jaw | (int64_t)beard << 16 | (int64_t)hair << 32;
    Ref<Model> model = my.heads.get(key);
    if (model == nullptr) {
        Parts parts{{}};
        parts[0] = KIT | jaw;
        parts[1] = KIT | beard;
        parts[2] = KIT | hair;
        if (!isHeadReady(client, parts, gender)) return nullptr;
        UniqueArray<Ref<RawModel>> models(3);
        for (int i = 0; i < models.length(); i++) models.at(i) = client.idkTypes.get(parts[i] & ID)->getHeadModel(client);
        const Ref<RawModel> whole = makeRef<RawModel>(models, models.length());
        recolor(client, *whole);
        model = whole->createModel(client, 64, 768, -50, -10, -50);
        my.heads.put(model, key);
    }
    return animateHead(client, model, at);
}

} // namespace rt4
