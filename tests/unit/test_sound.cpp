// Sound decoding against the Java client (tools/java-oracle/SoundOracle.java): every Vorbis sound
// (archive 14) and synthesised sound (archive 4) of the cache, as PCM, then every MIDI instrument
// (archive 15) as MidiInstrument decodes it, then every song (archive 6) rendered by MidiPcmStream.
//
//   test_sound <cache dir> <golden sound530.txt>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>
#include <vector>

#include "../support/TheClient.h"
#include "../support/OriginalNames.h"
#include "cache/DiskCache.h"
#include "core/Array.h"
#include "core/Buffer.h"
#include "cache/Js5.h"
#include "cache/Js5Index.h"
#include "audio/AudioChannel.h"
#include "config/GlobalConfig.h"
#include "core/Text.h"
#include "audio/MidiInstrument.h"
#include "audio/MidiPcmStream.h"
#include "audio/Song.h"
#include "audio/SoundBank.h"
#include "audio/PcmSound.h"
#include "audio/SynthSound.h"
#include "audio/VorbisSetup.h"
#include "audio/VorbisSound.h"

using namespace rt4;

namespace {

DiskCache diskCache;

Borrowed<Js5> js5(int archive) { return diskCache.archive(archive); }

std::string pcm(const Ref<PcmSound>& s) {
    if (s == nullptr) return "null";
    uint64_t h = 0xcbf29ce484222325ULL;
    for (int i = 0; i < s->samples.length(); i++) {
        h ^= (uint8_t)s->samples[i];
        h *= 0x100000001b3ULL;
    }
    return "rate=" + std::to_string(s->rate) + " start=" + std::to_string(s->start) + " end=" + std::to_string(s->end)
        + " loop=" + (s->pingPongLoop ? "1" : "0") + " samples=#" + std::to_string(s->samples.length()) + ":"
        + std::to_string((long long)(int64_t)h);
}

uint64_t fnv(uint64_t h, int v) {
    h ^= (uint8_t)(v & 0xFF);
    return h * 0x100000001b3ULL;
}

std::string hashed(uint64_t h, int n) { return "#" + std::to_string(n) + ":" + std::to_string((long long)(int64_t)h); }

// A null array of the Java client is an empty curve here.
std::string bytes(const std::vector<int8_t>& a) {
    if (a.empty()) return "null";
    uint64_t h = 0xcbf29ce484222325ULL;
    for (int8_t v : a) h = fnv(h, v);
    return hashed(h, (int)a.size());
}

// One value of every key, of so many bytes
template <typename Get>
std::string keys(const MidiInstrument& m, int size, Get get) {
    uint64_t h = 0xcbf29ce484222325ULL;
    for (const MidiInstrument::Key& key : m.keys) {
        for (int shift = 8 * (size - 1); shift >= 0; shift -= 8) h = fnv(h, get(key) >> shift);
    }
    return hashed(h, 128);
}

std::string instrument(const MidiInstrument& m) {
    typedef MidiInstrument::Key Key;
    std::string b = "vm=" + std::to_string(m.volume) + " pan=" + keys(m, 1, [](const Key& k) { return (int)k.pan; })
        + " excl=" + keys(m, 1, [](const Key& k) { return (int)k.exclusiveGroup; }) + " vol=" + keys(m, 1, [](const Key& k) { return (int)k.volume; })
        + " pitch=" + keys(m, 2, [](const Key& k) { return (int)k.pitch; }) + " lookup=" + keys(m, 4, [](const Key& k) { return k.soundId; }) + " states=";
    std::vector<const MidiEnvelope*> seen;
    std::string prev;
    int run = 0;
    for (int n = 0; n <= 128; n++) {
        std::string id;
        if (n < 128) {
            const MidiEnvelope* st = m.keys[n].envelope;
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
    for (const MidiEnvelope* st : seen)
        b += " {" + std::to_string(st->decayRate) + "," + std::to_string(st->vibratoDepth) + "," + std::to_string(st->attackRate)
            + "," + std::to_string(st->vibratoDelay) + "," + std::to_string(st->releaseRate) + "," + std::to_string(st->vibratoSpeed)
            + "," + std::to_string(st->decay) + "," + bytes(st->attack) + "," + bytes(st->release) + "}";
    return b;
}

std::string threw(const std::exception& t) { return std::string("threw ") + originalName(t); }

const int SONG_SECONDS = 2, SONG_SECONDS_TITLE = 30, SONG_STEP = 1;

Owned<VorbisSetup> vorbisSetup;  // of all sounds

std::string song(Js5& songs, Js5& instruments, Js5& vorbis, Js5& synth, int group, int seconds) {
    std::string b;
    try {
        Owned<Song> song = Song::create(songs, group, 0);
        if (song == nullptr) return "null";
        Ref<MidiPcmStream> stream = makeRef<MidiPcmStream>();
        Owned<SoundBank> bank = makeOwned<SoundBank>(synth, vorbis, vorbisSetup);
        int tries = 0;
        while (!stream->loadInstruments(*song, instruments, *bank)) {
            if (++tries > 100) return "notready";
        }
        stream->setVolume(255);
        stream->playSong(*song);
        Array<int> buf(256);
        int chunks = GlobalConfig::AUDIO_SAMPLE_RATE / 256;
        for (int s = 0; s < seconds; s++) {
            uint64_t h = 0xcbf29ce484222325ULL;
            for (int c = 0; c < chunks; c++) {
                for (int i = 0; i < 256; i++) buf[i] = 0;
                stream->read(buf, 0, 256);
                for (int i = 0; i < 256; i++) h = fnv(fnv(fnv(fnv(h, buf[i] >> 24), buf[i] >> 16), buf[i] >> 8), buf[i]);
            }
            b += (s == 0 ? "" : " ") + std::to_string((long long)(int64_t)h);
        }
    } catch (const std::exception& t) {
        b += " " + threw(t);
    }
    return b;
}

} // namespace


int main(int argc, char** argv) {
    if (argc < 3) {
        std::fprintf(stderr, "usage: test_sound <cache dir> <golden sound530.txt>\n");
        return 2;
    }
    // "<part> <parts>": checks every parts-th line from the part-th on, so that ctest can run them side by side
    size_t part = argc > 4 ? (size_t)std::atoi(argv[3]) : 0, parts = argc > 4 ? (size_t)std::atoi(argv[4]) : 1;
    const std::string SKIPPED = "<skipped>";
    std::vector<std::string> lines;
    auto skip = [&]() {
        if (lines.size() % parts == part) return false;
        lines.push_back(SKIPPED);
        return true;
    };
    try {
        rt4::setUpClient();
        diskCache.open(argv[1]);
        Borrowed<Js5> vorbis = js5(14);
        vorbis->fetchAll();
        for (int g = 0; g < vorbis->capacity(); g++) {
            UniqueArray<int> files = vorbis->getFileIds(g);
            if (files.empty()) continue;
            for (int k = 0; k < files.length(); k++) {
                int f = files[k];
                if (g == 0 && f == 0) continue;
                if (skip()) continue;
                std::string r;
                try {
                    Owned<VorbisSound> v = VorbisSound::create(vorbis, vorbisSetup, g, f);
                    r = v == nullptr ? "null" : pcm(v->toPcmSound());
                } catch (const std::exception& t) {
                    r = threw(t);
                }
                lines.push_back("vorbis " + std::to_string(g) + "." + std::to_string(f) + " " + r);
            }
        }
        Borrowed<Js5> synth = js5(4);
        synth->fetchAll();
        for (int g = 0; g < synth->capacity(); g++) {
            UniqueArray<int> files = synth->getFileIds(g);
            if (files.empty()) continue;
            for (int k = 0; k < files.length(); k++) {
                int f = files[k];
                if (skip()) continue;
                std::string r;
                try {
                    Owned<SynthSound> s = SynthSound::create(synth, g, f);
                    r = s == nullptr ? "null" : pcm(s->toPcmSound()) + " startOffset=" + std::to_string(s->takeDelay());
                } catch (const std::exception& t) {
                    r = threw(t);
                }
                lines.push_back("synth " + std::to_string(g) + "." + std::to_string(f) + " " + r);
            }
        }
        Borrowed<Js5> instruments = js5(15);
        instruments->fetchAll();
        for (int g = 0; g < instruments->capacity(); g++) {
            UniqueArray<int> files = instruments->getFileIds(g);
            if (files.empty()) continue;
            for (int k = 0; k < files.length(); k++) {
                int f = files[k];
                if (skip()) continue;
                std::string r;
                try {
                    Array<int8_t> data = instruments->fetchFile(g, f);
                    r = data == nullptr ? "null" : instrument(MidiInstrument(data));
                } catch (const std::exception& t) {
                    r = threw(t);
                }
                lines.push_back("instrument " + std::to_string(g) + "." + std::to_string(f) + " " + r);
            }
        }
        AudioChannel::stereo = false;
        Borrowed<Js5> songs = js5(6);
        songs->fetchAll();
        int title = songs->getGroupId("scape main");
        if (!skip()) lines.push_back("song title " + std::to_string(title) + " " + song(songs, instruments, vorbis, synth, title, SONG_SECONDS_TITLE));
        for (int g = 0; g < songs->capacity(); g += SONG_STEP) {
            if (songs->getFileIds(g).empty()) continue;
            if (skip()) continue;
            lines.push_back("song " + std::to_string(g) + " " + song(songs, instruments, vorbis, synth, g, SONG_SECONDS));
        }
    } catch (const std::exception& t) {
        std::printf("FATAL: %s\n", t.what());
        return 1;
    }
    std::ifstream golden(argv[2]);
    std::string want;
    size_t i = 0, bad = 0, skipped = 0;
    while (std::getline(golden, want)) {
        if (!want.empty() && want.back() == '\r') want.pop_back();
        std::string got = i < lines.size() ? lines[i] : "<missing>";
        if (got == SKIPPED) {
            ++skipped;
        } else if (got != want) {
            if (++bad <= 10) std::printf("mismatch line %zu:\n  java: %s\n  c++:  %s\n", i + 1, want.c_str(), got.c_str());
        }
        ++i;
    }
    if (i != lines.size()) {
        std::printf("line count: java %zu, c++ %zu\n", i, lines.size());
        ++bad;
    }
    std::printf("test_sound: %zu lines, %zu mismatches\n", i - skipped, bad);
    return bad == 0 ? 0 : 1;
}
