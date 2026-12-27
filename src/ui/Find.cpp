#include "ui/Find.h"

#include "client/Client.h"
#include <algorithm>
#include <utility>
#include <vector>

#include "config/ObjType.h"
#include "config/ObjTypeList.h"
#include "config/QuickChatPhraseType.h"
#include "config/QuickChatPhraseTypeList.h"
#include "core/Object.h"

namespace rt4 {

namespace {

struct Found {
    Text name;
    int id;
};
std::vector<Found> s_found;
size_t s_next = 0;

// The original's own sort, because it decides which comes first of those with the same name.
void sort(int left, int right) {
    if (right <= left) return;
    std::swap(s_found[(left + right) / 2], s_found[right]);
    int place = left;
    for (int i = left; i < right; i++) if (s_found[i].name.compare(s_found[right].name) < (i & 1)) std::swap(s_found[i], s_found[place++]);
    std::swap(s_found[place], s_found[right]);
    sort(left, place - 1);
    sort(place + 1, right);
}

// nameOf(id): the name of one, or a missing text if it can't be found
template <typename NameOf> int find(const Text& part, int from, int to, size_t most, const NameOf& nameOf) {
    const Text wanted = part.toLowerCase();
    s_found.clear();
    s_next = 0;
    for (int id = from; id < to; id++) {
        const Text name = nameOf(id);
        if (name.isMissing() || name.toLowerCase().indexOf(wanted) == -1) continue;
        if (s_found.size() == most) {
            s_found.clear();
            return -1;
        }
        s_found.push_back(Found{name, id});
    }
    sort(0, (int)s_found.size() - 1);
    return (int)s_found.size();
}

} // namespace

int Find::items(const Text& part, bool isForSale) {
    return find(part, 0, theClient().objTypes.capacity, 250, [isForSale](int id) {
        const Ref<ObjType> type = theClient().objTypes.get(id);
        const bool isNormal = type->certtemplate == -1 && type->lentTemplate == -1 && type->dummyItem == 0;
        return isNormal && (!isForSale || type->stockMarket) ? type->name : Text();
    });
}

int Find::phrases(const Text& part, bool isOfSecondList) {
    const int from = isOfSecondList ? 32768 : 0, count = isOfSecondList ? theClient().quickChatPhrases.archive2PhraseCount : theClient().quickChatPhrases.archive1PhraseCount;
    return find(part, from, from + count, 50, [](int id) {
        const Ref<QuickChatPhraseType> phrase = theClient().quickChatPhrases.get(id);
        return phrase->searchable ? phrase->getText() : Text();
    });
}

int Find::next() { return s_next < s_found.size() ? s_found[s_next++].id : -1; }

void Find::restart() { s_next = 0; }

} // namespace rt4
