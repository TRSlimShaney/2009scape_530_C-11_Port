// rt4/Js5ResourceProvider.java -> C++11. Hand-ported.
#ifndef RT4_JS5RESOURCEPROVIDER_H
#define RT4_JS5RESOURCEPROVIDER_H

#include "jvm/jvm.h"

namespace rt4 {

class Js5Index;

// client!v
class Js5ResourceProvider : public jvm::JObject {  // Java abstract class
public:
    Js5ResourceProvider();  // client!v.<init> ()V
    virtual ~Js5ResourceProvider();

    virtual jvm::Ref<Js5Index> fetchIndex() = 0;  // client!v.b (I)Lclient!ii;
    virtual void prefetchGroup(jint group) = 0;  // client!v.a (II)V
    virtual jint getPercentageComplete(jint group) = 0;  // client!v.b (II)I
    virtual jvm::JArray<jbyte> fetchGroup(jint group) = 0;  // client!v.c (II)[B
};

} // namespace rt4

#endif
