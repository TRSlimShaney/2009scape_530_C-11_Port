#ifndef RT4_SEQTYPELIST_H
#define RT4_SEQTYPELIST_H

#include "jvm/jvm.h"

namespace rt4 {

class AnimFrameset;
class Js5;
class SeqType;
class SoftLruHashTable;

class SeqTypeList : public jvm::JObject {
public:
    static Ref<SoftLruHashTable> types;
    static Ref<SoftLruHashTable> animFramesets;
    static Ref<Js5> archive;
    static Ref<Js5> basesArchive;
    static Ref<Js5> animsArchive;

    SeqTypeList();
    virtual ~SeqTypeList();

    static Ref<SeqType> get(int id);
    static int getGroupId(int id);
    static int getFileId(int id);
    static void init(Ref<Js5> basesJs5, Ref<Js5> seqJs5, Ref<Js5> animsJs5);
    static void clear();
    static void removeSoft();
    static void clean();
    static Ref<AnimFrameset> getAnimFrameset(int id);

    static void clinit();
};

} // namespace rt4

#endif
