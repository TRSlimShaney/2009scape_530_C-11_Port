// rt4/PrivilegedRequest.java -> C++11. Hand-ported.
#ifndef RT4_PRIVILEGEDREQUEST_H
#define RT4_PRIVILEGEDREQUEST_H

#include "jvm/jvm.h"

namespace rt4 {

// signlink!im
class PrivilegedRequest : public jvm::JObject {  // Java class
public:
    jvm::Ref<jvm::JObject> result;  // signlink!im.e Ljava/lang/Object;; volatile in Java
    jint type{};  // signlink!im.f I
    jvm::Ref<PrivilegedRequest> next;  // signlink!im.b Lsignlink!im;
    jvm::Ref<jvm::JObject> objectArg;  // signlink!im.c Ljava/lang/Object;
    jvm::String stringArg;  // objectArg when Java passed a String (jvm::String is not an object reference)
    jvm::String stringResult;  // error text of an openUrl request (Java dropped it)
    jint intArg2{};  // signlink!im.a I
    jint intArg1{};  // signlink!im.g I
    std::atomic<jint> status{0};  // signlink!im.d I

    PrivilegedRequest();
    virtual ~PrivilegedRequest();

};

} // namespace rt4

#endif
