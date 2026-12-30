#ifndef RT4_JS5RESOURCEPROVIDER_H
#define RT4_JS5RESOURCEPROVIDER_H

#include <cstdint>

#include "core/Array.h"


namespace rt4 {

class Js5Index;

// Where an archive gets its index and its groups from. Both are null as long as they haven't come.
class Js5ResourceProvider {
public:
    virtual ~Js5ResourceProvider() {}
    virtual Borrowed<Js5Index> fetchIndex() = 0;
    virtual Array<int8_t> fetchGroup(int group) = 0;
    virtual void prefetchGroup(int group) = 0;
    virtual int getPercentageComplete(int group) = 0;
    // Whether fetchGroup can be relied on to have it at once, any number of times: it has been read from the disk, and was sound
    virtual bool isOnDisk(int) const { return false; }
};

} // namespace rt4

#endif
