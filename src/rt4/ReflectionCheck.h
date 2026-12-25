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

class ReflectionCheck : public Node {
public:
    static jvm::Ref<LinkedList> queue;
    int size{};
    jvm::JArray<jvm::Ref<PrivilegedRequest> > methodRequests;
    jvm::JArray<int> fieldValues;
    jvm::JArray<int> errors;
    jvm::JArray<int> types;
    jvm::JArray<jvm::JArray<jvm::JArray<int8_t> > > methodArguments;
    jvm::JArray<jvm::Ref<PrivilegedRequest> > fieldRequests;
    int id{};

    ReflectionCheck();
    virtual ~ReflectionCheck();

    static void loop(jvm::Ref<Packet> out);
    static void push(jvm::Ref<SignLink> signLink, jvm::Ref<Buffer> buf, int id);
    static void clear();
    static jvm::Ref<jext::java_lang_Class> classForName(jvm::String name);

    static void clinit();
};

} // namespace rt4

#endif
