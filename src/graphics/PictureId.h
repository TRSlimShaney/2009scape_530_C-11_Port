// Not in the original: tells the pictures apart that are copied to a graphics chip. A copy of a picture is another one.
#ifndef RT4_PICTUREID_H
#define RT4_PICTUREID_H

#include <cstdint>

namespace rt4 {

class PictureId {
public:
    PictureId() {}
    PictureId(const PictureId&) {}
    PictureId& operator=(const PictureId&) { changed(); return *this; }

    uint32_t get() const {
        if (id_ == 0) id_ = ++last_;
        return id_;
    }
    void changed() { id_ = 0; }  // its pixels are others now

private:
    mutable uint32_t id_ = 0;
    static uint32_t last_;
};

} // namespace rt4

#endif
