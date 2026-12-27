#ifndef RT4_CROWD_H
#define RT4_CROWD_H

#include <memory>

namespace rt4 {

class Client;

// Puts the people and animals into the scene for one frame: of those standing on the same tiles only the last.
class Crowd {
    Client& client_;

public:
    explicit Crowd(Client& client);
    ~Crowd();

    struct Hidden;
    const std::unique_ptr<Hidden> hidden;  // what only Crowd.cpp knows

    void begin();
    void addSelf();
    void addPlayers();             // the others
    void addNpcs(bool withPriority);  // only those that have it, or only those that don't
};

} // namespace rt4

#endif
