#ifndef RT4_SEQTYPELIST_H
#define RT4_SEQTYPELIST_H

#include "config/ConfigList.h"
#include "core/Object.h"

namespace rt4 {

struct AnimFrameset;
class SeqType;

class SeqTypeList : public ConfigList<SeqTypeList, SeqType> {
public:
    static void init(Js5& basesJs5, Js5& seqJs5, Js5& animsJs5);
    static Ref<AnimFrameset> getAnimFrameset(int id);
    static void clear();
    static void clean();
    static void removeOld();

private:
    friend class ConfigList;
    static constexpr int FILE_BITS = 7;

    static ObjectCache<Ref<AnimFrameset>> animFramesets;
    static Borrowed<Js5> basesArchive;
    static Borrowed<Js5> animsArchive;
};

extern template class ConfigList<SeqTypeList, SeqType>;

} // namespace rt4

#endif
