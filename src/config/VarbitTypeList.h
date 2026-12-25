#ifndef RT4_VARBITTYPELIST_H
#define RT4_VARBITTYPELIST_H

#include "jvm/jvm.h"
#include "core/ObjectCache.h"

namespace rt4 {

class Js5;
class VarbitType;

class VarbitTypeList {
public:
    static ObjectCache<Ref<VarbitType>> types;
    static Ref<Js5> archive;

    static void init(Ref<Js5> varbitArchive);
    static Ref<VarbitType> get(int id);
    static void clean();
    static void removeOld();
    static void clear();
    static int getFileId(int id);
    static int getGroupId(int id);
};

} // namespace rt4

#endif
