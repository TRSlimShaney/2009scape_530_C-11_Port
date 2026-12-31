// For the tests that feed the client damaged data: how it is damaged, and what tells that it got too far.
// Include it in one file of a program only, and call beginDamageTest() before anything else in main.
#ifndef RT4_TESTS_DAMAGE_H
#define RT4_TESTS_DAMAGE_H

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <memory>
#include <new>
#include <string>
#include <utility>
#include <vector>

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

#include "cache/DiskCache.h"
#include "cache/Js5Compression.h"
#include "core/Errors.h"
#include "core/Random.h"
#include "platform/Net.h"

namespace {

using namespace rt4;

// Changes one to four bytes, or more
void damage(int8_t* bytes, int length, Random& random, int atLeast = 1) {
    if (length <= 0) return;
    static const int8_t EDGES[] = {0, 1, -1, 127, -128};
    for (int count = atLeast + random.nextInt(4); count > 0; count--) {
        int8_t& byte = bytes[random.nextInt(length)];
        switch (random.nextInt(3)) {
        case 0: byte = (int8_t)random.nextInt(256); break;
        case 1: byte = EDGES[random.nextInt(5)]; break;
        default: byte ^= (int8_t)(1 << random.nextInt(8)); break;
        }
    }
}

// An archive in which one of so many groups is damaged, always the same ones for a seed. Most of the damage is
// done to what is in a group, and packed again, as it would otherwise seldom get past the unpacking.
class DamagedProvider : public DiskProvider {
public:
    DamagedProvider(Borrowed<Cache> master, Owned<Cache> cache, int archive, int64_t seed, int rarity)
        : DiskProvider(master, std::move(cache), archive), seed_(seed), rarity_(rarity) {}

    Borrowed<Js5Index> fetchIndex() override {
        const Borrowed<Js5Index> good = DiskProvider::fetchIndex();
        Random random(seedOf(-1));
        if (isDecided_ || good == nullptr) return damagedIndex_ != nullptr ? Borrowed<Js5Index>(damagedIndex_) : good;
        isDecided_ = true;
        if (random.nextInt(rarity_ * 4) != 0) return good;
        Array<int8_t> data = Js5Compression::uncompress(master->read(archive));
        damage(data.data(), data.length(), random);
        const Array<int8_t> packed = pack(data, data.length(), 0);
        try {
            damagedIndex_ = makeOwned<Js5Index>(packed, Buffer::crc32(packed, packed.length()));
        } catch (const std::exception&) {  // the client asks for it again
            return good;
        }
        return damagedIndex_;
    }

    Array<int8_t> fetchGroup(int group) override {
        if (group < 0 || group >= index->capacity) return nullptr;  // only a damaged index has it
        const Array<int8_t> good = DiskProvider::fetchGroup(group);
        Random random(seedOf(group));
        if (good == nullptr || random.nextInt(rarity_) != 0) return good;
        if (random.nextInt(8) == 0) {
            const Array<int8_t> bad(good.length());
            std::copy(good.begin(), good.end(), bad.begin());
            damage(bad.data(), bad.length() - 2, random);
            return bad;
        }
        Array<int8_t> data;
        try {
            data = Js5Compression::uncompress(good);
        } catch (const std::exception&) {  // it needs a key
            return good;
        }
        const int files = index->groupSizes[group];
        int length = data.length();
        if (files > 1) {
            // Seldom the lengths of the files, at the end; and enough that some of the many files have some
            const int lengths = 1 + (data[length - 1] & 0xFF) * files * 4;
            damage(data.data(), random.nextInt(8) == 0 ? length : length - lengths, random, 1 + files / 4);
        } else {
            damage(data.data(), length, random);
            if (random.nextInt(6) == 0) length = random.nextInt(length + 1);
        }
        return pack(data, length, 2);
    }

private:
    int64_t seedOf(int group) const { return seed_ * 1000003 + archive * 70001 + group; }

    static Array<int8_t> pack(const Array<int8_t>& data, int length, int after) {
        Array<int8_t> packed(5 + length + after);
        for (int i = 0; i < 4; i++) packed[1 + i] = (int8_t)(length >> (24 - 8 * i));
        std::copy(data.begin(), data.begin() + length, packed.begin() + 5);
        return packed;
    }

    const int64_t seed_;
    const int rarity_;
    bool isDecided_ = false;
    Owned<Js5Index> damagedIndex_;
};

// Damaged or not, nothing that comes from the packets may reach the user's browser or other computers.
struct NoNetwork : public platform::Network {
    int pages = 0;  // that would have been opened

    void start(const std::function<void()>& job) override { job(); }
    std::unique_ptr<platform::Socket> connect(const std::string&, int) override { throw IoError("no network in this test"); }
    std::string hostName(int) override { return "nowhere.example"; }
    std::vector<std::string> addresses(const std::string&) override { return {}; }
    void openBrowser(const std::string&) override { pages++; }
};
NoNetwork s_noNetwork;

#if defined(_WIN32)
// Says where it crashed (with RT4_TRACE=*), and leaves without a window that waits for the user.
LONG WINAPI reportCrash(EXCEPTION_POINTERS* crash) {
    std::printf("CRASH %lx\n", (unsigned long)crash->ExceptionRecord->ExceptionCode);
    std::fflush(stdout);
    traceError("missed: crash");
    TerminateProcess(GetCurrentProcess(), 3);
    return EXCEPTION_EXECUTE_HANDLER;
}
#endif

void beginDamageTest() {
    platform::network = &s_noNetwork;
#if defined(_WIN32)
    ULONG spare = 256 << 10;  // for reportCrash, when the stack is full
    SetThreadStackGuarantee(&spare);
    SetUnhandledExceptionFilter(reportCrash);
#endif
}

} // namespace

#ifndef RT4_CHECKED_HEAP
// Nothing in the client needs so much at once: a size that comes from bad data has not been checked.
void* operator new(std::size_t size) {
    if (size > 150u << 20) {
        noteMissedCheck();
        traceError("missed: too large, " + std::to_string(size));
        throw std::bad_alloc();
    }
    if (void* const memory = std::malloc(size == 0 ? 1 : size)) return memory;
    throw std::bad_alloc();
}
void operator delete(void* memory) noexcept { std::free(memory); }
#endif

#endif
