#include "graphics/ModelPool.h"

namespace rt4 {

// Their arrays are shared already, so that it is enough to compare where they are.
uint32_t ModelPool::OfModel::hash(const Ref<SoftwareModel>& one) {
    uint32_t all = 0;
    for (const void* const part : {(const void*)one->packedVertices_.data(), (const void*)one->packedColors_.data(), (const void*)one->triangleA_.data()}) all = (all ^ (uint32_t)((uintptr_t)part >> 4)) * 16777619u;
    return all ^ all >> 15;
}

bool ModelPool::OfModel::isSame(const Ref<SoftwareModel>& a, const Ref<SoftwareModel>& b) {
    return a->vertexCount == b->vertexCount && a->triangleCount == b->triangleCount && a->pickable == b->pickable && a->packedVertices_ == b->packedVertices_ && a->packedColors_ == b->packedColors_
        && a->triangleA_ == b->triangleA_ && a->triangleB_ == b->triangleB_ && a->triangleC_ == b->triangleC_ && a->priorities_ == b->priorities_ && a->priority_ == b->priority_
        && a->trianglePlanes_ == b->trianglePlanes_ && a->planes_ == b->planes_ && a->triangleAlpha == b->triangleAlpha && a->triangleTextures == b->triangleTextures;
}

Ref<SoftwareModel> ModelPool::share(const Ref<SoftwareModel>& model) {
    SoftwareModel& it = *model;
    if (!it.packedVertices_) return model;
    for (Array<uint16_t>* const one : {&it.triangleA_, &it.triangleB_, &it.triangleC_, &it.packedColors_}) if (*one) *one = numbers_.share(*one);
    for (Array<int16_t>* const one : {&it.packedVertices_, &it.triangleTextures}) if (*one) *one = shorts_.share(*one);
    for (Array<int8_t>* const one : {&it.priorities_, &it.trianglePlanes_, &it.triangleAlpha}) if (*one) *one = bytes_.share(*one);
    if (it.planes_) it.planes_ = planes_.share(it.planes_);
    return models_.share(model);
}

void ModelPool::forgetUnused() {
    models_.forgetUnused();  // first, as they have the others
    bytes_.forgetUnused();
    shorts_.forgetUnused();
    numbers_.forgetUnused();
    planes_.forgetUnused();
}

void ModelPool::clear() {
    models_.clear();
    bytes_.clear();
    shorts_.clear();
    numbers_.clear();
    planes_.clear();
}

} // namespace rt4
