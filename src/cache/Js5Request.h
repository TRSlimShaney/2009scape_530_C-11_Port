#ifndef RT4_JS5REQUEST_H
#define RT4_JS5REQUEST_H

#include <atomic>
#include <cstdint>

#include "core/Array.h"


namespace rt4 {

// A group of an archive on its way, from the disk or from the server.
class Js5Request : public Object {
public:
    bool urgent = false;  // the game waits for it; otherwise it is fetched ahead
    bool orphan = false;  // it has come, and nobody has asked for it for a while
    std::atomic<bool> incomplete{true};

    virtual bool isFromDisk() const = 0;
    virtual int getPercentageComplete() const = 0;
    virtual Array<int8_t> getData() const = 0;  // once it is complete; null if there is none
};

} // namespace rt4

#endif
