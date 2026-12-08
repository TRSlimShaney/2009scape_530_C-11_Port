// rt4/ReflectionCheck.java -> C++11. Hand-ported.
#ifndef RT4_REFLECTIONCHECK_H
#define RT4_REFLECTIONCHECK_H

#include "jvm/jvm.h"
#include "rt4/gen/JavaExternals.h"
#include "rt4/Node.h"

namespace rt4 {

class Buffer;
class LinkedList;
class Packet;
class PrivilegedRequest;
class SignLink;

// client!ed
class ReflectionCheck : public Node {  // Java class
public:
    static jvm::Ref<LinkedList> queue;  // client!qi.u Lclient!ih;
    jint size{};  // client!ed.p I
    jvm::JArray<jvm::Ref<PrivilegedRequest> > methodRequests;  // client!ed.u [Lsignlink!im;
    jvm::JArray<jint> fieldValues;  // client!ed.v [I
    jvm::JArray<jint> errors;  // client!ed.w [I
    jvm::JArray<jint> types;  // client!ed.y [I
    jvm::JArray<jvm::JArray<jvm::JArray<jbyte> > > methodArguments;  // client!ed.B [[[B
    jvm::JArray<jvm::Ref<PrivilegedRequest> > fieldRequests;  // client!ed.C [Lsignlink!im;
    jint id{};  // client!ed.F I

    ReflectionCheck();
    virtual ~ReflectionCheck();

    static void loop(jvm::Ref<Packet> out);  // client!t.a (Lclient!i;II)V
    static void push(jvm::Ref<SignLink> signLink, jvm::Ref<Buffer> buf, jint id);  // client!qg.a (Lsignlink!ll;Lclient!wa;IB)V
    static void clear();  // client!j.c (I)V
    static jvm::Ref<jext::java_lang_Class> classForName(jvm::String name);  // client!ag.a (ILjava/lang/String;)Ljava/lang/Class;

    static void clinit();
};

} // namespace rt4

#endif
