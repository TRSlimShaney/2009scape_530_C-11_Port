#include "world/Equipment.h"

#include <algorithm>
#include <vector>

#include "config/ObjType.h"
#include "config/ObjTypeList.h"

namespace rt4 {

Array<int> Equipment::objIds;

void Equipment::init() {
    std::vector<int> ids;
    for (int id = 0; id < ObjTypeList::capacity; id++) {
        const Ref<ObjType> type = ObjTypeList::get(id);
        if (type->manwear >= 0 || type->womanwear >= 0) ids.push_back(id);
    }
    objIds = Array<int>((int)ids.size());
    std::copy(ids.begin(), ids.end(), objIds.begin());
}

} // namespace rt4
