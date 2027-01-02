// Makes what a console would take too long for, ahead of the game (cache/MediaFiles.h).
//
//   rt4-media <folder with main_file_cache.dat2> [<the server's xteas.json>]
//
// With the keys of the maps, which the server has, what stands in each place is made ahead, too (cache/PlaceFiles.h).
//
// It is put beside the game's files, to be copied with them to the console's hard drive. What is up to date is left as it
// is, so that after a change of the game's files little is made.
#include <algorithm>
#include <cstdio>
#include <exception>
#include <cstdlib>
#include <fstream>
#include <functional>
#include <iterator>
#include <map>
#include <set>
#include <string>

#include "audio/MidiPcmStream.h"
#include "audio/Song.h"
#include "audio/SoundBank.h"
#include "audio/SoundChip.h"
#include "audio/SoundPcmStream.h"
#include "audio/VorbisSetup.h"
#include "audio/VorbisSound.h"
#include "cache/DiskCache.h"
#include "cache/MediaFiles.h"
#include "cache/Packing.h"
#include "client/Archives.h"
#include "client/Client.h"
#include "config/ConsoleProfile.h"
#include "config/IdkType.h"
#include "config/IdkTypeList.h"
#include "config/LocType.h"
#include "config/LocTypeList.h"
#include "config/NpcType.h"
#include "config/NpcTypeList.h"
#include "config/ObjType.h"
#include "config/ObjTypeList.h"
#include "core/LocalizedText.h"
#include "core/QuickExit.h"
#include "graphics/Materials.h"
#include "graphics/Rasteriser.h"
#include "graphics/RawModel.h"
#include "graphics/SimpleModels.h"
#include "graphics/SoftwareFont.h"
#include "graphics/Textures.h"
#include "ui/DisplayMode.h"
#include "world/LocModels.h"
#include "world/MapLoader.h"
#include "world/MapLocs.h"

namespace {

using namespace rt4;

// The models of all that moves
std::set<int> movingModels(Client& client, Js5& npcs, Js5& items) {
    std::set<int> all;
    const auto add = [&](ArrayView<const int> models) { all.insert(models.begin(), models.end()); };
    const auto forEach = [](Js5& archive, int filesInGroup, const std::function<void(int)>& use) {
        for (int group = 0; group < archive.capacity(); group++)
            for (const int file : archive.getFileIds(group)) use(group * filesInGroup + file);
    };
    forEach(npcs, 128, [&](int id) { add(client.npcTypes.get(id)->models); });
    forEach(items, 256, [&](int id) {
        const Ref<ObjType> type = client.objTypes.get(id);
        for (const ObjType::Worn* const worn : {&type->man, &type->woman}) all.insert(worn->body, worn->body + 3);
    });
    for (int id = 0; id < client.idkTypes.count; id++) add(client.idkTypes.get(id)->models);
    all.erase(-1);
    return all;
}

// The models of what stands by itself, or decorates the ground
std::set<int> sceneryModels(Client& client, Js5& scenery, bool (LocType::*isOne)(int shape) const) {
    std::set<int> all;
    for (int group = 0; group < scenery.capacity(); group++) {
        for (const int file : scenery.getFileIds(group)) {
            const Ref<LocType> type = client.locTypes.get(group * 256 + file);
            for (int i = 0; i < type->models.length(); i++) {
                if (((*type).*isOne)(type->shapes.empty() ? (int)LocType::CENTREPIECE_STRAIGHT : type->shapes[i])) all.insert(type->models[i] & 0xFFFF);
            }
        }
    }
    return all;
}

// The scenery of a map can only be read with keys that the server gives the game.
std::set<int> lockedGroups(Js5& maps) {
    std::set<int> all;
    for (int x = 0; x < 256; x++)
        for (int y = 0; y < 256; y++)
            for (const char* const kind : {"l", "ul"}) all.insert(maps.getGroupId(Text(kind) + Text::number(x) + "_" + Text::number(y)));
    return all;
}

// The keys by the region's number (x << 8 | y), from a file like {"xteas": [{"regionId": "6234", "keys": "1,2,3,4"}, ...]}
std::map<int, MapLoader::Key> readKeys(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) throw IoError("Can't read " + path);
    const std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    std::map<int, MapLoader::Key> all;
    // The count numbers after a name, whatever stands between them
    const auto numbers = [](const std::string& part, const char* name, int* to, int count) {
        size_t at = part.find(name);
        if (at == std::string::npos) return false;
        at += std::string(name).size();
        for (int i = 0; i < count; i++) {
            at = part.find_first_of("-0123456789", at);
            if (at == std::string::npos) return false;
            char* end;
            to[i] = (int)std::strtoll(part.c_str() + at, &end, 10);
            at = (size_t)(end - part.c_str());
        }
        return true;
    };
    for (size_t end = text.find('}'); end != std::string::npos; end = text.find('}', end + 1)) {
        const size_t start = text.rfind('{', end);
        if (start == std::string::npos) continue;
        const std::string part = text.substr(start, end - start);
        int region, key[4];
        if (!numbers(part, "\"regionId\"", &region, 1) || !numbers(part, "\"keys\"", key, 4)) continue;
        for (int i = 0; i < 4; i++) all[region][i] = key[i];
    }
    if (all.empty()) throw IoError(path + " has no keys of maps");
    return all;
}

