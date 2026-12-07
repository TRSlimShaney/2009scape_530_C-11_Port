// Sound decoding against the Java client (tools/java-oracle/SoundOracle.java): every Vorbis sound
// (archive 14) and synthesised sound (archive 4) of the cache, as PCM, then every MIDI instrument
// (archive 15) as MidiInstrument decodes it, then every song (archive 6) rendered by MidiPcmStream.
//
//   test_sound <cache dir> <golden sound530.txt>
#include <cstdio>
#include <fstream>
#include <string>
#include <vector>

#include "jvm/jvm.h"
#include "rt4/Buffer.h"
#include "rt4/BufferedFile.h"
#include "rt4/Cache.h"
#include "rt4/FileOnDisk.h"
#include "rt4/Js5.h"
#include "rt4/Js5Index.h"
#include "rt4/Js5ResourceProvider.h"
#include "rt4/AudioChannel.h"
#include "rt4/JagString.h"
#include "rt4/MidiInstrument.h"
#include "rt4/MidiPcmStream.h"
#include "rt4/Song.h"
#include "rt4/SoundBank.h"
#include "rt4/MidiTrackState.h"
#include "rt4/PcmSound.h"
#include "rt4/SynthSound.h"
#include "rt4/VorbisSound.h"

using namespace rt4;
using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

namespace {

class DiskProvider : public Js5ResourceProvider {
public:
    DiskProvider(const Ref<Cache>& master, const Ref<Cache>& cache, jint archive) : master(master), cache(cache), archive(archive) {}

    Ref<Js5Index> fetchIndex() override {
        if (index != nullptr) return index;
        JArray<jbyte> data = master->read(archive);
        if (data == nullptr) return nullptr;
        index = jnew<Js5Index>(data, Buffer::crc32(data, data.length()));
        return index;
    }
    void prefetchGroup(jint) override {}
    jint getPercentageComplete(jint) override { return 0; }
    JArray<jbyte> fetchGroup(jint group) override {
        JArray<jbyte> data = cache->read(group);
        if (data == nullptr || data.length() <= 2) return nullptr;
        if (index->groupChecksums[group] != Buffer::crc32(0, data.length() - 2, data)) return nullptr;
        jint version = ((data[data.length() - 2] & 0xFF) << 8) + (data[data.length() - 1] & 0xFF);
        if (version != (index->groupVersions[group] & 0xFFFF)) return nullptr;
        return data;
    }

