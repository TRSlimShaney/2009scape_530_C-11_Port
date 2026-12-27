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

} // namespace

struct Find::Hidden {
    std::vector<Found> found;
    size_t next = 0;
};

namespace {

typedef Find::Hidden Hidden;

// The original's own sort, because it decides which comes first of those with the same name.
void sort(Hidden& my, int left, int right) {
    if (right <= left) return;
    std::swap(my.found[(left + right) / 2], my.found[right]);
    int place = left;
    for (int i = left; i < right; i++) if (my.found[i].name.compare(my.found[right].name) < (i & 1)) std::swap(my.found[i], my.found[place++]);
    std::swap(my.found[place], my.found[right]);
    sort(my, left, place - 1);
    sort(my, place + 1, right);
}

// nameOf(id): the name of one, or a missing text if it can't be found
template <typename NameOf> int find(Hidden& my, const Text& part, int from, int to, size_t most, const NameOf& nameOf) {
    const Text wanted = part.toLowerCase();
    my.found.clear();
    my.next = 0;
    for (int id = from; id < to; id++) {
        const Text name = nameOf(id);
        if (name.isMissing() || name.toLowerCase().indexOf(wanted) == -1) continue;
        if (my.found.size() == most) {
            my.found.clear();
            return -1;
        }
        my.found.push_back(Found{name, id});
    }
    sort(my, 0, (int)my.found.size() - 1);
    return (int)my.found.size();
}

} // namespace

Find::Find(Client& client) : client_(client), hidden(new Hidden()) {}
Find::~Find() = default;

int Find::items(const Text& part, bool isForSale) {
    return find(*hidden, part, 0, client_.objTypes.capacity, 250, [isForSale, this](int id) {
        const Ref<ObjType> type = client_.objTypes.get(id);
        const bool isNormal = type->certtemplate == -1 && type->lentTemplate == -1 && type->dummyItem == 0;
        return isNormal && (!isForSale || type->stockMarket) ? type->name : Text();
    });
}

int Find::phrases(const Text& part, bool isOfSecondList) {
    const int from = isOfSecondList ? 32768 : 0, count = isOfSecondList ? client_.quickChatPhrases.archive2PhraseCount : client_.quickChatPhrases.archive1PhraseCount;
    return find(*hidden, part, from, from + count, 50, [this](int id) {
        const Ref<QuickChatPhraseType> phrase = client_.quickChatPhrases.get(id);
        return phrase->searchable ? phrase->getText() : Text();
    });
}

int Find::next() { Hidden& my = *hidden; return my.next < my.found.size() ? my.found[my.next++].id : -1; }

void Find::restart() { Hidden& my = *hidden; my.next = 0; }

} // namespace rt4