// The packs of all places whose maps can be read
void makePlaces(Client& client, Js5& maps, const std::string& keyFile) {
    const std::map<int, MapLoader::Key> keys = readKeys(keyFile);
    PlaceFiles& places = client.mediaFiles.places;
    std::map<int, Array<int8_t>> kept;
    std::set<int> withoutKey, wrong;
    const auto locsOf = [&](bool isUnderwater) {
        return [&, isUnderwater](int x, int y) -> Array<int8_t> {
            if (x < 0 || y < 0 || x > 255 || y > 255) return nullptr;
            const int group = maps.getGroupId(Text(isUnderwater ? "ul" : "l") + Text::number(x) + "_" + Text::number(y));
            if (group == -1) return nullptr;
            const auto found = kept.find(group);
            if (found != kept.end()) return found->second;
            const auto key = keys.find(x << 8 | y);
            Array<int8_t> data = isUnderwater || key == keys.end() ? maps.fetchFile(group, 0) : maps.fetchFile(group, 0, key->second);
            maps.discardUnpacked(group);
            // Only what could be unpacked is kept.
            if (data == nullptr || !client.mediaFiles.has(MediaFiles::GROUP + Archives::MAPS, group, maps.getGroupChecksum(group))) {
                if (!isUnderwater) (key == keys.end() ? withoutKey : wrong).insert(x << 8 | y);
                data = nullptr;
            }
            return kept[group] = data;
        };
    };
    const int64_t before = places.size();
    int regions = 0;
    for (int x = 0; x < 256; x++) {
        for (int y = 0; y < 256; y++) {
            for (const bool isUnderwater : {false, true}) {
                const auto locs = locsOf(isUnderwater);
                if (locs(x, y) == nullptr) continue;
                if (!isUnderwater) regions++;
                MapLocs::makePacks(client, x, y, locs, isUnderwater);
                client.locModels.clear();
            }
        }
        // Three columns are in use at once.
        if (x % 4 == 3) kept.clear();
    }
    std::printf("%-28s %6d, %6d made, %4d without a key, %d with a wrong one, %.1f MB\n", "map squares", regions, places.written, (int)withoutKey.size(), (int)wrong.size(), (double)(places.size() - before) / 1e6);
    const auto list = [](const char* what, const std::set<int>& ids) {
        if (ids.empty()) return;
        std::printf("%s:", what);
        for (const int id : ids) std::printf(" %d", id);
        std::printf("\n");
    };
    list("without a key", withoutKey);
    list("with a wrong key", wrong);
}

std::set<int> groupsOf(Js5& archive) {
    std::set<int> all;
    for (int group = 0; group < archive.capacity(); group++) if (archive.getGroupCapacity(group) > 0) all.insert(group);
    return all;
}

