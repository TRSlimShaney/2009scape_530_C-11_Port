// One entry of the game's configuration: an object, an NPC, a floor, an animation... In the files it is
// a row of fields, each a number that says which field it is, then its value; 0 ends the row.
#ifndef RT4_CONFIG_CONFIGTYPE_H
#define RT4_CONFIG_CONFIGTYPE_H

#include "core/Object.h"
#include "core/Text.h"


namespace rt4 {

class Buffer;

class ConfigType : public Object {
public:
    int id{};

    void decode(Buffer& buffer);

    // Settles what depends on several fields, once they are all read (or there were none).
    virtual void postDecode() {}

protected:
    virtual void decodeField(int field, Buffer& buffer) = 0;

    static Text readOp(Buffer& buffer);  // what can be done with a thing; missing when it is marked as hidden
};

} // namespace rt4

#endif
