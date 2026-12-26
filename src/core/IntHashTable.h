#ifndef RT4_INTHASHTABLE_H
#define RT4_INTHASHTABLE_H

#include <unordered_map>

#include "core/UniqueArray.h"

namespace rt4 {

// Where a number is in an array: the first place, if it's there more than once.
class IntHashTable : public Object {
public:
    explicit IntHashTable(ArrayView<const int> numbers) {
        for (int i = 0; i < numbers.length(); i++) places_.insert(std::make_pair(numbers[i], i));
    }
    int get(int number) const {  // -1 when it isn't there
        const auto place = places_.find(number);
        return place == places_.end() ? -1 : place->second;
    }

private:
    std::unordered_map<int, int> places_;
};

} // namespace rt4

#endif
