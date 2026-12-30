#include "platform/TextureCache.h"

#include <SDL.h>
#include <zstd.h>
#include <algorithm>
#include <condition_variable>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <deque>
#include <map>
#include <mutex>
#include <thread>
#include <vector>

#include "core/Files.h"
#include "platform/Fsr.h"

namespace platform {

namespace {

const uint32_t MAGIC = 0x46345452;  // "RT4F"
const uint32_t VERSION = 2;         // raise it with any change to what Fsr::enlarge makes, or to the file
const int LEVEL = 1;                // zstd's

struct Header {
    uint32_t magic, version;
    TextureCache::Key key;
    uint32_t packed;  // the bytes after it
};

// Never destroyed: the threads are still there when the program exits.
struct Shared {
    std::mutex lock;
    std::condition_variable wake;
    std::deque<std::shared_ptr<TextureCache::Job>> queue;
    std::map<std::string, std::shared_ptr<TextureCache::Job>> unfinished;  // by file name
    std::string folder;
    bool started = false, failed = false;
};

Shared& shared() {
    static Shared* s = new Shared();
    return *s;
}

std::string name(const TextureCache::Key& k) {
    return std::to_string(k.id) + "-" + std::to_string(k.size) + "-" + std::to_string(k.scale) + "x.tex";
}

std::string path(const TextureCache::Key& k) {
    Shared& s = shared();
    std::lock_guard<std::mutex> hold(s.lock);
    return s.folder.empty() ? std::string() : s.folder + name(k);
}

// Each byte of an image less the same byte of the pixel to its left, which compresses better, and back.
void toDifferences(const int8_t* image, int width, char* out) {
    for (int y = 0; y < width; y++, image += width * 4, out += width * 4)
        for (int x = 0; x < width * 4; x++) out[x] = (char)(uint8_t)((uint8_t)image[x] - (x < 4 ? 0 : (uint8_t)image[x - 4]));
}

void fromDifferences(const char* from, int width, int8_t* image) {
    for (int y = 0; y < width; y++, image += width * 4, from += width * 4)
        for (int x = 0; x < width * 4; x++) image[x] = (int8_t)(uint8_t)((uint8_t)from[x] + (x < 4 ? 0 : (uint8_t)image[x - 4]));
}

// Both images as one zstd frame with its checksum; empty if that fails.
std::vector<char> pack(const TextureCache::Job& job) {
    const int size = job.key.size;
    std::vector<char> plain((size_t)job.images.own.length() + job.images.large.length());
    toDifferences(&job.images.own[0], size, plain.data());
    toDifferences(&job.images.large[0], size * job.key.scale, plain.data() + job.images.own.length());
    std::vector<char> packed(ZSTD_compressBound(plain.size()));
    ZSTD_CCtx* const context = ZSTD_createCCtx();
    if (!context) return std::vector<char>();
    ZSTD_CCtx_setParameter(context, ZSTD_c_compressionLevel, LEVEL);
    ZSTD_CCtx_setParameter(context, ZSTD_c_checksumFlag, 1);
    const size_t bytes = ZSTD_compress2(context, packed.data(), packed.size(), plain.data(), plain.size());
    ZSTD_freeCCtx(context);
    packed.resize(ZSTD_isError(bytes) ? 0 : bytes);
    return packed;
}

// Its file, open after a header that matches; null without one.
SDL_RWops* open(const TextureCache::Key& key, Header& h) {
    const std::string at = path(key);
    SDL_RWops* f = at.empty() ? nullptr : SDL_RWFromFile(at.c_str(), "rb");
    if (!f) return nullptr;
    if (SDL_RWread(f, &h, sizeof h, 1) == 1 && h.magic == MAGIC && h.version == VERSION && std::memcmp(&h.key, &key, sizeof key) == 0
        && h.packed > 0 && SDL_RWsize(f) == (Sint64)sizeof h + h.packed)
        return f;
    SDL_RWclose(f);
    return nullptr;
}

// Written beside its place, then moved there, so that a file is whole or not there.
bool write(const TextureCache::Job& job) {
    const std::string at = path(job.key), beside = at + ".tmp";
    if (at.empty()) return true;
    const std::vector<char> packed = pack(job);
    if (packed.empty()) return false;
    Header h;
    std::memset(&h, 0, sizeof h);
    h.magic = MAGIC;
    h.version = VERSION;
    h.key = job.key;
    h.packed = (uint32_t)packed.size();
    SDL_RWops* f = SDL_RWFromFile(beside.c_str(), "wb");
    if (!f) return false;
    bool ok = SDL_RWwrite(f, &h, sizeof h, 1) == 1 && SDL_RWwrite(f, packed.data(), packed.size(), 1) == 1;
    ok = SDL_RWclose(f) == 0 && ok;
    if (ok) {
        rt4::files::remove(at);
        ok = rt4::files::rename(beside, at);
    }
    if (!ok) rt4::files::remove(beside);
    return ok;
}

void work() {
    SDL_SetThreadPriority(SDL_THREAD_PRIORITY_LOW);
    Shared& s = shared();
    std::unique_lock<std::mutex> hold(s.lock);
    while (true) {
        s.wake.wait(hold, [&s] { return !s.queue.empty(); });
        std::shared_ptr<TextureCache::Job> job = s.queue.front();
        s.queue.pop_front();
        hold.unlock();
        job->images.large = Fsr::enlarge(job->images.own, job->key.size, job->key.scale, job->wrapS, job->wrapT);
        job->done = true;
        const bool ok = write(*job);
        hold.lock();
        if (!ok && !s.failed) {
            s.failed = true;
            std::fprintf(stderr, "platform: can't keep textures in %s\n", s.folder.c_str());
        }
        s.unfinished.erase(name(job->key));
    }
}

} // namespace

void TextureCache::setFolder(const std::string& folder) {
    Shared& s = shared();
    std::lock_guard<std::mutex> hold(s.lock);
    s.folder = folder;
    if (!folder.empty()) rt4::files::makeFolder(folder);
}

bool TextureCache::has(const Key& key) {
    Header h;
    SDL_RWops* f = open(key, h);
    if (f) SDL_RWclose(f);
    return f != nullptr;
}

bool TextureCache::load(const Key& key, Images& images) {
    Header h;
    SDL_RWops* f = open(key, h);
    if (!f) return false;
    const int bytes = key.size * key.size * 4, large = bytes * key.scale * key.scale;
    std::vector<char> plain((size_t)bytes + large);
    bool read = h.packed <= ZSTD_compressBound(plain.size());
    if (read) {
        std::vector<char> packed(h.packed);
        // the checksum is looked at too
        read = SDL_RWread(f, packed.data(), packed.size(), 1) == 1
               && ZSTD_decompress(plain.data(), plain.size(), packed.data(), packed.size()) == plain.size();
    }
    SDL_RWclose(f);
    if (!read) return false;
    images.own = rt4::Array<int8_t>(bytes);
    images.large = rt4::Array<int8_t>(large);
    fromDifferences(plain.data(), key.size, &images.own[0]);
    fromDifferences(plain.data() + bytes, key.size * key.scale, &images.large[0]);
    return true;
}

int TextureCache::threads() { return std::max(1, std::min(8, SDL_GetCPUCount() / 2)); }

std::shared_ptr<TextureCache::Job> TextureCache::make(const Key& key, const rt4::Array<int8_t>& own, bool wrapS, bool wrapT, bool soon) {
    Shared& s = shared();
    std::lock_guard<std::mutex> hold(s.lock);
    std::shared_ptr<Job>& at = s.unfinished[name(key)];
    if (at && std::memcmp(&at->key, &key, sizeof key) == 0) return at;
    std::shared_ptr<Job> job = std::make_shared<Job>();
    job->key = key;
    job->wrapS = wrapS;
    job->wrapT = wrapT;
    job->images.own = own;
    at = job;
    if (soon) s.queue.push_front(job);
    else s.queue.push_back(job);
    if (!s.started) {
        s.started = true;
        for (int i = 0; i < threads(); i++) std::thread(work).detach();
    }
    s.wake.notify_one();
    return job;
}

int TextureCache::unfinished() {
    Shared& s = shared();
    std::lock_guard<std::mutex> hold(s.lock);
    return (int)s.unfinished.size();
}

} // namespace platform
