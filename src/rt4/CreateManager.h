#ifndef RT4_CREATEMANAGER_H
#define RT4_CREATEMANAGER_H

#include "jvm/jvm.h"

namespace rt4 {

class JagString;

class CreateManager : public jvm::JObject {
public:
    static int step;
    static int loops;
    static int errors;
    static int reply;
    static jvm::JArray<jvm::Ref<JagString> > suggestedNames;

    CreateManager();
    virtual ~CreateManager();

    static void loop();
    static void checkName(int64_t name);
    static void checkInfo(int year, int country, int day, int month);
    static void createAccount(int day, int country, int month, jvm::Ref<JagString> password, int64_t name, int year);
};

} // namespace rt4

#endif
