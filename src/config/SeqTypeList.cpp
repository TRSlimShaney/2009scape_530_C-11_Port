#include "config/SeqTypeList.h"

#include "config/ConfigList.inl"
#include "config/ConsoleProfile.h"
#include "config/SeqType.h"
#include "core/Object.h"
#include "graphics/AnimFrameset.h"

namespace rt4 {

template class ConfigList<SeqTypeList, SeqType>;


void SeqTypeList::init(Js5& basesJs5, Js5& seqJs5, Js5& animsJs5) {
    archive = seqJs5;
    basesArchive = basesJs5;
    animsArchive = animsJs5;
}

Ref<AnimFrameset> SeqTypeList::getAnimFrameset(int id) {
    Ref<AnimFrameset> frameset = animFramesets.get(id);
    if (frameset == nullptr) {
        for (auto it = bases_.begin(); it != bases_.end();) {
            if (it->second->references() == 1) it = bases_.erase(it);  // no set has it any more
            else ++it;
        }
        frameset = AnimFrameset::create(animsArchive, basesArchive, id, ConsoleProfile::isOn() ? &bases_ : nullptr);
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

void SeqTypeList::removeUnused() { animFramesets.removeUnused(); }

void SeqTypeList::removeOld() {
    ConfigList::removeOld();
    animFramesets.removeOld();
}

void SeqTypeList::setTweening(int tweening) {
    applyTweening = tweening == SeqType::ALL;
    neverTween = tweening == SeqType::OFF;
}

int SeqTypeList::tweening() { return applyTweening ? SeqType::ALL : neverTween ? SeqType::OFF : SeqType::GAME; }

} // namespace rt4
