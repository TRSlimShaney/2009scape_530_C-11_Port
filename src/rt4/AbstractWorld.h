#ifndef RT4_ABSTRACTWORLD_H
#define RT4_ABSTRACTWORLD_H

#include "jvm/jvm.h"

namespace rt4 {

class AbstractWorld : public jvm::JObject {  // Java abstract class
public:
    int country{};
    int players{};
    int flags{};

    AbstractWorld();
    virtual ~AbstractWorld();

    bool isMembers();
    bool isPvp();
    bool isLootShare();
    bool isQuickChat();
};

} // namespace rt4

#endif
