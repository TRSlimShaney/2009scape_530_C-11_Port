// The containers and helpers of src/core that no other test looks at closely.
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

#include "config/GlobalConfig.h"
#include "core/Arithmetic.h"
#include "core/LocalizedText.h"
#include "core/Object.h"
#include "core/ObjectCache.h"
#include "core/RsaKey.h"
#include "ui/OpenInterfaces.h"
#include "../support/PoseCheck.h"
#include "../support/VertexCheck.h"

using namespace rt4;

namespace {

int failures = 0;

void expect(bool ok, const std::string& what) {
    std::printf("%s %s\n", ok ? "ok  " : "FAIL", what.c_str());
    if (!ok) failures++;
}

struct IntNode : Object {
    explicit IntNode(int value) : value(value) {}
    int value;
};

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
    // The one used last is found without a search, and counts as used all the same.
    c.put(number(1), 1);
    c.put(number(2), 2);
    c.removeUnused();
    for (int round = 0; round < 3; round++) {
        expect(c.get(2) != nullptr && c.get(2)->value == 2, "the same one again");
        c.clean(1);
    }
    expect(c.size() == 1, "it stays new");
    c.removeUnused();
    expect(c.get(1) == nullptr && c.get(2) != nullptr, "and is kept as used");
}

// Numbers that wrap around, on their own and with ints on either side
void wrapping() {
    const Wrapping most = INT32_MAX, least = INT32_MIN;
    expect(most + 1 == least && 1 + most == least && least - 1 == most && -least == least, "adding wraps");
    expect(Wrapping(65536) * 65536 == 0 && 65537 * Wrapping(65537) == 131073 && most * most == 1, "multiplying wraps");
    expect((most << 1) == -2 && (least >> 31) == -1 && 5 - Wrapping(7) == -2, "shifts keep the sign");
    Wrapping sum = INT32_MAX;
    sum += 2;
    sum -= 3;
    sum *= 2;
    expect(sum == -4, "in place");
}

void roots() {
    bool isRight = wholeRoot(-5) == 0 && wholeRootUp(-5) == 0;
    const auto check = [&](int64_t value) {
        if (value < 0 || value > 2147483647) return;
        const double root = std::sqrt((double)value);
        isRight &= wholeRoot((int)value) == (int)root && wholeRootUp((int)value) == (int)(root + 0.99);
    };
    for (int64_t root = 0; root <= 46341; root++) {
        for (int beside = -2; beside <= 2; beside++) {
            check(root * root + beside);
            check(root * root + root / 50 + beside);  // where 0.99 more makes the next one of it
        }
    }
    for (int64_t value = 0; value <= 2147483647; value += 9973) check(value);
    expect(isRight, "whole roots");
}

void languages() {
    LocalizedText::setLanguage(1);
    expect(LocalizedText::of(Phrase::CANCEL) == "Abbrechen" && LocalizedText::of(Phrase::CHATCOL2) == "gr\xfcn:" && LocalizedText::of(Phrase::STABLE_CHATCOL2) == "green:", "German");
    LocalizedText::setLanguage(2);
    expect(LocalizedText::of(Phrase::ATTACK) == "Attaquer", "French");
    LocalizedText::setLanguage(0);
    expect(LocalizedText::of(Phrase::CANCEL) == "Cancel" && LocalizedText::of(Phrase::ATTACK) == "Attack", "English");
}

} // namespace

// Against numbers worked out in Python: pow(message, 65537, modulus).
void encryption() {
    const auto hex = [](const std::vector<uint8_t>& bytes) {
        std::string text;
        for (const uint8_t byte : bytes) {
            text += "0123456789abcdef"[byte >> 4];
            text += "0123456789abcdef"[byte & 15];
        }
        return text;
    };
    std::vector<uint8_t> message(40);
    for (int i = 0; i < 40; i++) message[i] = (uint8_t)i;
    message[0] = 10;
    expect(hex(GlobalConfig::rsaKey().encrypt(message)) == "772ae62da01ad045f395042c638c3086f546e8268774356b04f3690356f985067d36bb039b0f0beb57759fe83719cb4ab4a2cdebee2955a3497dccc9fac9541fbb5f96c4c1fe5fd999b203f02dc0efb9e8e63ca76a9bbff19a1d2b7a06290eecacfa8c5d2fc3ac715bd0922071484866a5ba20bc7643dd481a3d8f0d9f662674", "encrypting a message");
    message.assign(101, 0xFF);
    message[0] = 10;
    expect(hex(GlobalConfig::rsaKey().encrypt(message)) == "46048214007a9f18b0899e198769a1b982a0133ef199926cc35c60310a8dceec2c3925ad1d39be9fdfe8d9c69947aa7e17f9815bf985ac34c00107219a09aa99d918680d18c9f74898f33a2c7238552fb4626381539603866d2dd179dafe1f319738229da5623b2a565834dc741db85d901226f9459b8bbfd232d5742f1fc737", "encrypting a long message");
    expect(hex(RsaKey("3233", 17).encrypt({0, 65})) == "0ae6", "a small key");
    expect(hex(RsaKey("251", 1).encrypt({200})) == "00c8", "a zero before a set first bit");
}

// A server could otherwise make the client draw without end.
void interfacesInsideThemselves() {
    OpenInterfaces all;
    const auto isRefused = [&](int parent, int id) {
        try { all.put(OpenInterface{parent << 16 | 3, id, 0}); } catch (const ArgumentError&) { return true; }
        return false;
    };
    expect(!isRefused(1, 2) && !isRefused(2, 3) && !isRefused(4, 3), "interfaces in each other");
    expect(isRefused(5, 5) && isRefused(2, 1) && isRefused(3, 1), "an interface inside itself");
    all.remove(1 << 16 | 3);
    expect(!isRefused(3, 1), "an interface that no longer has the other one");
}

// A console moves each vertex once instead of for every change: the same but for what is rounded.
void animatingByParts() {
    const PoseCheck check;
    std::printf("     by parts: %d of %d coordinates are others, by %d at most\n", check.other, check.all, check.most);
    expect(check.moved > check.all / 2 && check.most <= 6 && check.packed == 0, "animating a model by its parts");
    expect(wrongVertexLoops() == 0, "measuring and packing vertices");
}

int main() {
    wrapping();
    roots();
    encryption();
    objectCache();
    languages();
    interfacesInsideThemselves();
    animatingByParts();
    std::printf(failures ? "%d FAILED\n" : "PASS\n", failures);
    return failures ? 1 : 0;
}
