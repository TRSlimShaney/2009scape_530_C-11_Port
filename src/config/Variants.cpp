#include "config/Variants.h"

#include "client/Client.h"
#include "config/VarpDomain.h"
#include "core/Buffer.h"

namespace rt4 {

void Variants::decode(Buffer& buffer, bool hasOther) {
    varbit = buffer.g2OrNone();
    varp = buffer.g2OrNone();
    const int other = hasOther ? buffer.g2OrNone() : -1;
    const int count = buffer.g1() + 1;
    ids = UniqueArray<int>(count + 1);
    for (int i = 0; i < count; i++) ids[i] = buffer.g2OrNone();
    ids[count] = other;
}

int Variants::current(Client& client) const {
    const int value = varbit != -1 ? client.varps.getVarbit(varbit) : varp != -1 ? client.varps.activeVarps.at(varp) : -1;
    const int other = ids.length() - 1;
    return ids[value < 0 || value >= other || ids[value] == -1 ? other : value];
}

} // namespace rt4
