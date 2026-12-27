#ifndef RT4_CREATEMANAGER_H
#define RT4_CREATEMANAGER_H

#include <memory>
#include <cstdint>
#include <vector>

#include "core/Text.h"

namespace rt4 {

class Client;

// Asks the server for a new account.
class CreateManager {
    Client& client_;

public:
    explicit CreateManager(Client& client);
    ~CreateManager();

    struct Hidden;
    const std::unique_ptr<Hidden> hidden;  // what only CreateManager.cpp knows

    int step = 0;   // 0: nothing is asked
    int reply = -2;  // of the server; -2: nothing was asked, -3: none yet, -4: no connection, -5: it took too long
    std::vector<Text> suggestedNames;

    void loop();
    // Whether these would do
    void checkName(int64_t name);
    void checkInfo(int year, int country, int day, int month);

    void createAccount(int day, int country, int month, const Text& password, int64_t name, int year);
};

} // namespace rt4

#endif
