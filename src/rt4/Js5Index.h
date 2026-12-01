// rt4/Js5Index.java -> C++11. Hand-ported.
#ifndef RT4_JS5INDEX_H
#define RT4_JS5INDEX_H

#include "jvm/jvm.h"

namespace rt4 {

class IntHashTable;

// client!ii
class Js5Index : public jvm::JObject {  // Java class
public:
    jvm::JArray<jvm::JArray<jint> > fileNameHashes;  // client!ii.b [[I
    jvm::JArray<jint> groupChecksums;  // client!ii.d [I
    jint size{};  // client!ii.f I
    jvm::Ref<IntHashTable> groupNameHashTable;  // client!ii.h Lclient!jg;
    jvm::JArray<jint> groupIds;  // client!ii.m [I
    jvm::JArray<jint> groupCapacities;  // client!ii.n [I
    jvm::JArray<jint> groupNameHashes;  // client!ii.o [I
    jvm::JArray<jint> groupSizes;  // client!ii.p [I
    jvm::JArray<jint> groupVersions;  // client!ii.r [I
    jvm::JArray<jvm::JArray<jint> > fileIds;  // client!ii.s [[I
    jint capacity{};  // client!ii.u I
    jint version{};  // client!ii.v I
    jvm::JArray<jvm::Ref<IntHashTable> > fileNameHashTables;  // client!ii.x [Lclient!jg;
    jint checksum{};  // client!ii.z I

    Js5Index(jvm::JArray<jbyte> data, jint expectedChecksum);  // client!ii.<init> ([BI)V
    virtual ~Js5Index();

    void decode(jvm::JArray<jbyte> data);  // client!ii.a (I[B)V
};

} // namespace rt4

#endif