// Those that a song or jingle plays faster than a SoundChip can, for which it goes through all of them in silence.
std::set<const PcmSound*> soundsTooFast(const Borrowed<Js5>* all, SoundBank& bank) {
    const int BLOCK = 256, LONGEST = 1200 * 22050 / BLOCK, FASTEST = (int)((int64_t)SoundChip::FASTEST * SoundChip::RATE / SoundChip::ORDINARY * SoundPcmStream::WHOLE / 22050);
    std::set<const PcmSound*> fast;
    for (const int kind : {(int)Archives::MUSIC, (int)Archives::JINGLES}) {
        for (const int id : groupsOf(all[kind])) {
            try {
                const Owned<Song> song = Song::create(all[kind], id, 0);
                if (song == nullptr) continue;
                MidiPcmStream stream;
                for (int i = 0; i < 1000 && !stream.loadInstruments(*song, all[Archives::INSTRUMENTS], bank); i++) {}
                stream.playSong(*song);
                std::vector<PcmStream*> parts, notes;
                for (int block = 0; block < LONGEST && stream.isPlaying(); block++) {
                    stream.skip(BLOCK);
                    parts.clear();
                    notes.clear();
                    stream.listParts(parts);
                    for (PcmStream* part : parts) part->listParts(notes);
                    for (PcmStream* note : notes) if (static_cast<SoundPcmStream*>(note)->getAbsoluteRate() > FASTEST) fast.insert(note->sound.get());
                }
            } catch (const std::exception& e) {
                std::fprintf(stderr, "song %d of archive %d: %s\n", id, kind, e.what());
            }
        }
    }
    return fast;
}

class Maker {
public:
    explicit Maker(MediaFiles& media) : media_(media) {}

    // make: false if it isn't in the game's files
    void run(const char* what, const std::set<int>& ids, const std::function<bool(int)>& make) {
        const int before = media_.written;
        const int64_t sizeBefore = media_.size();
        int missing = 0;
        for (const int id : ids) {
            try {
                if (!make(id)) missing++;
            } catch (const std::exception& e) {
                std::fprintf(stderr, "%s %d: %s\n", what, id, e.what());
                missing++;
            }
        }
        std::printf("%-28s %6d, %6d made, %4d not there or damaged, %6.1f MB\n", what, (int)ids.size(), media_.written - before, missing, (double)(media_.size() - sizeBefore) / 1e6);
        std::fflush(stdout);
    }

private:
    MediaFiles& media_;
};

