#ifndef RT4_CROWD_H
#define RT4_CROWD_H

namespace rt4 {

// Puts the people and animals into the scene for one frame: of those standing on the same tiles only the last.
class Crowd {
public:
    static void begin();
    static void addSelf();
    static void addPlayers();             // the others
    static void addNpcs(bool withPriority);  // only those that have it, or only those that don't
};

} // namespace rt4

#endif
