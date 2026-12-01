// rt4/Js5.java -> C++11. Hand-ported.
#ifndef RT4_JS5_H
#define RT4_JS5_H

#include "jvm/jvm.h"

namespace rt4 {

class JagString;
class Js5Index;
class Js5ResourceProvider;

// client!ve
class Js5 : public jvm::JObject {  // Java class
public:
    static constexpr jboolean RAISE_EXCEPTIONS = false;  // client!sh.k Z
    jvm::JArray<jvm::JArray<jvm::Ref<jvm::JObject> > > unpacked;  // client!ve.A [[Ljava/lang/Object;
    jvm::JArray<jvm::Ref<jvm::JObject> > packed;  // client!ve.M [Ljava/lang/Object;
    jvm::Ref<Js5Index> index;  // client!ve.o Lclient!ii;
    jvm::Ref<Js5ResourceProvider> provider;  // client!ve.i Lclient!v;
    jboolean discardPacked{};  // client!ve.c Z
    jboolean discardUnpacked_{};  // client!ve.g Z

    Js5(jvm::Ref<Js5ResourceProvider> provider, jboolean discardPacked, jboolean discardUnpacked);  // client!ve.<init> (Lclient!v;ZZ)V
    virtual ~Js5();

    jboolean fetchAll();  // client!ve.a (B)Z
    jint getPercentageComplete(jint group);  // client!ve.a (II)I
    void discardNames(jboolean groups);  // client!ve.a (IZZ)V
    jint getPercentageComplete(jvm::Ref<JagString> group);  // client!ve.a (ILclient!na;)I
    jboolean isGroupReady(jint group);  // client!ve.b (II)Z
    jint getChecksum();  // client!ve.b (B)I
    jint getGroupId(jvm::Ref<JagString> group);  // client!ve.a (Lclient!na;B)I
    jint capacity();  // client!ve.b (I)I
    jboolean isIndexReady();  // client!ve.c (I)Z
    jvm::JArray<jbyte> fetchFile(jvm::Ref<JagString> file, jvm::Ref<JagString> group);  // client!ve.a (ILclient!na;Lclient!na;)[B
    void prefetchGroup(jvm::Ref<JagString> group);  // client!ve.b (ILclient!na;)V
    jboolean isFileReady(jvm::Ref<JagString> file, jvm::Ref<JagString> group);  // client!ve.a (Lclient!na;BLclient!na;)Z
    jvm::JArray<jbyte> fetchFile(jint group, jvm::JArray<jint> key, jint file);  // client!ve.a (I[III)[B
    jboolean isGroupReady(jvm::Ref<JagString> group);  // client!ve.a (BLclient!na;)Z
    void discardUnpacked(jint group);  // client!ve.c (II)V
    jboolean isFileReady(jint file, jint group);  // client!ve.a (BII)Z
    jboolean isGroupValid(jint group);  // client!ve.a (ZI)Z
    void prefetchGroup(jint group);  // client!ve.d (II)V
    jboolean unpackGroup(jint group, jvm::JArray<jint> key);  // client!ve.a (IZ[I)Z
    jvm::JArray<jbyte> fetchFile(jint group, jint file);  // client!ve.a (IBI)[B
    void fetchGroup(jint group);  // client!ve.b (ZI)V
    jboolean isGroupNameValid(jvm::Ref<JagString> group);  // client!ve.a (Lclient!na;I)Z
    jint getPercentageComplete();  // client!ve.c (B)I
    void discardUnpacked();  // client!ve.d (B)V
    jvm::JArray<jbyte> fetchFile(jint id);  // client!ve.e (II)[B
    jboolean isFileValid(jint group, jint file);  // client!ve.a (III)Z
    jvm::JArray<jbyte> fetchFileNoDiscard(jint file, jint group);  // client!ve.b (III)[B
    jvm::JArray<jint> getFileIds(jint group);  // client!ve.a (BI)[I
    jint getGroupCapacity(jint group);  // client!ve.a (IB)I
    jboolean isFileReady(jint id);  // client!ve.f (II)Z
};

} // namespace rt4

#endif
