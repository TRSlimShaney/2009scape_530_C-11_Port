#ifndef RT4_CREATEMANAGER_H
#define RT4_CREATEMANAGER_H

#include "core/Text.h"
#include "jvm/jvm.h"

namespace rt4 {

class CreateManager {
public:
    static int step;
    static int loops;
    static int errors;
    static int reply;
    static JArray<Text> suggestedNames;

    static void loop();
    static void checkName(int64_t name);
    static void checkInfo(int year, int country, int day, int month);
    static void createAccount(int day, int country, int month, Text password, int64_t name, int year);
};

} // namespace rt4

#endif
