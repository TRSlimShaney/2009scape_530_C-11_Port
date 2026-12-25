#ifndef RT4_CLANMEMBER_H
#define RT4_CLANMEMBER_H

#include "jvm/jvm.h"
#include "rt4/Node.h"

namespace rt4 {

class JagString;

class ClanMember : public Node {
public:
    int8_t rank{};
    jvm::Ref<JagString> worldName;
    jvm::Ref<JagString> username;
    int world{};

    ClanMember();
    virtual ~ClanMember();

};

} // namespace rt4

#endif
