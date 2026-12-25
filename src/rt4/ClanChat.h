#ifndef RT4_CLANCHAT_H
#define RT4_CLANCHAT_H

#include "jvm/jvm.h"

namespace rt4 {

class ClanMember;
class JagString;

class ClanChat : public jvm::JObject {
public:
    static int transmitAt;
    static int8_t rank;
    static int8_t minKick;
    static jvm::Ref<JagString> owner;
    static jvm::Ref<JagString> name;
    static int size;
    static jvm::JArray<jvm::Ref<ClanMember> > members;

    ClanChat();
    virtual ~ClanChat();

    static void leave();
    static void join(int64_t encodedUsername);
    static void kick(jvm::Ref<JagString> username);
};

} // namespace rt4

#endif
