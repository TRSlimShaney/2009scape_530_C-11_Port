#include "config/SeqTypeList.h"

#include "config/ConfigList.inl"
#include "config/SeqType.h"
#include "core/Object.h"
#include "graphics/AnimFrameset.h"

namespace rt4 {

template class ConfigList<SeqTypeList, SeqType>;

ObjectCache<Ref<AnimFrameset>> SeqTypeList::animFramesets(100);
Ref<Js5> SeqTypeList::basesArchive;
Ref<Js5> SeqTypeList::animsArchive;

void SeqTypeList::init(const Ref<Js5>& basesJs5, const Ref<Js5>& seqJs5, const Ref<Js5>& animsJs5) {
    archive = seqJs5;
    basesArchive = basesJs5;
    animsArchive = animsJs5;
}

Ref<AnimFrameset> SeqTypeList::getAnimFrameset(int id) {
    Ref<AnimFrameset> frameset = animFramesets.get(id);
    if (frameset == nullptr) {
        frameset = AnimFrameset::create(animsArchive, basesArchive, id);
        if (frameset != nullptr) animFramesets.put(frameset, id);
    }
    return frameset;
}

void SeqTypeList::clear() {
    ConfigList::clear();
    animFramesets.clear();
}

void SeqTypeList::clean() {
    ConfigList::clean();
    animFramesets.clean(MAX_AGE);
}

void SeqTypeList::removeOld() {
    ConfigList::removeOld();
    animFramesets.removeOld();
}

} // namespace rt4
