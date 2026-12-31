#include "graphics/AnimFrameset.h"

#include <algorithm>
#include <map>

#include "core/ErrorLog.h"
#include "core/Errors.h"
#include "cache/Js5.h"
#include "core/Buffer.h"

namespace rt4 {

AnimBase::AnimBase(int id, const Array<int8_t>& bytes) : id(id) {
    Buffer buffer(bytes);
    groups = UniqueArray<Group>(buffer.g1());
    for (Group& group : groups) group.type = buffer.g1();
    for (Group& group : groups) group.movesShadow = buffer.g1() == 1;
    for (Group& group : groups) group.parts = buffer.g2();
    for (Group& group : groups) group.bones = UniqueArray<uint8_t>(buffer.g1());
    for (Group& group : groups) {
        for (uint8_t& bone : group.bones) bone = (uint8_t)buffer.g1();
    }
}

AnimFrame::AnimFrame(const Array<int8_t>& bytes, const Ref<AnimBase>& base) : base(base) {
    Buffer header(bytes), values(bytes);
    header.offset = 2;
    const int count = header.g1();
    values.offset = header.offset + count;
    int origin = -1, usedOrigin = -1;
    moves.reserve((size_t)std::count_if(bytes.begin() + std::min(3, bytes.length()), bytes.begin() + std::min(3 + count, bytes.length()), [](int8_t has) { return has != 0; }));
    for (int i = 0; i < count; i++) {
        const int type = base->groups.at(i).type;
        if (type == transformation::ORIGIN) origin = i;
        const int has = header.g1();
        if (has == 0) continue;
        if (type == transformation::ORIGIN) usedOrigin = i;
        const auto read = [&](int axis) -> int16_t {
            return (int16_t)((has & axis) != 0 ? values.gsmart() : type == transformation::SCALE ? 128 : 0);
        };
        Move move;
        move.group = (int16_t)i;
        move.x = read(1);
        move.y = read(2);
        move.z = read(4);
        move.flags = (int8_t)(has >> 3 & 3);
        move.origin = -1;
        if (type == transformation::ROTATE) {
            for (int16_t* const angle : {&move.x, &move.y, &move.z}) *angle = (int16_t)(((*angle & 0xFF) << 3) + (*angle >> 8 & 7));
        }
        if ((type == transformation::MOVE || type == transformation::ROTATE || type == transformation::SCALE) && origin > usedOrigin) move.origin = (int16_t)(usedOrigin = origin);
        changesAlpha |= type == transformation::ALPHA;
        changesColors |= type == transformation::COLOR;
        moves.push_back(move);
    }
    if (values.offset != bytes.length()) throw Error();
}

Ref<AnimFrame>& RecentFrames::at(int set, int number, bool& isIt) {
    Place& place = places_[(uint32_t)(set * 37 + number) % PLACES];
    isIt = place.set == set && place.number == number && place.frame != nullptr;
    if (!isIt) {
        place.set = set;
        place.number = number;
        place.frame = nullptr;
    }
    return place.frame;
}

namespace {

int baseOf(const Array<int8_t>& frame) { return frame.length() < 2 ? -1 : (frame[0] & 0xFF) << 8 | (frame[1] & 0xFF); }

} // namespace

Ref<AnimFrameset> AnimFrameset::createEmpty(Js5& animsArchive, Js5& basesArchive, int id, Bases* shared, const Ref<RecentFrames>& recent) {
    const Ref<AnimFrameset> set(new AnimFrameset());
    set->id_ = id;
    set->recent_ = recent;
    if (recent != nullptr) set->recentSet_ = recent->newSet();
    set->packed_ = UniqueArray<Packed>(animsArchive.getGroupCapacity(id));
    std::map<int, int> bases;  // where each is in bases_
    for (const int file : animsArchive.getFileIds(id)) {
        const Array<int8_t> bytes = animsArchive.peekFile(id, file);
        const int baseId = baseOf(bytes);
        if (bytes == nullptr || bytes.length() > 65535) return nullptr;
        if (bases.count(baseId) == 0) {
            Ref<AnimBase> base = shared->count(baseId) != 0 ? shared->at(baseId) : Ref<AnimBase>();
            if (base == nullptr) {
                const Array<int8_t> packed = basesArchive.peekFile(baseId, 0);
                if (packed == nullptr) return nullptr;
                base = makeRef<AnimBase>(baseId, packed);
            }
            (*shared)[baseId] = base;
            bases[baseId] = (int)set->bases_.size();
            set->bases_.push_back(base);
        }
        Packed& packed = set->packed_[file];
        packed.start = -1;
        packed.length = (uint16_t)bytes.length();
        packed.base = (uint16_t)bases[baseId];
    }
    return set;
}

void AnimFrameset::keep(Js5& animsArchive, const std::vector<int>& numbers) {
    std::vector<int8_t> all(bytes_.begin(), bytes_.end());
    for (const int number : numbers) {
        if (number < 0 || has(number)) continue;
        Array<int8_t> bytes = animsArchive.peekFile(id_, number);
        if (bytes == nullptr) continue;  // perhaps the next time
        Packed& packed = packed_[number];
        try {
            AnimFrame(bytes, bases_[packed.base]);  // throws if it is damaged
        } catch (const Error& e) {
            reportError(e);
            const int8_t STILL[] = {bytes[0], bytes[1], 0};
            bytes = Array<int8_t>(3);
            std::copy(STILL, STILL + 3, bytes.begin());
        }
        packed.start = (int)all.size();
        packed.length = (uint16_t)bytes.length();
        all.insert(all.end(), bytes.begin(), bytes.end());
    }
    animsArchive.discardUnpacked(id_);  // or the whole set would stay there for a while
    if (all.size() == (size_t)bytes_.length()) return;
    bytes_ = UniqueArray<int8_t>((int)all.size());
    std::copy(all.begin(), all.end(), bytes_.begin());
}

Ref<AnimFrameset> AnimFrameset::create(Js5& animsArchive, Js5& basesArchive, int id, Bases* shared) {
    const UniqueArray<int> files = animsArchive.getFileIds(id);
    bool isReady = true;  // asks for everything
    for (const int file : files) {
        const Array<int8_t> bytes = animsArchive.peekFile(id, file);
        isReady &= bytes != nullptr && basesArchive.peekFile(baseOf(bytes), 0) != nullptr;
    }
    if (!isReady) return nullptr;
    try {
        std::map<int, int> bases;  // where each is in bases_
        const Ref<AnimFrameset> set(new AnimFrameset());
        set->packed_ = UniqueArray<Packed>(animsArchive.getGroupCapacity(id));
        std::vector<int8_t> all;
        for (const int file : files) {
            const Array<int8_t> bytes = animsArchive.fetchFile(id, file);
            const int baseId = baseOf(bytes);
            if (bases.count(baseId) == 0) {
                bases[baseId] = (int)set->bases_.size();
                Ref<AnimBase> made;
                if (shared != nullptr && shared->count(baseId) != 0) made = shared->at(baseId);
                else made = makeRef<AnimBase>(baseId, basesArchive.peekFile(baseId, 0));
                if (shared != nullptr) (*shared)[baseId] = made;
                set->bases_.push_back(made);
            }
            const int base = bases[baseId];
            AnimFrame(bytes, set->bases_[base]);  // throws if it is damaged
            if (bytes.length() > 65535) throw Error();
            Packed& packed = set->packed_[file];
            packed.start = (int)all.size();
            packed.length = (uint16_t)bytes.length();
            packed.base = (uint16_t)base;
            all.insert(all.end(), bytes.begin(), bytes.end());
        }
        set->bytes_ = UniqueArray<int8_t>((int)all.size());
        std::copy(all.begin(), all.end(), set->bytes_.begin());
        return set;
    } catch (const Error& e) {
        reportError(e);
        return nullptr;
    }
}

AnimFrameset::AnimFrameset(const Ref<AnimFrame>& only) : packed_(1) {
    last_.number = 0;
    last_.frame = only;
}

Ref<AnimFrame> AnimFrameset::frame(int number) const {
    const Packed& packed = packed_[number];
    if (last_.number == number) return last_.frame;
    std::swap(last_, before_);
    if (last_.number == number) return last_.frame;
    last_.number = number;
    last_.frame = nullptr;
    if (packed.length == 0 || packed.start < 0) return nullptr;
    bool isKept = false;
    Ref<AnimFrame>* const recent = recent_ == nullptr ? nullptr : &recent_->at(recentSet_, number, isKept);
    if (isKept) return last_.frame = *recent;
    const Array<int8_t> bytes(packed.length);
    std::copy(bytes_.begin() + packed.start, bytes_.begin() + packed.start + packed.length, bytes.begin());
    last_.frame = makeRef<AnimFrame>(bytes, bases_[packed.base]);
    if (recent != nullptr) *recent = last_.frame;
    return last_.frame;
}

} // namespace rt4
