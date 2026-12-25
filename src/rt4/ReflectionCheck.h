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
    static Ref<LinkedList> queue;
    int size{};
    JArray<Ref<PrivilegedRequest>> methodRequests;
    JArray<int> fieldValues;
    JArray<int> errors;
    JArray<int> types;
    JArray<JArray<JArray<int8_t>>> methodArguments;
    JArray<Ref<PrivilegedRequest>> fieldRequests;
    int id{};

    ReflectionCheck();
    virtual ~ReflectionCheck();

    static void loop(Ref<Packet> out);
    static void push(Ref<SignLink> signLink, Ref<Buffer> buf, int id);
    static void clear();
    static Ref<jext::java_lang_Class> classForName(jvm::String name);

    static void clinit();
};

} // namespace rt4

#endif
