#ifndef RT4_PRIVILEGEDREQUEST_H
#define RT4_PRIVILEGEDREQUEST_H

#include "jvm/jvm.h"

namespace rt4 {

class PrivilegedRequest : public jvm::JObject {
public:
    jvm::Ref<jvm::JObject> result;  // volatile in Java
    int type{};
    jvm::Ref<PrivilegedRequest> next;
    jvm::Ref<jvm::JObject> objectArg;
    jvm::String stringArg;  // objectArg when Java passed a String (jvm::String is not an object reference)
    int intArg2{};
    int intArg1{};
    std::atomic<int> status{0};

    PrivilegedRequest();
    virtual ~PrivilegedRequest();

};

} // namespace rt4

#endif
