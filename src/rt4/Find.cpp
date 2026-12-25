#include "rt4/Find.h"

#include "rt4/JagString.h"
#include "rt4/ObjType.h"
#include "rt4/ObjTypeList.h"
#include "rt4/QuickChatPhraseType.h"
#include "rt4/QuickChatPhraseTypeList.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

JArray<int16_t> Find::results;
int Find::size;
int Find::index;

Find::Find() {
}

Find::~Find() {
}

void Find::findQuickChatPhrases(bool useArchive2, Ref<JagString> query) {
    Ref<JagString> lowerQuery = query->toLowerCase();
    int count = 0;
    JArray<int16_t> matches = JArray<int16_t>(16);
    int startId = useArchive2 ? 32768 : 0;
    int endId = (useArchive2 ? QuickChatPhraseTypeList::archive2PhraseCount : QuickChatPhraseTypeList::archive1PhraseCount) + startId;
    for (int id = startId; id < endId; id++) {
        Ref<QuickChatPhraseType> phrase = QuickChatPhraseTypeList::get(id);
        if (phrase->searchable && phrase->getText()->toLowerCase()->indexOf(lowerQuery) != -1) {
            if (count >= 50) {
                index = -1;
                results = nullptr;
                return;
            }
            if (count >= matches.length()) {
                JArray<int16_t> expanded = JArray<int16_t>(matches.length() * 2);
                for (int i = 0; i < count; i++) {
                    expanded[i] = matches[i];
                }
                matches = expanded;
            }
            matches[count++] = (int16_t)id;
        }
    }
    results = matches;
    index = count;
    size = 0;
    JArray<Ref<JagString>> names = JArray<Ref<JagString>>(index);
    for (int i = 0; i < index; i++) {
        names[i] = QuickChatPhraseTypeList::get((int)matches[i])->getText();
    }
    sortResults(names, results);
}

void Find::search(bool stockMarketOnly, Ref<JagString> query) {
    JArray<int16_t> matches = JArray<int16_t>(16);
    Ref<JagString> lowerQuery = query->toLowerCase();
    int count = 0;
    for (int id = 0; id < ObjTypeList::capacity; id++) {
        Ref<ObjType> objType = ObjTypeList::get(id);
        if ((!stockMarketOnly || objType->stockMarket) && objType->certtemplate == -1 && objType->lentTemplate == -1 && objType->dummyItem == 0 && objType->name->toLowerCase()->indexOf(lowerQuery) != -1) {
            if (count >= 250) {
                results = nullptr;
                index = -1;
                return;
            }
            if (count >= matches.length()) {
                JArray<int16_t> expanded = JArray<int16_t>(matches.length() * 2);
                for (int i = 0; i < count; i++) {
                    expanded[i] = matches[i];
                }
                matches = expanded;
            }
            matches[count++] = (int16_t)id;
        }
    }
    results = matches;
    size = 0;
    index = count;
    JArray<Ref<JagString>> names = JArray<Ref<JagString>>(index);
    for (int i = 0; i < index; i++) {
        names[i] = ObjTypeList::get((int)matches[i])->name;
    }
    sortResults(names, results);
}

void Find::sortResults(JArray<Ref<JagString>> names, JArray<int16_t> ids) {
    quicksort(ids, names.length() - 1, names, 0);
}

void Find::quicksort(JArray<int16_t> ids, int right, JArray<Ref<JagString>> names, int left) {
    if (right <= left) {
        return;
    }
    int storeIdx = left;
    int mid = (left + right) / 2;
    Ref<JagString> pivot = names[mid];
    names[mid] = names[right];
    names[right] = pivot;
    int16_t pivotId = ids[mid];
    ids[mid] = ids[right];
    ids[right] = pivotId;
    for (int i = left; i < right; i++) {
        if ((pivot == nullptr) || (names[i] != nullptr && names[i]->compareTo(pivot) < (i & 0x1))) {
            Ref<JagString> tempName = names[i];
            names[i] = names[storeIdx];
            names[storeIdx] = tempName;
            int16_t tempId = ids[i];
            ids[i] = ids[storeIdx];
            ids[storeIdx++] = tempId;
        }
    }
    names[right] = names[storeIdx];
    names[storeIdx] = pivot;
    ids[right] = ids[storeIdx];
    ids[storeIdx] = pivotId;
    quicksort(ids, storeIdx - 1, names, left);
    quicksort(ids, right, names, storeIdx + 1);
}

} // namespace rt4
