#include "graphics/SimpleModels.h"

#include <algorithm>

#include "cache/Cache.h"
#include "cache/FileOnDisk.h"
#include "cache/Js5.h"
#include "core/Arrays.h"
#include "core/Buffer.h"
#include "graphics/RawModel.h"
#include "graphics/SimpleModel.h"

namespace rt4 {

const char* const SimpleModels::DATA = "simple_models.dat";
const char* const SimpleModels::INDEX[DETAILS] = {"simple_models.idx0", "simple_models.idx1", "simple_models.idx2"};

namespace {

// Each is kept as: the checksum of the model it was made from, FORMAT, what follows, the parts of the model that it has and
// their numbers, those parts, and a checksum of it all.
const int FORMAT = 1;  // another one for every change here, or in how they are made
const int START = 4 + 1 + 1, END = 4;
const int LONGEST = 1000000;  // bytes
enum Part { TYPES = 1, PRIORITIES = 2, ALPHA = 4, TEXTURES = 8, MAPPINGS = 16, TRIANGLE_BONES = 32, VERTEX_BONES = 64 };

// Reads or writes, so that the two can't differ.
class Parts {
public:
    Parts(Buffer& buffer, bool isWriting) : buffer_(buffer), isWriting_(isWriting) {}

    template <typename T>
    void one(T& value, int bytes) {
        if (isWriting_) bytes == 1 ? buffer_.p1((int)value) : buffer_.p2((int)value);
        else value = (T)(bytes == 1 ? buffer_.g1b() : buffer_.g2b());
    }
    template <typename T>
    void all(Array<T>& values, int count, int bytes) {
        if (!isWriting_) values = Array<T>(count);
        for (int i = 0; i < count; i++) one(values[i], bytes);
    }

