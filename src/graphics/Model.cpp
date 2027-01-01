#include "graphics/Model.h"

#include "client/Client.h"
#include <algorithm>
#include <cstdint>

#include "config/ConsoleProfile.h"
#include "config/GlobalConfig.h"
#include "core/Arithmetic.h"
#include "core/Array.h"
#include "core/IntUtils.h"
#include "core/MathUtils.h"
#include "graphics/AnimFrameset.h"
#include "graphics/AnimLoop.h"
#include "graphics/PartPoser.h"
#include "graphics/Rasteriser.h"
#include "graphics/SceneSaver.h"
#include "graphics/ModelPicks.h"

namespace rt4 {


using namespace transformation;

namespace {

enum : int { SUBPIXEL_BITS = 4 };  // of a GlModel that is being animated

// The angle from a to b the short way around a circle of this size.
int shortWay(int a, int b, int circle) {
    const int difference = (b - a) & (circle - 1);
    return difference >= circle / 2 ? difference - circle : difference;
}

} // namespace

struct Model::Frames {
    const AnimBase* base;
    Ref<AnimFrame> first;
    Ref<AnimFrame> second;  // or null
    int time, duration;

    Frames(const Ref<AnimFrameset>& frameset1, int frame1, const Ref<AnimFrameset>& frameset2, int frame2, int time, int duration, const AnimBase* sharedBase = nullptr)
        : first(frameset1->frame(frame1)), second(frameset2 ? frameset2->frame(frame2) : nullptr), time(time), duration(duration) {
        base = sharedBase ? sharedBase : first->base.get();
        if (second && second->base.get() != base) second = nullptr;
    }
};

void Model::applyAnimation(Client& client, const Ref<AnimFrameset>& frameset1, int frame1, const Ref<AnimFrameset>& frameset2, int frame2, int time, int duration, bool turnNormals) {
    applyMaskedAnimation(client, frameset1, frame1, frameset2, frame2, time, duration, ALL_PARTS, turnNormals, {});
}

void Model::applyMaskedAnimation(Client& client, const Ref<AnimFrameset>& frameset1, int frame1, const Ref<AnimFrameset>& frameset2, int frame2, int time, int duration, int partMask, bool turnNormals, ArrayView<const int> matrix) {
    if (frame1 == -1 || boneVertices == nullptr) return;
    const Frames frames(frameset1, frame1, frameset2, frame2, time, duration);
    startAnimation(client, *frames.base);
    applyFrames(client, frames, {}, false, turnNormals, partMask, matrix);
    endAnimation(client);
}

void Model::applyDualAnimation(Client& client, const Ref<AnimFrameset>& framesetA1, int frameA1, const Ref<AnimFrameset>& framesetA2, int frameA2, int timeA, int durationA,
                               const Ref<AnimFrameset>& framesetB1, int frameB1, const Ref<AnimFrameset>& framesetB2, int frameB2, int timeB, int durationB,
                               ArrayView<const bool> second, bool turnNormals) {
    if (frameA1 == -1) return;
    if (second.empty() || frameB1 == -1) {
        applyAnimation(client, framesetA1, frameA1, framesetA2, frameA2, timeA, durationA, turnNormals);
        return;
    }
    if (boneVertices == nullptr) return;
    const Frames framesA(framesetA1, frameA1, framesetA2, frameA2, timeA, durationA);
    const Frames framesB(framesetB1, frameB1, framesetB2, frameB2, timeB, durationB, framesA.base);
    startAnimation(client, *framesA.base);
    applyFrames(client, framesA, second, false, turnNormals, ALL_PARTS, {});
    client.pivot.x = client.pivot.y = client.pivot.z = 0;
    applyFrames(client, framesB, second, true, turnNormals, ALL_PARTS, {});
    endAnimation(client);
}

void Model::applyShadowAnimation(Client& client, const Ref<AnimFrameset>& frameset, int frameIndex) {
    if (frameIndex == -1 || boneVertices == nullptr) return;
    const Ref<AnimFrame> held = frameset->frame(frameIndex);
    const AnimFrame& frame = *held;
    const AnimBase& base = *frame.base;
    startAnimation(client, base);
    for (const AnimFrame::Move& move : frame.moves) {
        const AnimBase::Group& group = base.groups[move.group];
        if (!group.movesShadow) continue;
        if (move.origin != -1) transformAll(client, ORIGIN, 0, 0, 0);
        transformAll(client, group.type, move.x, move.y, move.z);
    }
    endAnimation(client);
}

// The filter, if there is one, leaves out the transformations for which it doesn't have filterValue.
void Model::applyFrames(Client& client, const Frames& frames, ArrayView<const bool> filter, bool filterValue, bool turnNormals, int partMask, ArrayView<const int> matrix) {
    const AnimBase& base = *frames.base;
    const auto isWanted = [&](int index) { return filter.empty() || filter[index] == filterValue || base.groups[index].type == ORIGIN; };
    // Not in the original: a PartPoser works out a center only when something turns around it, or moves, which is often not so:
    // the model may not have the bones.
    PartPoser& poser = client.partPoser;
    const bool usesPoser = poser.isOn();
    int waiting = -1, waitingX = 0, waitingY = 0, waitingZ = 0;  // a group that is an ORIGIN
    const auto settle = [&] {
        if (waiting != -1) poser.change(client.pivot, ORIGIN, poser.unitsIn(waiting), waitingX, waitingY, waitingZ);
        waiting = -1;
    };
    const auto apply = [&](int index, int x, int y, int z) {
        const AnimBase::Group& group = base.groups[index];
        const int mask = partMask & group.parts;
        if (usesPoser && mask == ALL_PARTS && group.type <= SCALE) {
            if (group.type == ORIGIN) {
                waiting = index;
                waitingX = x;
                waitingY = y;
                waitingZ = z;
            } else if (group.type == SCALE ? x == 128 && y == 128 && z == 128 : (x | y | z) == 0) {
                // leaves everything where it is
            } else if (!poser.unitsIn(index).empty()) {
                settle();
                poser.change(client.pivot, group.type, poser.unitsIn(index), x, y, z);
            }
            return;
        }
        settle();
        transform(client, base, index, x, y, z, turnNormals, mask, matrix);
    };
    const AnimFrame& first = *frames.first;
    if (!frames.second || frames.time == 0) {
        for (const AnimFrame::Move& move : first.moves) {
            if (!isWanted(move.group)) continue;
            if (move.origin != -1) apply(move.origin, 0, 0, 0);
            apply(move.group, move.x, move.y, move.z);
        }
        settle();
        return;
    }
    const AnimFrame& second = *frames.second;
    const int time = frames.time, duration = frames.duration;
    size_t nextFirst = 0, nextSecond = 0;
    while (nextFirst < first.moves.size() || nextSecond < second.moves.size()) {
        // The next group that one of them has
        const int inFirst = nextFirst < first.moves.size() ? first.moves[nextFirst].group : INT16_MAX, inSecond = nextSecond < second.moves.size() ? second.moves[nextSecond].group : INT16_MAX;
        const int index = std::min(inFirst, inSecond);
        const bool isInFirst = inFirst == index, isInSecond = inSecond == index;
        const int type = base.groups[index].type;
        const int16_t none = type == SCALE ? 128 : 0;
        const AnimFrame::Move still = {(int16_t)index, none, none, none, -1, 0};
        const AnimFrame::Move& a = isInFirst ? first.moves[nextFirst++] : still;
        const AnimFrame::Move& b = isInSecond ? second.moves[nextSecond++] : still;
        if (!isWanted(index)) continue;
        const auto partWay = [&](int difference) { return difference == 0 && duration != 0 ? 0 : divide(difference * time, duration); };
        int x = a.x, y = a.y, z = a.z;
        if ((a.flags & 2) != 0 || (b.flags & 1) != 0) {
            // stays until the next frame
        } else if (type == ROTATE) {
            int to[3] = {b.x, b.y, b.z};
            if (!client.config.keepsMistakes) takeNearerAngles({x, y, z}, to);
            x = (x + partWay(shortWay(x, to[0], 2048))) & 2047;
            y = (y + partWay(shortWay(y, to[1], 2048))) & 2047;
            z = (z + partWay(shortWay(z, to[2], 2048))) & 2047;
        } else {
            x = type == COLOR ? (x + partWay(shortWay(a.x, b.x, 64))) & 63 : x + partWay(b.x - a.x);  // hues are on a circle
            y += partWay(b.y - a.y);
            z += partWay(b.z - a.z);
        }
        const int origin = a.origin != -1 ? a.origin : b.origin;
        if (origin != -1) apply(origin, 0, 0, 0);
        apply(index, x, y, z);
    }
    settle();
}

void Model::turnQuarters(int clockwise, bool) {
    if (clockwise == 1) rotateClockwise();
    else if (clockwise == 2) rotate180();
    else if (clockwise == 3) rotateCounterClockwise();
}

void Model::startAnimation(Client& client, const AnimBase& base) {
    if (gl_) {
        for (int i = 0; i < vertexCount; i++) {
            vertexX[i] <<= SUBPIXEL_BITS;
            vertexY[i] <<= SUBPIXEL_BITS;
            vertexZ[i] <<= SUBPIXEL_BITS;
        }
    }
    client.pivot.x = client.pivot.y = client.pivot.z = 0;
    SceneSaver* const saver = client.rasteriser.saver();
    if (saver) saver->beginPose(body(), vertexCount);
    client.partPoser.stop();
    if (!gl_ && ConsoleProfile::isSd() && saver == nullptr && client.partPoser.isAllowed) {
        if (isPackedToShow_) client.partPoser.begin(packedToShow_.data(), boneVertices.data(), &base);
        else client.partPoser.begin(body(), &base);
    }
}

void Model::endAnimation(Client& client) {
    if (client.partPoser.isOn()) {
        client.partPoser.finish();
        client.partPoser.stop();
    }
    finishAnimation();
    if (SceneSaver* const saver = client.rasteriser.saver()) saver->endPose(body(), vertexCount);
}

void Model::finishAnimation() {
    if (gl_) {
        for (int i = 0; i < vertexCount; i++) {
            vertexX[i] = (vertexX[i] + 7) >> SUBPIXEL_BITS;
            vertexY[i] = (vertexY[i] + 7) >> SUBPIXEL_BITS;
            vertexZ[i] = (vertexZ[i] + 7) >> SUBPIXEL_BITS;
        }
    }
    verticesChanged();
}

// True if these bones have any triangles, in the mask or not.
template <typename Function>
bool Model::forTriangles(ArrayView<const uint8_t> bones, int mask, Function function) const {
    const int16_t* const sources = mask == ALL_PARTS ? nullptr : triangleSources.data();
    bool any = false;
    for (const uint8_t bone : bones) {
        if (bone >= boneTriangles.length()) continue;
        for (const int triangle : boneTriangles[bone]) {
            any = true;
            if (!sources || (mask & sources[triangle]) != 0) function(triangle);
        }
    }
    return any;
}

void Model::transform(Client& client, const AnimBase& base, int group, int x, int y, int z, bool turnNormals, int mask, ArrayView<const int> allMatrix) {
    const int type = base.groups[group].type;
    const ArrayView<const uint8_t> bones = base.groups[group].bones;
    if (type == ALPHA) {
        if (boneTriangles == nullptr || triangleAlpha == nullptr) return;
        if (forTriangles(bones, mask, [&](int i) { addAlpha(i, x); })) alphaChanged();
    } else if (type == COLOR) {
        if (boneTriangles == nullptr) return;
        if (forTriangles(bones, mask, [&](int i) { addColor(i, x, y, z); })) colorsChanged();
    } else {
        if (client.partPoser.isOn()) {
            if (mask == ALL_PARTS) {
                client.partPoser.change(client.pivot, type, client.partPoser.unitsIn(group), x, y, z);
                return;
            }
            client.partPoser.finish();  // and this one in the usual way
            client.partPoser.begin(body(), &base);
        }
        const int* const matrix = mask == ALL_PARTS ? nullptr : allMatrix.data();
        if (SceneSaver* const saver = client.rasteriser.saver()) saver->addTransform(type, bones, x, y, z, mask, matrix);
        posing::transform(body(), client.pivot, type, bones, x, y, z, mask, matrix, gl_ ? SUBPIXEL_BITS : 0);
        if (type == ROTATE && matrix == nullptr && turnNormals) this->turnNormals(bones, mask, Rotation(x, y, z));
    }
}

// The same for the whole model.
void Model::transformAll(Client& client, int type, int x, int y, int z) {
    needVertices();
    if (type == ORIGIN) {
        client.pivot.x = x;
        client.pivot.y = y;
        client.pivot.z = z;
        if (vertexCount == 0) return;
        int sumX = 0, sumY = 0, sumZ = 0;
        for (int i = 0; i < vertexCount; i++) {
            sumX += vertexX[i];
            sumY += vertexY[i];
            sumZ += vertexZ[i];
        }
        client.pivot.x += sumX / vertexCount;
        client.pivot.y += sumY / vertexCount;
        client.pivot.z += sumZ / vertexCount;
    } else if (type == MOVE) {
        for (int i = 0; i < vertexCount; i++) {
            vertexX[i] += x;
            vertexY[i] += y;
            vertexZ[i] += z;
        }
    } else if (type == ROTATE) {
        const Rotation rotation(x, y, z);
        for (int i = 0; i < vertexCount; i++) {
            int atX = vertexX[i] - client.pivot.x, atY = vertexY[i] - client.pivot.y, atZ = vertexZ[i] - client.pivot.z;
            rotation.apply(atX, atY, atZ);
            vertexX[i] = atX + client.pivot.x;
            vertexY[i] = atY + client.pivot.y;
            vertexZ[i] = atZ + client.pivot.z;
        }
    } else if (type == SCALE) {
        for (int i = 0; i < vertexCount; i++) {
            vertexX[i] = (vertexX[i] - client.pivot.x) * x / 128 + client.pivot.x;
            vertexY[i] = (vertexY[i] - client.pivot.y) * y / 128 + client.pivot.y;
            vertexZ[i] = (vertexZ[i] - client.pivot.z) * z / 128 + client.pivot.z;
        }
    } else if (type == ALPHA) {
        if (triangleAlpha == nullptr) return;
        for (int i = 0; i < triangleCount; i++) addAlpha(i, x);
        alphaChanged();
    } else if (type == COLOR) {
        for (int i = 0; i < triangleCount; i++) addColor(i, x, y, z);
        colorsChanged();
    }
}

void Model::addAlpha(int triangle, int amount) {
    int8_t& alpha = triangleAlpha[triangle];
    alpha = (int8_t)ints::clamp((alpha & 0xFF) + amount * 8, 0, 255);
}

void Model::addColor(int triangle, int hue, int saturation, int lightness) {
    int16_t& color = triangleColors[triangle];
    if (gl_) saturation /= 4;
    const int newHue = ((color >> 10) + hue) & 63;
    const int newSaturation = ints::clamp(((color >> 7) & 7) + saturation, 0, 7);
    const int newLightness = ints::clamp((color & 127) + lightness, 0, 127);
    color = (int16_t)(newHue << 10 | newSaturation << 7 | newLightness);
}

BoneGroups::BoneGroups(ArrayView<const int> bones, int count) {
    int next[256] = {};
    int last = 0;
    for (int i = 0; i < count; i++) {
        const int bone = bones[i] & 0xFF;
        next[bone]++;
        last = std::max(last, bone);
    }
    data_ = Array<uint16_t>(last + 3 + count);
    data_[0] = (uint16_t)(last + 1);
    int start = 0;
    for (int bone = 0; bone <= last; bone++) {
        const int size = next[bone];
        next[bone] = start;
        data_[1 + bone] = (uint16_t)start;
        start += size;
    }
    data_[last + 2] = (uint16_t)start;
    for (int i = 0; i < count; i++) data_[last + 3 + next[bones[i] & 0xFF]++] = (uint16_t)i;
}

bool Model::isVisible(Client& client, View& view, bool& mayPick, int yaw, int pitchSin, int pitchCos, int cameraYawSin, int cameraYawCos, int x, int y, int z, int maxDepth, bool wantsPick) {
    const Wrapping wideX = x, wideY = y, wideZ = z;
    const Bounds& box = bounds();
    mayPick = false;
    const int radius = box.radius;
    const Wrapping ahead = (wideZ * cameraYawCos - wideX * cameraYawSin) >> 16;
    view.depth = (wideY * pitchSin + ahead * pitchCos) >> 16;
    view.farthest = view.depth + ((Wrapping(radius) * pitchCos + Wrapping(box.maxY) * pitchSin) >> 16);
    if (view.farthest <= 50) return false;
    view.nearest = view.depth + ((Wrapping(-radius) * pitchCos + Wrapping(box.minY) * pitchSin) >> 16);
    if (view.nearest >= maxDepth) return false;
    const Wrapping middleX = (wideZ * cameraYawSin + wideX * cameraYawCos) >> 16;
    const auto onPicture = [&](int down) { return Wrapping(client.rasteriser.zoomed(down)) << 9; };
    const int left = Wrapping(client.rasteriser.zoomedAcross(middleX - radius)) << 9, right = Wrapping(client.rasteriser.zoomedAcross(middleX + radius)) << 9;
    const int margin = client.rasteriser.screenMargin;
    if (right / view.farthest <= client.rasteriser.screenLowerX - margin || left / view.farthest >= client.rasteriser.screenUpperX + margin) return false;
    const Wrapping middleY = (wideY * pitchCos - ahead * pitchSin) >> 16;
    const int bottom = onPicture(middleY + ((Wrapping(radius) * pitchSin + Wrapping(box.maxY) * pitchCos) >> 16));
    if (bottom / view.farthest <= client.rasteriser.screenLowerY - margin) return false;
    const int top = onPicture(middleY + ((Wrapping(-radius) * pitchSin + Wrapping(box.minY) * pitchCos) >> 16));
    if (top / view.farthest >= client.rasteriser.screenUpperY + margin) return false;

    view.zoom = client.rasteriser.zoom;
    view.zoomAcross = client.rasteriser.zoomAcross;
    view.isTurned = yaw != 0;
    view.yawSin = MathUtils::sin.at(yaw);
    view.yawCos = MathUtils::cos.at(yaw);
    view.pitchSin = pitchSin;
    view.pitchCos = pitchCos;
    view.cameraYawSin = cameraYawSin;
    view.cameraYawCos = cameraYawCos;
    view.x = x;
    view.y = y;
    view.z = z;

    if (!wantsPick || !client.picks.isEnabled || view.nearest <= 0) return true;
    int minX = left / (middleX > 0 ? view.farthest : view.nearest);
    int maxX = right / (middleX > 0 ? view.nearest : view.farthest);
    int minY = top / (middleY > 0 ? view.farthest : view.nearest);
    int maxY = bottom / (middleY > 0 ? view.nearest : view.farthest);
    const auto isInside = [&] { return client.picks.x >= minX && client.picks.x <= maxX && client.picks.y >= minY && client.picks.y <= maxY; };
    if (!isInside()) return true;
    // That was a guess; now the box itself
    minX = minY = 999999;
    maxX = maxY = -999999;
    for (int corner = 0; corner < 8; corner++) {
        int cornerX = corner & 1 ? box.maxX : box.minX;
        int cornerZ = corner & 2 ? box.maxZ : box.minZ;
        int cornerY = corner & 4 ? box.maxY : box.minY;
        view.apply(cornerX, cornerY, cornerZ);
        if (cornerZ <= 0) continue;
        const int screenX = (cornerX << 9) / cornerZ, screenY = (cornerY << 9) / cornerZ;
        minX = std::min(minX, screenX);
        maxX = std::max(maxX, screenX);
        minY = std::min(minY, screenY);
        maxY = std::max(maxY, screenY);
    }
    mayPick = isInside();
    return true;
}

// Whether the point is in the box around the triangle.
bool Model::isNearTriangle(int x, int y, int xA, int yA, int xB, int yB, int xC, int yC) {
    return !(y < yA && y < yB && y < yC) && !(y > yA && y > yB && y > yC) && !(x < xA && x < xB && x < xC) && !(x > xA && x > xB && x > xC);
}

} // namespace rt4