    Ref<Cache> master, cache;
    jint archive;
    Ref<Js5Index> index;
};

Ref<BufferedFile> dat;
Ref<Cache> master;
std::string dir;

Ref<BufferedFile> open(const std::string& path, jint readBuffer) {
    return jnew<BufferedFile>(jnew<FileOnDisk>(jnew<jvm::File>(path), "r", -1LL), readBuffer, 0);
}

Ref<Js5> js5(jint archive) {
    Ref<BufferedFile> idx = open(dir + "/main_file_cache.idx" + std::to_string(archive), 6000);
    return jnew<Js5>(jnew<DiskProvider>(master, jnew<Cache>(archive, dat, idx, 1000000), archive), false, false);
}

std::string pcm(const Ref<PcmSound>& s) {
    if (s == nullptr) return "null";
    uint64_t h = 0xcbf29ce484222325ULL;
    for (jint i = 0; i < s->samples.length(); i++) {
        h ^= (uint8_t)s->samples[i];
        h *= 0x100000001b3ULL;
    }
    return "rate=" + std::to_string(s->rate) + " start=" + std::to_string(s->start) + " end=" + std::to_string(s->end)
        + " loop=" + (s->pingPongLoop ? "1" : "0") + " samples=#" + std::to_string(s->samples.length()) + ":"
        + std::to_string((long long)(int64_t)h);
}

uint64_t fnv(uint64_t h, jint v) {
    h ^= (uint8_t)(v & 0xFF);
    return h * 0x100000001b3ULL;
}

std::string hashed(uint64_t h, jint n) { return "#" + std::to_string(n) + ":" + std::to_string((long long)(int64_t)h); }

std::string bytes(const JArray<jbyte>& a) {
    if (a == nullptr) return "null";
    uint64_t h = 0xcbf29ce484222325ULL;
    for (jint i = 0; i < a.length(); i++) h = fnv(h, a[i]);
    return hashed(h, a.length());
}

std::string shorts(const JArray<jshort>& a) {
    uint64_t h = 0xcbf29ce484222325ULL;
    for (jint i = 0; i < a.length(); i++) h = fnv(fnv(h, a[i] >> 8), a[i]);
    return hashed(h, a.length());
}

std::string ints(const JArray<jint>& a) {
    if (a == nullptr) return "null";
    uint64_t h = 0xcbf29ce484222325ULL;
    for (jint i = 0; i < a.length(); i++) h = fnv(fnv(fnv(fnv(h, a[i] >> 24), a[i] >> 16), a[i] >> 8), a[i]);
    return hashed(h, a.length());
}

std::string instrument(const Ref<MidiInstrument>& m) {
    std::string b = "vm=" + std::to_string(m->volumeMultiplier) + " pan=" + bytes(m->notePan) + " excl=" + bytes(m->noteExclusiveGroup)
        + " vol=" + bytes(m->noteVolume) + " pitch=" + shorts(m->notePitchOffset) + " lookup=" + ints(m->soundLookup) + " states=";
    std::vector<MidiTrackState*> seen;
    std::string prev;
    int run = 0;
    for (int n = 0; n <= 128; n++) {
        std::string id;
        if (n < 128) {
            MidiTrackState* st = m->trackStates[n].get();
            if (st == nullptr) id = "-";
            else {
                size_t k = 0;
                while (k < seen.size() && seen[k] != st) k++;
                if (k == seen.size()) seen.push_back(st);
                id = std::to_string(k);
            }
        }
        if (!id.empty() && id == prev) { run++; continue; }
        if (!prev.empty()) b += prev + "x" + std::to_string(run) + ",";
        prev = id;
        run = 1;
    }
    for (MidiTrackState* st : seen)
        b += " {" + std::to_string(st->sustainRate) + "," + std::to_string(st->vibratoDepth) + "," + std::to_string(st->attackRate)
            + "," + std::to_string(st->vibratoDelay) + "," + std::to_string(st->releaseRate) + "," + std::to_string(st->vibratoSpeed)
            + "," + std::to_string(st->decayRate) + "," + bytes(st->attackEnvelope) + "," + bytes(st->releaseEnvelope) + "}";
    return b;
}

std::string threw(const jvm::Throwable& t) { return std::string("threw ") + t.getClassName(); }

const int SONG_SECONDS = 2, SONG_SECONDS_TITLE = 30, SONG_STEP = 1;

std::string song(const Ref<Js5>& songs, const Ref<Js5>& instruments, const Ref<Js5>& vorbis, const Ref<Js5>& synth, jint group, int seconds) {
    std::string b;
    try {
        Ref<Song> song = Song::create(songs, group, 0);
        if (song == nullptr) return "null";
        Ref<MidiPcmStream> stream = jnew<MidiPcmStream>();
        stream->init();
        Ref<SoundBank> bank = jnew<SoundBank>(synth, vorbis);
        int tries = 0;
        while (!stream->isSongReady(song, instruments, bank)) {
            if (++tries > 100) return "notready";
        }
        stream->releaseInstruments();
        stream->setVolume(255);
        stream->playSong(false, song);
        JArray<jint> buf(256);
        int chunks = AudioChannel::sampleRate / 256;
        for (int s = 0; s < seconds; s++) {
            uint64_t h = 0xcbf29ce484222325ULL;
            for (int c = 0; c < chunks; c++) {
                for (int i = 0; i < 256; i++) buf[i] = 0;
                stream->read(buf, 0, 256);
                for (int i = 0; i < 256; i++) h = fnv(fnv(fnv(fnv(h, buf[i] >> 24), buf[i] >> 16), buf[i] >> 8), buf[i]);
            }
            b += (s == 0 ? "" : " ") + std::to_string((long long)(int64_t)h);
        }
    } catch (const jvm::Throwable& t) {
        b += " " + threw(t);
    }
    return b;
}

} // namespace

namespace rt4 { void clinitAll(); }

