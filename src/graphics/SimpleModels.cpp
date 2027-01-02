#include "graphics/SimpleModels.h"

#include <algorithm>

#include "cache/Js5.h"
#include "cache/MediaFiles.h"
#include "graphics/RawModel.h"
#include "graphics/SimpleModel.h"

namespace rt4 {

namespace {

int kindOf(SimpleModel::Detail detail) {
    if (detail == SimpleModel::DECORATION) return MediaFiles::DECORATION_MODEL;
    return detail == SimpleModel::CLOSE_BY ? MediaFiles::NEAR_MODEL : detail == SimpleModel::FAR_AWAY ? MediaFiles::FAR_MODEL : MediaFiles::SCENERY_MODEL;
}

} // namespace

SimpleModels::SimpleModels() = default;
SimpleModels::~SimpleModels() = default;

SimpleModels::Found SimpleModels::find(const Wanted& one, Ref<RawModel>* simple) {
    MediaFiles& media = *one.models->media();
    const int kind = kindOf(one.detail), source = one.models->getGroupChecksum(one.id);
    if (simple == nullptr) return media.has(kind, one.id, source) ? SIMPLE : NONE;
    const Array<int8_t> bytes = media.read(kind, one.id, source);
    if (bytes == nullptr) return NONE;
    if (bytes.length() == 0) return WHOLE;
    MediaBytes from(bytes);
    *simple = makeRef<RawModel>(from);
    return SIMPLE;
}

void SimpleModels::keep(const Wanted& one, const RawModel& whole, const RawModel& simple) {
    MediaBytes out;
    if (simple.triangleCount * 10 < whole.triangleCount * 9 && simple.canBeKept()) RawModel(simple).exchange(out);
    one.models->media()->write(kindOf(one.detail), one.id, one.models->getGroupChecksum(one.id), out.bytes.data(), (int)out.bytes.size());
}

Ref<RawModel> SimpleModels::get(Js5& models, int id, SimpleModel::Detail detail) {
    const Wanted wanted = {models, id, detail};
    const bool hasFiles = models.media() != nullptr;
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
