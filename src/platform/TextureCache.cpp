#include "platform/TextureCache.h"

#include <SDL.h>
#include <algorithm>
#include <condition_variable>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <deque>
#include <map>
#include <mutex>
#include <thread>

#include "core/Files.h"
#include "platform/Fsr.h"

namespace platform {

namespace {

const uint32_t MAGIC = 0x46345452;  // "RT4F"
const uint32_t VERSION = 1;         // raise it with any change to what Fsr::enlarge makes

struct Header {
    uint32_t magic, version;
    TextureCache::Key key;
    uint32_t reserved;
    uint64_t sum;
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

uint64_t sum(uint64_t h, const rt4::Array<int8_t>& data) {
    const char* p = reinterpret_cast<const char*>(&data[0]);
    for (int i = 0; i + 8 <= data.length(); i += 8) {
        uint64_t v;
        std::memcpy(&v, p + i, 8);
        h = (h ^ v) * 0x9E3779B97F4A7C15ull;
        h ^= h >> 29;
    }
    return h;
}

uint64_t sum(const TextureCache::Images& images) { return sum(sum(1, images.own), images.large); }

// Its file, open after a header that matches; null without one.
SDL_RWops* open(const TextureCache::Key& key, Header& h) {
    const std::string at = path(key);
    SDL_RWops* f = at.empty() ? nullptr : SDL_RWFromFile(at.c_str(), "rb");
    if (!f) return nullptr;
    const Sint64 bytes = (Sint64)key.size * key.size * 4;
    if (SDL_RWread(f, &h, sizeof h, 1) == 1 && h.magic == MAGIC && h.version == VERSION && std::memcmp(&h.key, &key, sizeof key) == 0
        && SDL_RWsize(f) == (Sint64)sizeof h + bytes * (1 + key.scale * key.scale))
        return f;
    SDL_RWclose(f);
    return nullptr;
}

// Written beside its place, then moved there, so that a file is whole or not there.
bool write(const TextureCache::Job& job) {
    const std::string at = path(job.key), beside = at + ".tmp";
    if (at.empty()) return true;
    Header h;
    std::memset(&h, 0, sizeof h);
    h.magic = MAGIC;
    h.version = VERSION;
    h.key = job.key;
    h.sum = sum(job.images);
    SDL_RWops* f = SDL_RWFromFile(beside.c_str(), "wb");
    if (!f) return false;
    bool ok = SDL_RWwrite(f, &h, sizeof h, 1) == 1 && SDL_RWwrite(f, &job.images.own[0], job.images.own.length(), 1) == 1
              && SDL_RWwrite(f, &job.images.large[0], job.images.large.length(), 1) == 1;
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
    const int bytes = key.size * key.size * 4;
    images.own = rt4::Array<int8_t>(bytes);
    images.large = rt4::Array<int8_t>(bytes * key.scale * key.scale);
    const bool read = SDL_RWread(f, &images.own[0], bytes, 1) == 1 && SDL_RWread(f, &images.large[0], images.large.length(), 1) == 1;
    SDL_RWclose(f);
    return read && sum(images) == h.sum;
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
