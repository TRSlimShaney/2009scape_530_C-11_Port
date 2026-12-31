#include "Poses.h"

#include <algorithm>
#include <cstdlib>
#include <cstring>

#include "graphics/Posing.h"

namespace ps2 {

Poses::Poses(const void* file)
    : file_(static_cast<const uint8_t*>(file)), poses_(reinterpret_cast<const scene::Pose*>(file_ + static_cast<const scene::Header*>(file)->poses.at)), count_((int)static_cast<const scene::Header*>(file)->poses.count) {
    uint32_t most = 0;
    for (int i = 0; i < count_; i++) {
        most = std::max(most, poses_[i].vertices);
        vertices += (int)poses_[i].vertices;
        changes += (int)poses_[i].changes.count;
    }
    x_.resize(most);
    y_.resize(most);
    z_.resize(most);
    results_.resize((size_t)vertices * 3);
    byParts_.resize((size_t)vertices);
    parts_.reserve((size_t)count_);
    for (int i = 0; i < count_; i++) parts_.emplace_back(items<int16_t>(poses_[i].beforeAt), (int)poses_[i].vertices, items<uint16_t>(poses_[i].bonesAt), items<int16_t>(poses_[i].sourcesAt));
}

void Poses::run() {
    int16_t* to = results_.data();
    for (int i = 0; i < count_; i++) {
        const scene::Pose& pose = poses_[i];
        const int16_t* from = items<int16_t>(pose.beforeAt);
        int *const x = x_.data(), *const y = y_.data(), *const z = z_.data();
        for (uint32_t v = 0; v < pose.vertices; v++) {
            x[v] = *from++;
            y[v] = *from++;
            z[v] = *from++;
        }
        const rt4::posing::Body body = {x, y, z, items<uint16_t>(pose.bonesAt), items<int16_t>(pose.sourcesAt)};
        rt4::ModelPivot pivot;
        const scene::Change* const changes = items<scene::Change>(pose.changes.at);
        for (uint32_t c = 0; c < pose.changes.count; c++) {
            const scene::Change& change = changes[c];
            rt4::posing::transform(body, pivot, change.type, rt4::ArrayView<const uint8_t>(items<uint8_t>(change.bonesAt), (int)change.bones), change.x, change.y, change.z, change.mask, items<int>(change.matrixAt), 0);
        }
        for (uint32_t v = 0; v < pose.vertices; v++) {
            *to++ = (int16_t)x[v];
            *to++ = (int16_t)y[v];
            *to++ = (int16_t)z[v];
        }
    }
}

void Poses::runByParts() {
    Vertex* to = byParts_.data();
    for (int i = 0; i < count_; i++) {
        const scene::Pose& pose = poses_[i];
        const scene::Change* const changes = items<scene::Change>(pose.changes.at);
        if (Parts::canPose(changes, (int)pose.changes.count)) parts_[(size_t)i].pose(file_, changes, (int)pose.changes.count, to);
        to += pose.vertices;
    }
}

Poses::Difference Poses::difference() const {
    Difference all;
    const Vertex* from = byParts_.data();
    for (int i = 0; i < count_; i++) {
        const scene::Pose& pose = poses_[i];
        const int16_t* right = items<int16_t>(pose.afterAt);
        if (!Parts::canPose(items<scene::Change>(pose.changes.at), (int)pose.changes.count)) {
            all.asBefore++;
            from += pose.vertices;
            continue;
        }
        for (uint32_t v = 0; v < pose.vertices; v++, from++, right += 3) {
            const int most = std::max(std::abs(from->x - right[0]), std::max(std::abs(from->y - right[1]), std::abs(from->z - right[2])));
            all.most = std::max(all.most, most);
            all.other += most != 0;
            all.more += most > 1;
        }
    }
    return all;
}

int Poses::wrong() const {
    int all = 0;
    const int16_t* result = results_.data();
    for (int i = 0; i < count_; i++) {
        const size_t numbers = (size_t)poses_[i].vertices * 3;
        all += std::memcmp(result, items<int16_t>(poses_[i].afterAt), numbers * 2) != 0;
        result += numbers;
    }
    return all;
}

} // namespace ps2
