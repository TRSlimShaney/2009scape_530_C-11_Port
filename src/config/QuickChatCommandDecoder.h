#ifndef RT4_QUICKCHATCOMMANDDECODER_H
#define RT4_QUICKCHATCOMMANDDECODER_H

#include <cstdint>

#include "core/Array.h"
#include "core/Text.h"

namespace rt4 {

class QuickChatCommandDecoder : public virtual Object {
public:
    virtual Text decode(int commandId, Array<int> args, int64_t value) = 0;
};

} // namespace rt4

#endif
