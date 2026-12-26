#ifndef RT4_CREATEMANAGER_H
#define RT4_CREATEMANAGER_H

#include <cstdint>
#include <vector>

#include "core/Text.h"

namespace rt4 {

// Asks the server for a new account.
class CreateManager {
public:
    static int step;   // 0: nothing is asked
    static int reply;  // of the server; -2: nothing was asked, -3: none yet, -4: no connection, -5: it took too long
    static std::vector<Text> suggestedNames;

    static void loop();
    // Whether these would do
    static void checkName(int64_t name);
    static void checkInfo(int year, int country, int day, int month);

    static void createAccount(int day, int country, int month, const Text& password, int64_t name, int year);
};

} // namespace rt4

#endif
