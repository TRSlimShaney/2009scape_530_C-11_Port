// Makes what a console would take too long for, ahead of the game: the simpler models (graphics/SimpleModels.h).
//
//   rt4-media <folder with main_file_cache.dat2>
//
// They are put beside the game's files, to be copied with them to the console's hard drive. Those that are up to date are
// left as they are, so that after a change of the game's files only a few are made.
#include <cstdio>
#include <exception>
#include <functional>
#include <set>
#include <string>

#include "cache/DiskCache.h"
#include "client/Client.h"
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
#include "graphics/SimpleModels.h"
#include "graphics/SoftwareFont.h"

namespace {

using namespace rt4;

// The models of all that moves
std::set<int> wantedModels(Client& client, Js5& npcs, Js5& items) {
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

int run(const std::string& folder) {
    LocalizedText::setLanguage(0);
    DiskCache files;
    files.open(folder);
    const Borrowed<Js5> config = files.archive(2), models = files.archive(7), scenery = files.archive(16), npcs = files.archive(18), items = files.archive(19);
    const Owned<Client> client = makeOwned<Client>();
    client->idkTypes.init(models, config);
    client->locTypes.init(scenery, models);
    client->npcTypes.init(models, npcs);
    client->objTypes.init(items, nullptr, models);
    SimpleModels& simple = client->simpleModels;
    simple.open([&](const char* name) { return makeOwned<FileOnDisk>(folder + "/" + name, FileOnDisk::READ_WRITE, SimpleModels::MOST); });
    const struct { SimpleModel::Detail detail; const char* what; std::set<int> models; } SETS[] = {
        {SimpleModel::CLOSE_BY, "people and animals close by", wantedModels(*client, npcs, items)},
        {SimpleModel::FAR_AWAY, "people and animals far away", wantedModels(*client, npcs, items)},
        {SimpleModel::SCENERY, "scenery", sceneryModels(*client, scenery)}};
    for (const auto& set : SETS) {
        const int before = simple.made;
        int missing = 0;
        for (const int id : set.models) if (!simple.has(models, id, set.detail) && !simple.make(models, id, set.detail)) missing++;
        const int all = (int)set.models.size(), made = simple.made - before;
        std::printf("%s: %d models, %d made, %d up to date, %d not in the game's files\n", set.what, all, made, all - made - missing, missing);
        std::fflush(stdout);
    }
    simple.close();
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
