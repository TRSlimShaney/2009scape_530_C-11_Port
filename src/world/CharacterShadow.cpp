#include "world/CharacterShadow.h"

#include "client/Client.h"
#include <algorithm>
#include <cstdint>
#include <vector>

#include "config/SeqType.h"
#include "config/SeqTypeList.h"
#include "core/Arithmetic.h"
#include "core/MathUtils.h"
#include "core/ObjectCache.h"
#include "graphics/AnimFrameset.h"
#include "graphics/Model.h"
#include "graphics/RawModel.h"
#include "world/Player.h"
#include "world/SceneGraph.h"
#include "world/User.h"

namespace rt4 {

namespace {

// A disc of three rings, the outer ones more like the edge. Where it is first seen shows a little in how
// it is rounded.
Ref<Model> build(Client& client, const CharacterShadow::Look& look, int fineX, int fineY) {
    static const int RADII[] = {64, 96, 128};
    const int corners = 6 + std::min(look.size, 5) * 3;
    const Ref<RawModel> model = makeRef<RawModel>(corners * 3 + 1, corners * 5);
    const int middle = model->addGroundVertex(0, 0);
    std::vector<int> rings[3];
    for (int ring = 0; ring < 3; ring++) {
        for (int i = 0; i < corners; i++) {
            const int angle = divide(i << 11, corners);
            rings[ring].push_back(model->addGroundVertex((fineX + MathUtils::sin.at(angle) * RADII[ring]) >> 16, (fineY + MathUtils::cos.at(angle) * RADII[ring]) >> 16));
        }
    }
    for (int ring = 0; ring < 3; ring++) {
        const int edge = (ring * 256 + 128) / 3, center = 256 - edge;
        const auto mix = [&](int bits) { return (Wrapping(look.centerColor & bits) * center + Wrapping(look.edgeColor & bits) * edge) & (bits << 8); };
        const int8_t alpha = (int8_t)((look.edgeAlpha * edge + look.centerAlpha * center) >> 8);
        const int16_t color = (int16_t)((mix(0x7F) + mix(0x380) + mix(0xFC00)) >> 8);
        for (int i = 0; i < corners; i++) {
            const int next = modulo(i + 1, corners);
            if (ring == 0) {
                model->addTriangle(middle, rings[0][next], rings[0][i], color, alpha);
                continue;
            }
            const std::vector<int> &inner = rings[ring - 1], &outer = rings[ring];
            model->addTriangle(inner[i], inner[next], outer[next], color, alpha);
            model->addTriangle(inner[i], outer[next], outer[i], color, alpha);
        }
    }
    return model->createModel(client, 64, 768, -50, -10, -50);
}

} // namespace

struct CharacterShadow::Hidden {
    ObjectCache<Ref<Model>> models{32};
};

namespace {

typedef CharacterShadow::Hidden Hidden;

} // namespace

CharacterShadow::CharacterShadow(Client& client) : client_(client), hidden(new Hidden()) {}
CharacterShadow::~CharacterShadow() = default;

Ref<Model> CharacterShadow::make(const Look& look, const Pose& pose) {
    Hidden& my = *hidden;
    const int64_t key = ((int64_t)look.edgeColor << 48) + (int64_t)(look.size + (look.centerAlpha << 16) + (look.edgeAlpha << 24)) + ((int64_t)look.centerColor << 32);
    Ref<Model> model = my.models.get(key);
    if (model == nullptr) {
        model = build(client_, look, pose.fineX, pose.fineY);
        my.models.put(model, key);
    }

    // As large as the body, but not larger than its tiles
    const int reach = look.size * 64 - 1, angle = pose.angle;
    int minX = -reach, maxX = reach, minZ = -reach, maxZ = reach;
    if (pose.isLong) {
        if (angle > 1664 || angle < 384) minZ -= 128;
        if (angle > 1152 && angle < 1920) maxX += 128;
        if (angle > 640 && angle < 1408) maxZ += 128;
        if (angle > 128 && angle < 896) minX -= 128;
    }
    const Bounds& body = pose.body->bounds();
    minX = std::max(minX, (int)body.minX);
    maxX = std::min(maxX, (int)body.maxX);
    minZ = std::max(minZ, (int)body.minZ);
    maxZ = std::min(maxZ, (int)body.maxZ);

    Ref<AnimFrameset> frameset;
    int frame = 0;
    if (pose.at.seq != nullptr) {
        const int id = pose.at.seq->frames[pose.at.frame];
        frameset = client_.seqTypes.getAnimFrameset(id, *pose.at.seq);
        frame = id & 0xFFFF;
    }
    const bool isAnimated = frameset != nullptr;
    model = model->copyForAnimation(client_, !isAnimated || !frameset->frame(frame)->changesAlpha, !isAnimated || !frameset->frame(frame)->changesColors, true);
    model->resize((maxX - minX) / 2, 128, (maxZ - minZ) / 2);
    model->translate((minX + maxX) / 2, 0, (minZ + maxZ) / 2);
    if (isAnimated) model->applyShadowAnimation(client_, frameset, frame);
    if (angle != 0) model->rotateY(angle);

    const auto groundAt = [&](int x, int z) { return client_.scene.getTileHeight(client_.user.plane, pose.fineX + x, pose.fineY + z); };
    if (groundAt(minX, minZ) != pose.height || groundAt(maxX, maxZ) != pose.height) {
        model->needVertices();
        for (int i = 0; i < model->vertexCount; i++) model->vertexY.at(i) += groundAt(model->vertexX.at(i), model->vertexZ.at(i)) - pose.height;
        model->verticesChanged();
    }
    return model;
}

void CharacterShadow::clean() { Hidden& my = *hidden; my.models.clean(5); }
void CharacterShadow::removeOld() { Hidden& my = *hidden; my.models.removeOld(); }
void CharacterShadow::clear() { Hidden& my = *hidden; my.models.clear(); }

} // namespace rt4
