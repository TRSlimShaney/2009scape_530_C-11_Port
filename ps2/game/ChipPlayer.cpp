// The console's sound chip as src/audio/SoundChip.h has it. What it does is in Chip.c, which runs on the second processor.
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>

#include <kernel.h>
#include <sifrpc.h>

#include "Sound.h"
#include "audio/SoundChip.h"
#include "core/Files.h"
#include "core/MonotonicClock.h"

namespace sound {

namespace {

using rt4::SoundChip;

enum { SERVICE = 0x52543443, COMMANDS = 1, UPLOAD = 2 };  // as in Chip.c
enum { BLOCK_BYTES = 16, FIRST = 0x6000 / BLOCK_BYTES, END = 0x1F0000 / BLOCK_BYTES, TOGETHER = 4 };  // of the chip's memory: before and after it are what the chip uses itself

class Player : public SoundChip {
public:
    bool connect() {
        for (SifRpcClientData_t* const client : {&commands_, &uploads_}) {
            for (int i = 0; client->server == nullptr; i++) {
                if (i == 100 || SifBindRpc(client, SERVICE, 0) < 0) return false;
                if (client->server == nullptr) for (volatile int wait = 0; wait < 100000; wait = wait + 1) {}
            }
        }
        return true;
    }

    // What was sent before is done somewhat later: as the module said, and a fifth of a second to be safe.
    bool isReady() override {
        const int64_t early = *static_cast<const volatile int32_t*>(UNCACHED_SEG(answer_ + 3));
        return rt4::MonotonicClock::nanoseconds() - forgotten_ > early * 1000000000 / 22050 + 200000000;
    }

    void forgetAll() override {
        next_ = FIRST;
        forgotten_ = rt4::MonotonicClock::nanoseconds();
    }

    int put(const uint8_t* blocks, int count) override {
        const int room = (count + TOGETHER - 1) / TOGETHER * TOGETHER;  // it takes 64 bytes at a time
        if (next_ + room > END) return -1;
        const int place = next_;
        next_ += room;
        for (int done = 0; done < count;) {
            const int part = std::min(count - done, (int)MOST_BYTES / BLOCK_BYTES), bytes = (part + TOGETHER - 1) / TOGETHER * TOGETHER * BLOCK_BYTES;
            const uint32_t head[2] = {(uint32_t)((place + done) * BLOCK_BYTES), (uint32_t)bytes};
            std::memcpy(upload_, head, sizeof head);
            std::memcpy(upload_ + 64, blocks + done * BLOCK_BYTES, (size_t)part * BLOCK_BYTES);
            if (SifCallRpc(&uploads_, UPLOAD, 0, upload_, 64 + bytes, uploadAnswer_, sizeof uploadAnswer_, nullptr, nullptr) < 0) return -1;
            done += part;
        }
        return place;
    }

    void send(const Command* commands, int count) override {
        for (int done = 0; done < count;) {
            const int part = std::min(count - done, (int)AT_ONCE);
            std::memcpy(sent_, commands + done, (size_t)part * sizeof *commands);
            SifCallRpc(&commands_, COMMANDS, 0, sent_, part * (int)sizeof *commands, answer_, sizeof answer_, nullptr, nullptr);
            done += part;
        }
#ifdef PROFILE
        static int s_parts = 0, s_commands = 0;
        s_commands += count - 1;
        if (++s_parts % 512 == 0) {
            const volatile uint32_t* const answer = static_cast<const volatile uint32_t*>(UNCACHED_SEG(answer_));
            std::printf("CHIP %d commands in 512 parts, %u times too late, %u notes so far, early by %d frames, %d KB of samples\n", s_commands, (unsigned)answer[1], (unsigned)answer[2], (int)answer[3], (next_ - FIRST) / 64);
            s_commands = 0;
        }
#endif
    }

private:
    enum { AT_ONCE = 256, MOST_BYTES = 8 * 1024 };
    alignas(64) Command sent_[AT_ONCE];
    alignas(64) uint32_t answer_[16];
    alignas(64) uint8_t upload_[64 + MOST_BYTES];
    alignas(64) uint32_t uploadAnswer_[16];
    SifRpcClientData_t commands_ = {}, uploads_ = {};
    int next_ = FIRST;
    int64_t forgotten_ = -INT64_C(1000000000);
};

} // namespace

void startChip() {
    static_assert(sizeof(SoundChip::Command) == BLOCK_BYTES, "as Chip.c has it");
    if (std::FILE* const file = rt4::files::open("mixed-music.txt", "rb")) {  // to compare the two ways
        std::fclose(file);
        return;
    }
    static Player player;
    if (player.connect()) SoundChip::chip = &player;
    std::printf("the sound chip plays songs: %d\n", SoundChip::chip != nullptr);
}

} // namespace sound
