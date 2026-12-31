// Makes what a console would take too long for, ahead of the game (cache/MediaFiles.h).
//
//   rt4-media <folder with main_file_cache.dat2>
//
// It is put beside the game's files, to be copied with them to the console's hard drive. What is up to date is left as it
// is, so that after a change of the game's files little is made.
#include <cstdio>
#include <exception>
#include <functional>
#include <set>
#include <string>

#include "audio/SoundBank.h"
#include "audio/VorbisSetup.h"
#include "audio/VorbisSound.h"
#include "cache/DiskCache.h"
#include "cache/MediaFiles.h"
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

// The models of what stands by itself
std::set<int> sceneryModels(Client& client, Js5& scenery) {
    std::set<int> all;
    for (int group = 0; group < scenery.capacity(); group++) {
        for (const int file : scenery.getFileIds(group)) {
            const Ref<LocType> type = client.locTypes.get(group * 256 + file);
            for (int i = 0; i < type->models.length(); i++) {
                if (type->mayBeSimple(type->shapes.empty() ? (int)LocType::CENTREPIECE_STRAIGHT : type->shapes[i])) all.insert(type->models[i] & 0xFFFF);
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

std::set<int> groupsOf(Js5& archive) {
    std::set<int> all;
    for (int group = 0; group < archive.capacity(); group++) if (archive.getGroupCapacity(group) > 0) all.insert(group);
    return all;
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

int run(const std::string& folder) {
    typedef Archives A;
    LocalizedText::setLanguage(0);
    ConsoleProfile::turn(true);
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
    maker.run("freestanding scenery", sceneryModels(*client, all[A::LOCS]), makeSimple(SimpleModel::SCENERY));

    Owned<VorbisSetup> setup;
    std::set<int> samples = groupsOf(all[A::SAMPLES]);
    samples.erase(0);  // what they have in common
    maker.run("instruments' samples", samples, [&](int id) {
        SoundBank bank(all[A::SOUNDS], all[A::SAMPLES], setup);
        int budget = INT32_MAX;
        return media.has(MediaFiles::SAMPLE, id, all[A::SAMPLES]->getGroupChecksum(id)) || bank.getVorbisSound(id, budget) != nullptr;
    });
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
    if (media.wasted() > 0) std::printf("%.1f MB of it have been replaced. To be rid of them, delete %s and %s, and run this again.\n", (double)media.wasted() / 1e6, MediaFiles::DATA, MediaFiles::INDEX);
    media.close();
    return 0;
}

} // namespace

int main(int argc, char** argv) {
    if (argc != 2) {
        std::fprintf(stderr, "usage: %s <folder with main_file_cache.dat2>\n", argv[0]);
        return 2;
    }
    int code = 1;
    try {
        code = run(argv[1]);
    } catch (const std::exception& e) {
        std::fprintf(stderr, "rt4-media: %s\n", e.what());
    }
    std::fflush(stdout);
    rt4::quickExit(code);
}
