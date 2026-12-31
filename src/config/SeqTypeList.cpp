#include "config/SeqTypeList.h"

#include <vector>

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

Ref<AnimFrameset> SeqTypeList::getAnimFrameset(int frame, const SeqType& seq) {
    const int id = (int)((unsigned)frame >> 16);
    const bool isConsole = ConsoleProfile::isOn();
    Ref<AnimFrameset> frameset = animFramesets.get(id);
    if (frameset == nullptr) {
        for (auto it = bases_.begin(); it != bases_.end();) {
            if (it->second->references() == 1) it = bases_.erase(it);  // no set has it any more
            else ++it;
        }
        if (isConsole && recentFrames_ == nullptr) recentFrames_ = makeRef<RecentFrames>();
        frameset = isConsole ? AnimFrameset::createEmpty(animsArchive, basesArchive, id, &bases_, recentFrames_) : AnimFrameset::create(animsArchive, basesArchive, id);
        if (frameset == nullptr) return nullptr;
        animFramesets.put(frameset, id);
    }
    if (!isConsole || frameset->has(frame & 0xFFFF)) return frameset;
    std::vector<int> numbers(1, frame & 0xFFFF);
    for (const UniqueArray<int>* const frames : {&seq.frames, &seq.frameset}) {
        for (const int one : *frames) {
            if ((int)((unsigned)one >> 16) == id) numbers.push_back(one & 0xFFFF);
        }
    }
    frameset->keep(animsArchive, numbers);
    return frameset->has(frame & 0xFFFF) ? frameset : Ref<AnimFrameset>();  // not loaded yet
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
