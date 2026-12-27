#ifndef RT4_BASTYPE_H
#define RT4_BASTYPE_H

#include "config/ConfigType.h"
#include "core/UniqueArray.h"

namespace rt4 {

class Buffer;
class RawModel;

// How a person or an animal stands, walks and turns
class BasType : public ConfigType {
public:

    // Animations for the ways to go, from the way it looks
    struct Gait {
        int ahead = -1, back = -1, left = -1, right = -1;
        bool has(int seq) const { return seq == ahead || seq == back || seq == left || seq == right; }
        // The one for the same way as in the other gait
        int like(const Gait& other, int seq) const {
            if (seq == other.back && back != -1) return back;
            if (seq == other.left && left != -1) return left;
            if (seq == other.right && right != -1) return right;
            return ahead;
        }
    };
    int idle = -1;
    Gait walk, run, crawl;
    int turnLeft = -1, turnRight = -1;  // while it stands
    int acceleration = -1;              // -1: its speed changes at once

    struct Turning {
        int acceleration = 0, maxSpeed = 0;
        int angle = 0;  // how far it leans over; not for yaw
    };
    Turning yaw, roll, pitch;
    int groundWidth = 0, groundLength = 0;  // it leans with the ground below this

    // Where a part of the body is put
    struct Part {
        bool isPlaced = false;
        int x = 0, y = 0, z = 0;
        int angleX = 0, angleY = 0, angleZ = 0;

        void place(RawModel& model) const;
        UniqueArray<int> matrix() const;  // for Model::applyMaskedAnimation; missing if it isn't placed
    };
    static const int PARTS = 12;
    Part parts[PARTS];
    static int partIndex(int index);  // from a file or the server; throws if there is no such part
    bool placesParts() const;  // any of them

protected:
    void decodeField(int field, Buffer& buffer) override;
};

} // namespace rt4

#endif
