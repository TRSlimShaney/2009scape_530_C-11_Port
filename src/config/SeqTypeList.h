#ifndef RT4_SEQTYPELIST_H
#define RT4_SEQTYPELIST_H

#include <map>

#include "config/ConfigList.h"
#include "config/GlobalConfig.h"
#include "core/Object.h"
#include "graphics/AnimFrameset.h"

namespace rt4 {

struct AnimBase;
class RecentFrames;
class SeqType;

class SeqTypeList : public ConfigList<SeqTypeList, SeqType> {
public:
    // SeqType::Tweening
    void setTweening(int tweening);
    int tweening();
    bool applyTweening = GlobalConfig::USE_TWEENING;
    bool neverTween = false;

    void init(Js5& basesJs5, Js5& seqJs5, Js5& animsJs5);
    // The set of a frame, whose number has that of its set in the upper half. Not in the original: on a console it has only
    // the frames of the sequences it was asked for with.
    Ref<AnimFrameset> getAnimFrameset(int frame, const SeqType& seq);
    void clear();
    void clean();
    void removeOld();
    void removeUnused();  // the framesets; see ObjectCache

private:
    friend class ConfigList;
    static constexpr int FILE_BITS = 7;

    ObjectCache<Ref<AnimFrameset>> animFramesets{100};
    Borrowed<Js5> basesArchive;
    Borrowed<Js5> animsArchive;
    std::map<int, Ref<AnimBase>> bases_;  // of the framesets, on a console
    Ref<RecentFrames> recentFrames_;      // for the same
};

extern template class ConfigList<SeqTypeList, SeqType>;

} // namespace rt4

#endif
