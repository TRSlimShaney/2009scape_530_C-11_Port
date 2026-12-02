// rt4/Find.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/Find.h"

#include "rt4/JagString.h"
#include "rt4/ObjType.h"
#include "rt4/ObjTypeList.h"
#include "rt4/QuickChatPhraseType.h"
#include "rt4/QuickChatPhraseTypeList.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- Find ------------------------------------------------------------------

jvm::JArray<jshort> Find::results;
jint Find::size;
jint Find::index;

Find::Find() {
}

Find::~Find() {
}

// client!bn.a (BZLclient!na;)V
void Find::findQuickChatPhrases(jboolean useArchive2, jvm::Ref<JagString> query) {
    jvm::Ref<JagString> lowerQuery = query->toLowerCase();
    jint count = 0;
    jvm::JArray<jshort> matches = jvm::JArray<jshort>(16);
    jint startId = useArchive2 ? 32768 : 0;
    jint endId = (useArchive2 ? QuickChatPhraseTypeList::archive2PhraseCount : QuickChatPhraseTypeList::archive1PhraseCount) + startId;
    for (jint id = startId; id < endId; id++) {
        jvm::Ref<QuickChatPhraseType> phrase = QuickChatPhraseTypeList::get(id);
        if (phrase->searchable && phrase->getText()->toLowerCase()->indexOf(lowerQuery) != -1) {
            if (count >= 50) {
                Find::index = -1;
                Find::results = nullptr;
                return;
            }
            if (count >= matches.length()) {
                jvm::JArray<jshort> expanded = jvm::JArray<jshort>(matches.length() * 2);
                for (jint i = 0; i < count; i++) {
                    expanded[i] = matches[i];
                }
                matches = expanded;
            }
            matches[count++] = (jshort)id;
        }
    }
    Find::results = matches;
    Find::index = count;
    Find::size = 0;
    jvm::JArray<jvm::Ref<JagString> > names = jvm::JArray<jvm::Ref<JagString> >(Find::index);
    for (jint i = 0; i < Find::index; i++) {
        names[i] = QuickChatPhraseTypeList::get((jint)matches[i])->getText();
    }
    Find::sortResults(names, Find::results);
}

// client!me.a (ZLclient!na;I)V
void Find::search(jboolean stockMarketOnly, jvm::Ref<JagString> query) {
    jvm::JArray<jshort> matches = jvm::JArray<jshort>(16);
    jvm::Ref<JagString> lowerQuery = query->toLowerCase();
    jint count = 0;
    for (jint id = 0; id < ObjTypeList::capacity; id++) {
        jvm::Ref<ObjType> objType = ObjTypeList::get(id);
        if ((!stockMarketOnly || objType->stockMarket) && objType->certtemplate == -1 && objType->lentTemplate == -1 && objType->dummyItem == 0 && objType->name->toLowerCase()->indexOf(lowerQuery) != -1) {
            if (count >= 250) {
                Find::results = nullptr;
                Find::index = -1;
                return;
            }
            if (count >= matches.length()) {
                jvm::JArray<jshort> expanded = jvm::JArray<jshort>(matches.length() * 2);
                for (jint i = 0; i < count; i++) {
                    expanded[i] = matches[i];
                }
                matches = expanded;
            }
            matches[count++] = (jshort)id;
        }
    }
    Find::results = matches;
    Find::size = 0;
    Find::index = count;
    jvm::JArray<jvm::Ref<JagString> > names = jvm::JArray<jvm::Ref<JagString> >(Find::index);
    for (jint i = 0; i < Find::index; i++) {
        names[i] = ObjTypeList::get((jint)matches[i])->name;
    }
    Find::sortResults(names, Find::results);
}

// client!qg.a ([Lclient!na;[SI)V
void Find::sortResults(jvm::JArray<jvm::Ref<JagString> > names, jvm::JArray<jshort> ids) {
    Find::quicksort(ids, names.length() - 1, names, 0);
}

// client!ed.a ([SI[Lclient!na;II)V
void Find::quicksort(jvm::JArray<jshort> ids, jint right, jvm::JArray<jvm::Ref<JagString> > names, jint left) {
    if (right <= left) {
        return;
    }
    jint storeIdx = left;
    jint mid = (left + right) / 2;
    jvm::Ref<JagString> pivot = names[mid];
    names[mid] = names[right];
    names[right] = pivot;
    jshort pivotId = ids[mid];
    ids[mid] = ids[right];
    ids[right] = pivotId;
    for (jint i = left; i < right; i++) {
        if ((pivot == nullptr) || (names[i] != nullptr && names[i]->compareTo(pivot) < (i & 0x1))) {
            jvm::Ref<JagString> tempName = names[i];
            names[i] = names[storeIdx];
            names[storeIdx] = tempName;
            jshort tempId = ids[i];
            ids[i] = ids[storeIdx];
            ids[storeIdx++] = tempId;
        }
    }
    names[right] = names[storeIdx];
    names[storeIdx] = pivot;
    ids[right] = ids[storeIdx];
    ids[storeIdx] = pivotId;
    Find::quicksort(ids, storeIdx - 1, names, left);
    Find::quicksort(ids, right, names, storeIdx + 1);
}


} // namespace rt4
