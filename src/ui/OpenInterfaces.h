#ifndef RT4_OPENINTERFACES_H
#define RT4_OPENINTERFACES_H

#include <cstdint>
#include <map>
#include <utility>

namespace rt4 {

// An interface that is open in a component of another one
struct OpenInterface {
    int parentId;  // of that component
    int interfaceId;
    int type;  // 0: closing it is up to the user, as for a dialogue or a bank
};

// All of them. Their order is part of how the game behaves: the original had them in a table with 8 places,
// where those in the same place followed each other.
class OpenInterfaces {
public:
    const OpenInterface* get(int parentId) const {  // or null
        const All::const_iterator found = at(parentId);
        return found == all_.end() ? nullptr : &found->second;
    }
    void put(const OpenInterface& opened) { all_.emplace(Place(placeOf(opened.parentId), count_++), opened); }
    void remove(int parentId) {
        const All::const_iterator found = at(parentId);
        if (found != all_.end()) all_.erase(found);
    }
    void clear() { all_.clear(); }

    // The first that isWanted, or null
    template <typename Condition>
    const OpenInterface* find(Condition isWanted) const {
        for (const All::value_type& each : all_) {
            if (isWanted(each.second)) return &each.second;
        }
        return nullptr;
    }
    // Calls use(opened) for each. It may open and close interfaces.
    template <typename Use>
    void each(Use use) const {
        for (All::const_iterator at = all_.begin(); at != all_.end();) {
            const Place place = at->first;
            const OpenInterface opened = at->second;
            use(opened);
            at = all_.upper_bound(place);
        }
    }

private:
    typedef std::pair<int, int64_t> Place;  // then by when it was opened
    typedef std::map<Place, OpenInterface> All;

    static int placeOf(int parentId) { return parentId & 7; }
    All::const_iterator at(int parentId) const {
        const int place = placeOf(parentId);
        for (All::const_iterator at = all_.lower_bound(Place(place, 0)); at != all_.end() && at->first.first == place; ++at) {
            if (at->second.parentId == parentId) return at;
        }
        return all_.end();
    }

    All all_;
    int64_t count_ = 0;
};

} // namespace rt4

#endif