int run(const std::string& folder, const std::string& keyFile) {
    typedef Archives A;
    LocalizedText::setLanguage(0);
    ConsoleProfile::turn(true);
    Packing::level = 9;
    DiskCache files;
    files.open(folder);
    Borrowed<Js5> all[A::COUNT];
    const Owned<Client> client = makeOwned<Client>();
    MediaFiles& media = client->mediaFiles;
    media.open([&](const char* name, int64_t most) { return makeOwned<FileOnDisk>(folder + "/" + name, FileOnDisk::READ_WRITE, most); });
    for (int i = 0; i < A::COUNT; i++) {
        all[i] = files.archive(i);
        if (all[i]->isIndexReady()) all[i]->useMedia(media, i, A::mediaKind(i));
    }
    Js5& models = *all[A::MODELS];
    client->idkTypes.init(models, all[A::CONFIG]);
    client->locTypes.init(all[A::LOCS], models);
    client->npcTypes.init(models, all[A::NPCS]);
    client->objTypes.init(all[A::ITEMS], nullptr, models);
    client->rasteriser.textures = makeOwned<Textures>(*client, all[A::TEXTURE_OPS], all[A::MATERIALS], all[A::SPRITES], 20, true);

    Maker maker(media);
    maker.run("models", groupsOf(models), [&](int id) { return RawModel::create(models, id) != nullptr; });
    SimpleModels& simple = client->simpleModels;
    const std::set<int> moving = movingModels(*client, all[A::NPCS], all[A::ITEMS]);
    const auto makeSimple = [&](SimpleModel::Detail detail) {
        return [&, detail](int id) { return simple.has(models, id, detail) || simple.make(models, id, detail); };
    };
    maker.run("people and animals close by", moving, makeSimple(SimpleModel::CLOSE_BY));
    maker.run("people and animals far away", moving, makeSimple(SimpleModel::FAR_AWAY));
    maker.run("freestanding scenery", sceneryModels(*client, all[A::LOCS], &LocType::mayBeSimple), makeSimple(SimpleModel::SCENERY));
    maker.run("decoration of the ground", sceneryModels(*client, all[A::LOCS], &LocType::isDecoration), makeSimple(SimpleModel::DECORATION));

    Owned<VorbisSetup> setup;
    std::set<int> samples = groupsOf(all[A::SAMPLES]);
    samples.erase(0);  // what they have in common
    maker.run("instruments' samples", samples, [&](int id) {
        SoundBank bank(all[A::SOUNDS], all[A::SAMPLES], setup);
        int budget = INT32_MAX;
        return media.has(MediaFiles::SAMPLE, id, all[A::SAMPLES]->getGroupChecksum(id)) || bank.getVorbisSound(id, budget) != nullptr;
    });
    const auto forChip = [&](int id) { return media.has(MediaFiles::CHIP_SAMPLE, id, all[A::SAMPLES]->getGroupChecksum(id)); };
    if (!std::all_of(samples.begin(), samples.end(), forChip)) {
        SoundBank bank(all[A::SOUNDS], all[A::SAMPLES], setup);
        const std::set<const PcmSound*> fast = soundsTooFast(all, bank);
        maker.run("the same for a sound chip", samples, [&](int id) {
            int budget = INT32_MAX;
            const Ref<PcmSound> packed = bank.getVorbisSound(id, budget);
            PcmSound::packsSamples = false;
            SoundBank plain(all[A::SOUNDS], all[A::SAMPLES], setup);
            budget = INT32_MAX;
            const Ref<PcmSound> sound = packed == nullptr ? Ref<PcmSound>() : plain.getVorbisSound(id, budget);
            PcmSound::packsSamples = true;
            if (sound == nullptr) return false;
            sound->forChip(fast.count(packed.get()) != 0)->keep(media, MediaFiles::CHIP_SAMPLE, id, all[A::SAMPLES]->getGroupChecksum(id), 0);
            return true;
        });
    }
    maker.run("sound effects", groupsOf(all[A::SOUNDS]), [&](int id) {
        SoundBank bank(all[A::SOUNDS], all[A::SAMPLES], setup);
        int budget = INT32_MAX;
        return media.has(MediaFiles::EFFECT, id, all[A::SOUNDS]->getGroupChecksum(id)) || bank.getSynthSound(id, budget) != nullptr;
    });

    maker.run("tables", {0}, [&](int) {
        client->materials.prepareNoise();
        for (const float brightness : DisplayMode::EXPONENTS) client->rasteriser.setBrightness(brightness);
        return true;
    });
    std::set<int> textures;
    for (int id = 0; id < client->rasteriser.textures->count(); id++) if (client->rasteriser.textures->info(id).exists) textures.insert(id);
    maker.run("textures", textures, [&](int id) { return client->rasteriser.textures->prepareMedia(id, DisplayMode::EXPONENTS, 4); });

    for (int i = 0; i < A::COUNT; i++) {
        if (A::mediaKind(i) != MediaFiles::GROUP + i || !all[i]->isIndexReady()) continue;
        std::set<int> groups = groupsOf(all[i]);
        if (i == A::MAPS) for (const int locked : lockedGroups(all[i])) groups.erase(locked);
        maker.run(("files of archive " + std::to_string(i)).c_str(), groups, [&](int group) { return all[i]->prepareMedia(group); });
        if (i != A::MAPS) continue;
        std::set<int> locked;
        for (const int group : lockedGroups(all[i])) if (group != -1) locked.insert(group);
        maker.run("locked maps, only checked", locked, [&](int group) {
            return media.has(MediaFiles::SOUND_GROUP + i, group, all[i]->getGroupChecksum(group)) || all[i]->markSound(group);
        });
    }
    std::printf("%s: %.0f MB\n", MediaFiles::DATA, (double)media.size() / 1e6);
    if (!keyFile.empty()) {
        all[A::LOCS]->keepsFilesByPlace = true;
        client->simpleModels.isOn = true;
        media.places.open([&](const char* name, int64_t most) { return makeOwned<FileOnDisk>(folder + "/" + name, FileOnDisk::READ_WRITE, most); });
        makePlaces(*client, all[A::MAPS], keyFile);
        std::printf("%s: %.0f MB\n", PlaceFiles::DATA, (double)media.places.size() / 1e6);
    }
    if (media.wasted() > 0) std::printf("%.1f MB of it have been replaced. To be rid of them, delete %s and %s, and run this again.\n", (double)media.wasted() / 1e6, MediaFiles::DATA, MediaFiles::INDEX);
    media.close();
    return 0;
}

} // namespace

int main(int argc, char** argv) {
    if (argc != 2 && argc != 3) {
        std::fprintf(stderr, "usage: %s <folder with main_file_cache.dat2> [<the server's xteas.json>]\n", argv[0]);
        return 2;
    }
    int code = 1;
    try {
        code = run(argv[1], argc == 3 ? argv[2] : "");
    } catch (const std::exception& e) {
        std::fprintf(stderr, "rt4-media: %s\n", e.what());
    }
    std::fflush(stdout);
    rt4::quickExit(code);
}