    void of(RawModel& model) {
        int has = (model.triangleTypes ? TYPES : 0) | (model.trianglePriorities ? PRIORITIES : 0) | (model.triangleAlpha ? ALPHA : 0) | (model.triangleTextures ? TEXTURES : 0) |
                  (model.triangleMappings ? MAPPINGS : 0) | (model.triangleBones ? TRIANGLE_BONES : 0) | (model.vertexBones ? VERTEX_BONES : 0);
        int mappings = model.mappings ? model.mappings.length() : 0;
        one(has, 1);
        one(model.priority, 1);
        one(model.vertexCount, 2);
        one(model.triangleCount, 2);
        one(mappings, 2);
        for (Array<int>* const values : {&model.vertexX, &model.vertexY, &model.vertexZ}) all(*values, model.vertexCount, 2);
        if (has & VERTEX_BONES) all(model.vertexBones, model.vertexCount, 2);
        for (Array<uint16_t>* const values : {&model.triangleA, &model.triangleB, &model.triangleC}) all(*values, model.triangleCount, 2);
        all(model.triangleColors, model.triangleCount, 2);
        if (has & TYPES) all(model.triangleTypes, model.triangleCount, 1);
        if (has & PRIORITIES) all(model.trianglePriorities, model.triangleCount, 1);
        if (has & ALPHA) all(model.triangleAlpha, model.triangleCount, 1);
        if (has & TEXTURES) all(model.triangleTextures, model.triangleCount, 2);
        if (has & MAPPINGS) all(model.triangleMappings, model.triangleCount, 1);
        if (has & TRIANGLE_BONES) all(model.triangleBones, model.triangleCount, 2);
        if (mappings == 0) return;
        if (!isWriting_) model.mappings = Array<TextureMapping>(mappings);
        for (TextureMapping& mapping : model.mappings) {
            for (int8_t* const value : {&mapping.type, &mapping.rotation, &mapping.direction, &mapping.shift, &mapping.shiftU, &mapping.shiftV}) one(*value, 1);
            for (int16_t* const value : {&mapping.p, &mapping.m, &mapping.n, &mapping.scaleX, &mapping.scaleY, &mapping.scaleZ}) one(*value, 2);
        }
    }

private:
    Buffer& buffer_;
    const bool isWriting_;
};

bool fits(const RawModel& model) {
    const auto isShort = [](int value) { return value == (int16_t)value; };
    for (const Array<int>* const values : {&model.vertexX, &model.vertexY, &model.vertexZ, &model.vertexBones, &model.triangleBones})
        if (*values && !std::all_of(values->begin(), values->end(), isShort)) return false;
    return isShort(model.vertexCount) && isShort(model.triangleCount);
}

} // namespace

SimpleModels::SimpleModels() = default;
SimpleModels::~SimpleModels() = default;

void SimpleModels::open(Owned<FileOnDisk> data, Owned<FileOnDisk> nearIndex, Owned<FileOnDisk> farIndex, Owned<FileOnDisk> sceneryIndex) {
    dataFile_ = std::move(data);
    indexFiles_[SimpleModel::CLOSE_BY] = std::move(nearIndex);
    indexFiles_[SimpleModel::FAR_AWAY] = std::move(farIndex);
    indexFiles_[SimpleModel::SCENERY] = std::move(sceneryIndex);
    for (int i = 0; i < DETAILS; i++) caches_[i] = makeOwned<Cache>(i, dataFile_, indexFiles_[i], LONGEST);
    isOn = true;
}

void SimpleModels::close() {
    wanted_.clear();
    maker_ = nullptr;
    for (Owned<Cache>& cache : caches_) cache = nullptr;
    for (const Owned<FileOnDisk>* const file : {&dataFile_, &indexFiles_[0], &indexFiles_[1], &indexFiles_[2]}) if (*file != nullptr) (*file)->close();
}

SimpleModels::Found SimpleModels::find(const Wanted& one, Ref<RawModel>* simple) {
    const Array<int8_t> bytes = caches_[one.detail]->read(one.id);
    if (bytes == nullptr || bytes.length() < START + END) return NONE;
    Buffer buffer(bytes);
    buffer.offset = bytes.length() - END;
    if (buffer.g4() != Buffer::crc32(bytes, bytes.length() - END)) return NONE;
    buffer.offset = 0;
    if (buffer.g4() != one.models->getGroupChecksum(one.id) || buffer.g1() != FORMAT) return NONE;
    const Found found = (Found)buffer.g1();
    if (found == SIMPLE && simple != nullptr) {
        *simple = makeRef<RawModel>(0, 0);
        RawModel& empty = **simple;
        empty.triangleTypes = empty.trianglePriorities = empty.triangleAlpha = empty.triangleMappings = nullptr;
        empty.triangleTextures = nullptr;
        empty.vertexBones = empty.triangleBones = nullptr;
        Parts(buffer, false).of(**simple);
    }
    return found;
}

void SimpleModels::keep(const Wanted& one, const RawModel& whole, const RawModel& simple) {
    const bool isWorthIt = simple.triangleCount * 10 < whole.triangleCount * 9 && fits(simple);
    const int mappings = simple.mappings ? simple.mappings.length() : 0;
    Buffer buffer(START + END + 8 + (isWorthIt ? simple.vertexCount * 8 + simple.triangleCount * 16 + mappings * 18 : 0));
    buffer.p4(one.models->getGroupChecksum(one.id));
    buffer.p1(FORMAT);
    buffer.p1(isWorthIt ? SIMPLE : WHOLE);
    if (isWorthIt) {
        RawModel copy(simple);
        Parts(buffer, true).of(copy);
    }
    buffer.p4(Buffer::crc32(buffer.data, buffer.offset));
    caches_[one.detail]->write(one.id, copyOf(buffer.data, buffer.offset));
    made++;
}

Ref<RawModel> SimpleModels::get(Js5& models, int id, SimpleModel::Detail detail) {
    const Wanted wanted = {models, id, detail};
    const bool hasFiles = dataFile_ != nullptr;
    if (hasFiles) {
        Ref<RawModel> simple;
        const Found found = find(wanted, &simple);
        if (found == SIMPLE) return simple;
        const auto isWanted = [&](const Wanted& one) { return one.id == id && one.detail == wanted.detail; };
        if (found == NONE && std::none_of(wanted_.begin(), wanted_.end(), isWanted)) wanted_.push_back(wanted);
    }
    const Ref<RawModel> whole = RawModel::create(models, id);
    return hasFiles || whole == nullptr || (detail != SimpleModel::FAR_AWAY && !isOn) ? whole : SimpleModel::make(*whole, wanted.detail);
}

Ref<RawModel> SimpleModels::get(Js5& models, int id, bool isFar) { return get(models, id, isFar ? SimpleModel::FAR_AWAY : SimpleModel::CLOSE_BY); }

void SimpleModels::work() {
    if (wanted_.empty()) return;
    const Wanted one = wanted_.front();
    if (maker_ == nullptr) {
        const Ref<RawModel> whole = one.models->isFileReady(one.id, 0) ? RawModel::create(*one.models, one.id) : Ref<RawModel>();
        if (whole != nullptr) maker_ = makeOwned<SimpleModel::Maker>(whole, one.detail);
        else wanted_.pop_front();  // it is asked for again
        return;
    }
    if (!maker_->work(STEP)) return;
    keep(one, maker_->whole(), *maker_->result());
    maker_ = nullptr;
    wanted_.pop_front();
}

bool SimpleModels::has(Js5& models, int id, SimpleModel::Detail detail) { return find({models, id, detail}, nullptr) != NONE; }

bool SimpleModels::make(Js5& models, int id, SimpleModel::Detail detail) {
    const Ref<RawModel> whole = RawModel::create(models, id);
    if (whole == nullptr) return false;
    keep({models, id, detail}, *whole, *SimpleModel::make(*whole, detail));
    return true;
}

} // namespace rt4
