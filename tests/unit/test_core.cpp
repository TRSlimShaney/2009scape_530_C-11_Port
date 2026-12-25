// The containers and helpers of src/core that no other test looks at closely.
#include <cstdio>
#include <string>

#include "core/IntNode.h"
#include "core/LocalizedText.h"
#include "core/ObjectCache.h"
#include "jvm/jvm.h"

using namespace rt4;

namespace {

int failures = 0;

void expect(bool ok, const std::string& what) {
    std::printf("%s %s\n", ok ? "ok  " : "FAIL", what.c_str());
    if (!ok) failures++;
}

void objectCache() {
    typedef ObjectCache<Ref<IntNode>> Cache;
    auto number = [](int n) { return makeRef<IntNode>(n); };
    auto held = [](Cache& c) {
        std::string s;
        for (int k = 0; k < 10; k++) {
            const Ref<IntNode> n = c.get(k);
            if (n != nullptr) s += std::to_string(n->value);
        }
        return s;
    };
    Cache c(3);
    expect(c.get(1) == nullptr, "an empty cache holds nothing");
    c.put(number(1), 1);
    c.put(number(2), 2);
    c.put(number(3), 3);
    c.get(1);
    c.put(number(4), 4);
    expect(c.get(2) == nullptr && c.get(1) != nullptr && c.get(3) != nullptr && c.get(4) != nullptr, "the one used longest ago makes room");
    c.put(number(7), 3);
    expect(c.get(3)->value == 7 && c.size() == 3, "a second value for a key takes the first one's place");
    c.clean(1);
    c.get(4);
    c.clean(1);
    expect(c.size() == 1, "two rounds without use make an entry old");
    expect(c.get(1) != nullptr && c.size() == 2, "and use makes it new again");
    c.removeOld();
    expect(held(c) == "14", "old entries are dropped on request");
    c.remove(1);
    c.put(Ref<IntNode>(), 5);
    expect(c.get(1) == nullptr && c.get(5) == nullptr && c.size() == 1, "removed and null entries are not there");
    c.clear();
    expect(c.size() == 0 && c.get(4) == nullptr, "cleared");
}

void languages() {
    LocalizedText::setLanguage(1);
    expect(LocalizedText::CANCEL == "Abbrechen" && LocalizedText::CHATCOL2 == "gr\xfcn:" && LocalizedText::STABLE_CHATCOL2 == "green:", "German");
    LocalizedText::setLanguage(2);
    expect(LocalizedText::ATTACK == "Attaquer", "French");
    LocalizedText::setLanguage(0);
    expect(LocalizedText::CANCEL == "Cancel" && LocalizedText::ATTACK == "Attack", "English");
}

} // namespace

int main() {
    objectCache();
    languages();
    std::printf(failures ? "%d FAILED\n" : "PASS\n", failures);
    return failures ? 1 : 0;
}