int main(int argc, char** argv) {
    if (argc < 3) {
        std::fprintf(stderr, "usage: test_sound <cache dir> <golden sound530.txt>\n");
        return 2;
    }
    dir = argv[1];
    std::vector<std::string> lines;
    try {
        rt4::clinitAll();
        dat = open(dir + "/main_file_cache.dat2", 5200);
        master = jnew<Cache>(255, dat, open(dir + "/main_file_cache.idx255", 6000), 500000);
        Ref<Js5> vorbis = js5(14);
        vorbis->fetchAll();
        for (jint g = 0; g < vorbis->capacity(); g++) {
            JArray<jint> files = vorbis->getFileIds(g);
            if (files == nullptr) continue;
            for (jint k = 0; k < files.length(); k++) {
                jint f = files[k];
                if (g == 0 && f == 0) continue;
                std::string r;
                try {
                    Ref<VorbisSound> v = VorbisSound::create(vorbis, g, f);
                    r = v == nullptr ? "null" : pcm(v->toPcmSound(JArray<jint>()));
                } catch (const jvm::Throwable& t) {
                    r = threw(t);
                }
                lines.push_back("vorbis " + std::to_string(g) + "." + std::to_string(f) + " " + r);
            }
        }
        Ref<Js5> synth = js5(4);
        synth->fetchAll();
        for (jint g = 0; g < synth->capacity(); g++) {
            JArray<jint> files = synth->getFileIds(g);
            if (files == nullptr) continue;
            for (jint k = 0; k < files.length(); k++) {
                jint f = files[k];
                std::string r;
                try {
                    Ref<SynthSound> s = SynthSound::create(synth, g, f);
                    r = s == nullptr ? "null" : pcm(s->toPcmSound()) + " startOffset=" + std::to_string(s->getStart());
                } catch (const jvm::Throwable& t) {
                    r = threw(t);
                }
                lines.push_back("synth " + std::to_string(g) + "." + std::to_string(f) + " " + r);
            }
        }
        Ref<Js5> instruments = js5(15);
        instruments->fetchAll();
        for (jint g = 0; g < instruments->capacity(); g++) {
            JArray<jint> files = instruments->getFileIds(g);
            if (files == nullptr) continue;
            for (jint k = 0; k < files.length(); k++) {
                jint f = files[k];
                std::string r;
                try {
                    JArray<jbyte> data = instruments->fetchFile(g, f);
                    r = data == nullptr ? "null" : instrument(jnew<MidiInstrument>(data));
                } catch (const jvm::Throwable& t) {
                    r = threw(t);
                }
                lines.push_back("instrument " + std::to_string(g) + "." + std::to_string(f) + " " + r);
            }
        }
        AudioChannel::init(false);
        Ref<Js5> songs = js5(6);
        songs->fetchAll();
        jint title = songs->getGroupId(JagString::parse("scape main"));
        lines.push_back("song title " + std::to_string(title) + " " + song(songs, instruments, vorbis, synth, title, SONG_SECONDS_TITLE));
        for (jint g = 0; g < songs->capacity(); g += SONG_STEP) {
            if (songs->getFileIds(g) == nullptr) continue;
            lines.push_back("song " + std::to_string(g) + " " + song(songs, instruments, vorbis, synth, g, SONG_SECONDS));
        }
    } catch (const jvm::Throwable& t) {
        std::printf("FATAL: %s\n", t.what());
        return 1;
    }
    std::ifstream golden(argv[2]);
    std::string want;
    size_t i = 0, bad = 0;
    while (std::getline(golden, want)) {
        if (!want.empty() && want.back() == '\r') want.pop_back();
        std::string got = i < lines.size() ? lines[i] : "<missing>";
        if (got != want) {
            if (++bad <= 10) std::printf("mismatch line %zu:\n  java: %s\n  c++:  %s\n", i + 1, want.c_str(), got.c_str());
        }
        ++i;
    }
    if (i != lines.size()) {
        std::printf("line count: java %zu, c++ %zu\n", i, lines.size());
        ++bad;
    }
    std::printf("test_sound: %zu lines, %zu mismatches\n", i, bad);
    return bad == 0 ? 0 : 1;
}
