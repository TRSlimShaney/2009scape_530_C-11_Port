// One entry of the game's configuration: an object, an NPC, a floor, an animation... In the files it is
// a row of fields, each a number that says which field it is, then its value; 0 ends the row.
#ifndef RT4_CONFIG_CONFIGTYPE_H
#define RT4_CONFIG_CONFIGTYPE_H

#include "jvm/jvm.h"

namespace rt4 {

class Buffer;

class ConfigType : public jvm::JObject {
public:
    int id{};

    void decode(Buffer& buffer);

    // Settles what depends on several fields, once they are all read (or there were none).
    virtual void postDecode() {}

protected:
    virtual void decodeField(int field, Buffer& buffer) = 0;
};

} // namespace rt4

#endif
