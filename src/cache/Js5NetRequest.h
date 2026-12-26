#ifndef RT4_JS5NETREQUEST_H
#define RT4_JS5NETREQUEST_H

#include <cstdint>

#include "cache/Js5Request.h"
#include "core/Array.h"
#include "core/Owned.h"

namespace rt4 {

class Buffer;

// A group asked of the server.
class Js5NetRequest : public Js5Request {
public:
    Js5NetRequest(int archive, int group, int trailerLength, bool urgent);

    bool isFromDisk() const override { return false; }
    int getPercentageComplete() const override;
    Array<int8_t> getData() const override;

    const int key;            // the archive in the high half, the group in the low half
    const int trailerLength;  // how much room to leave behind the data
    Owned<Buffer> buffer;       // once the answer has begun
    int blockPosition = 0;    // how much of the current block of 512 has come
};

} // namespace rt4

#endif
