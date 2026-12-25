#ifndef RT4_CLANMEMBER_H
#define RT4_CLANMEMBER_H

#include "core/Text.h"
#include "jvm/jvm.h"
#include "core/Node.h"

namespace rt4 {

class ClanMember : public Node {
public:
    int8_t rank{};
    Text worldName;
    Text username;
    int world{};

    ClanMember();
    virtual ~ClanMember();
};

} // namespace rt4

#endif
