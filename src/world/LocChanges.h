#ifndef RT4_LOCCHANGES_H
#define RT4_LOCCHANGES_H

#include <memory>
#include <vector>

namespace rt4 {

class Client;

// Objects of the map ("locs") that the server changes, some only for a while. They are changed again when
// the map is loaded anew.
class LocChanges {
    Client& client_;

public:
    explicit LocChanges(Client& client);
    ~LocChanges();

    struct Hidden;
    const std::unique_ptr<Hidden> hidden;  // what only LocChanges.cpp knows

    struct Look {
        int id;  // -1 for nothing
        int shape, angle;
        bool operator==(const Look& other) const { return id == other.id && (id == -1 || (shape == other.shape && angle == other.angle)); }
    };
    struct Change {
        int level, layer, x, y;
        Look from, to;
        int start;  // in this many cycles, or -1 once it's done
        int end;    // in this many cycles it is as before; -1 for never

        void findOriginal(Client& client);
    };
    // An object that goes along with an NPC (from 1) or a player (from -1 down)
    struct Attachment {
        int entity;
        int id, shape, angle;
        int x, y;
        int start, end;              // in cycles
        int fromX, fromY, toX, toY;  // the tiles it takes up then, from x and y
    };

    std::vector<Change> all;

    void set(int level, int layer, int x, int y, const Look& look, int start = 0, int end = -1);
    void attach(const Attachment& attachment);
    void update();
    void undo(int level, int x, int y, int size);  // from the next update on
    void shift(int x, int y);                      // when the map begins somewhere else
    void redo();                                   // after the map is loaded
    void clear();
};

} // namespace rt4

#endif
