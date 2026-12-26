// What ConfigList.h declares, for the .cpp file of each list.
#include "cache/Js5.h"
#include "config/ConfigList.h"
#include "core/Buffer.h"

namespace rt4 {

template <typename List, typename Type>
Borrowed<Js5> ConfigList<List, Type>::archive;

template <typename List, typename Type>
ObjectCache<Ref<Type>> ConfigList<List, Type>::types(List::CACHE_SIZE);

template <typename List, typename Type>
Ref<Type> ConfigList<List, Type>::get(int id) {
    Ref<Type> type = types.get(id);
    if (type == nullptr) {
        type = List::create(id);
        types.put(type, id);
    }
    return type;
}

template <typename List, typename Type>
void ConfigList<List, Type>::clear() {
    types.clear();
}

template <typename List, typename Type>
void ConfigList<List, Type>::clean() {
    types.clean(MAX_AGE);
}

template <typename List, typename Type>
void ConfigList<List, Type>::removeOld() {
    types.removeOld();
}

template <typename List, typename Type>
Array<int8_t> ConfigList<List, Type>::fetch(int id) {
    if (List::FILE_BITS == 0) return archive->fetchFile(List::GROUP, id);
    return archive->fetchFile((int)((uint32_t)id >> List::FILE_BITS), id & ((1 << List::FILE_BITS) - 1));
}

template <typename List, typename Type>
Ref<Type> ConfigList<List, Type>::create(int id) {
    const Array<int8_t> data = List::fetch(id);
    Ref<Type> type = makeRef<Type>();
    type->id = id;
    if (data != nullptr) {
        Buffer buffer(data);
        type->decode(buffer);
    }
    type->postDecode();
    return type;
}

} // namespace rt4
