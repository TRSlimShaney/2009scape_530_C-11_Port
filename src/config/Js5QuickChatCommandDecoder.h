#ifndef RT4_JS5QUICKCHATCOMMANDDECODER_H
#define RT4_JS5QUICKCHATCOMMANDDECODER_H

#include <cstdint>

#include "core/Array.h"
#include "core/Text.h"
#include "config/QuickChatCommandDecoder.h"

namespace rt4 {

class Js5QuickChatCommandDecoder : public QuickChatCommandDecoder {
public:
    virtual Text decode(int command, Array<int> params, int64_t value) override;
};

} // namespace rt4

#endif
