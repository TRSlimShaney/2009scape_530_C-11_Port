#include "world/Equipment.h"

#include "client/Client.h"
#include <algorithm>
#include <vector>

#include "config/ObjType.h"
#include "config/ObjTypeList.h"

namespace rt4 {


void Equipment::init() {
    std::vector<int> ids;
    for (int id = 0; id < theClient().objTypes.capacity; id++) {
        const Ref<ObjType> type = theClient().objTypes.get(id);
        if (type->man.body[0] >= 0 || type->woman.body[0] >= 0) ids.push_back(id);
    }
    objIds = UniqueArray<int>((int)ids.size());
    std::copy(ids.begin(), ids.end(), objIds.begin());
}

} // namespace rt4
