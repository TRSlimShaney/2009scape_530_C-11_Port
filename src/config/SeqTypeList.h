#ifndef RT4_SEQTYPELIST_H
#define RT4_SEQTYPELIST_H

#include <map>

#include "config/ConfigList.h"
#include "config/GlobalConfig.h"
#include "core/Object.h"

namespace rt4 {

struct AnimBase;
class AnimFrameset;
class SeqType;

class SeqTypeList : public ConfigList<SeqTypeList, SeqType> {
public:
    // SeqType::Tweening
    void setTweening(int tweening);
    int tweening();
    bool applyTweening = GlobalConfig::USE_TWEENING;
    bool neverTween = false;

    void init(Js5& basesJs5, Js5& seqJs5, Js5& animsJs5);
    Ref<AnimFrameset> getAnimFrameset(int id);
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
};

extern template class ConfigList<SeqTypeList, SeqType>;

} // namespace rt4

#endif
