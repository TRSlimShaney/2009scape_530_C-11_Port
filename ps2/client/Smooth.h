// Smooth edges for the scene, by the graphics chip alone.
#ifndef RT4_PS2_CLIENT_SMOOTH_H
#define RT4_PS2_CLIENT_SMOOTH_H

#include <cstdint>
#include <vector>

// The chip's own smooth edges (AA1) would need the triangles from the farthest to the nearest, and leave seams in the models. So it
// looks at the picture that is done: where a pixel differs much from those around it, it is mixed with them. What is inside of a
// surface stays as sharp as it is. The depths aren't needed any more by then, and their memory has the pictures in between.
class Smooth {
public:
    void send(int page, int left, int top, int right, int bottom);  // the part of the picture with the scene; through chain::direct

private:
    void make();
    void band(int from, int until);

    int page_ = -1, left_ = 0, top_ = 0, right_ = 0, bottom_ = 0;
    struct Packet {
        int page = -1, left = 0, top = 0, right = 0, bottom = 0;
        std::vector<uint64_t> words;
    };
    Packet packets_[2];  // for each of the two pictures: they stay as long as the view does
    std::vector<uint64_t> words_;
};

#endif
