// Damaged caches: every kind of file is read from archives in which some of the groups are damaged. A file may
// be turned down with an Error, but nothing may get as far as the checks of RT4_CHECKED. What the client does
// with those that are not turned down is up to test_scene --damage-cache.
//
//   test_damage <cache dir> <seed> <rounds>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <map>
#include <string>
#include <vector>

#include "../support/TheClient.h"
#include "../support/Damage.h"
#include "cache/DiskCache.h"
#include "audio/MidiInstrument.h"
#include "audio/MidiPcmStream.h"
#include "audio/PcmSound.h"
#include "audio/Song.h"
#include "audio/SoundBank.h"
#include "audio/SynthSound.h"
#include "audio/VorbisSetup.h"
#include "audio/VorbisSound.h"
#include "cache/Js5.h"
#include "client/Archives.h"
#include "config/BasType.h"
#include "config/BasTypeList.h"
#include "config/CursorType.h"
#include "config/CursorTypeList.h"
#include "config/EnumType.h"
#include "config/EnumTypeList.h"
#include "config/FloType.h"
#include "config/FloTypeList.h"
#include "config/FluType.h"
#include "config/FluTypeList.h"
#include "config/IdkType.h"
#include "config/IdkTypeList.h"
#include "config/InvType.h"
#include "config/InvTypeList.h"
#include "config/LightType.h"
#include "config/LightTypeList.h"
#include "config/LocType.h"
#include "config/LocTypeList.h"
#include "config/MsiType.h"
#include "config/MsiTypeList.h"
#include "config/NpcType.h"
#include "config/NpcTypeList.h"
#include "config/ObjType.h"
#include "config/ObjTypeList.h"
#include "config/ParamType.h"
#include "config/ParamTypeList.h"
#include "config/QuickChatCatType.h"
#include "config/QuickChatCatTypeList.h"
#include "config/QuickChatPhraseType.h"
#include "config/QuickChatPhraseTypeList.h"
#include "config/SeqType.h"
#include "config/SeqTypeList.h"
#include "config/SpotAnimType.h"
#include "config/SpotAnimTypeList.h"
#include "config/StructType.h"
#include "config/StructTypeList.h"
#include "config/VarbitType.h"
#include "config/VarbitTypeList.h"
#include "config/VarpType.h"
#include "config/VarpTypeList.h"
#include "core/HuffmanCodec.h"
#include "core/LocalizedText.h"
#include "core/QuickExit.h"
#include "graphics/AnimFrameset.h"
#include "graphics/Fonts.h"
#include "graphics/RawModel.h"
#include "graphics/SpriteFile.h"
#include "graphics/Sprites.h"
#include "graphics/SoftwareFont.h"
#include "graphics/SoftwareIndexedSprite.h"
#include "graphics/SoftwareSprite.h"
#include "graphics/Textures.h"
#include "script/ClientScript.h"
#include "script/ClientScriptList.h"
#include "ui/Component.h"
#include "ui/InterfaceLayout.h"
#include "ui/InterfaceList.h"

using namespace rt4;

namespace {

DiskCache diskCache;
int failures = 0, read = 0;
std::map<std::string, int> errors;
std::string where;

void attempt(const std::string& name, const std::function<void()>& job) {
    const int missed = missedChecks();
    read++;
    try {
        job();
    } catch (const Error& error) {
        errors[name.substr(0, name.find(' ')) + ": " + error.what()]++;
    }
    // (whatever isn't an Error gets past where the client catches them)
    catch (const std::exception& error) {
        noteMissedCheck();
        std::printf("NOT AN ERROR: %s\n", error.what());
    }
    if (missedChecks() != missed) {
        failures++;
        std::printf("MISSED %s, %s\n", where.c_str(), name.c_str());
    }
}

// So many files or groups of an archive, picked at random
void some(const char* name, int count, int highest, Random& random, const std::function<void(int)>& job) {
    if (highest <= 0) return;
    for (int i = 0; i < count; i++) {
        const int id = random.nextInt(highest);
        attempt(std::string(name) + " " + std::to_string(id), [&] { job(id); });
    }
}

template <typename List>
void someOf(const char* name, int count, int highest, Random& random, List get) {
    some(name, count, highest, random, [&](int id) { get(id); });
}

void damagedCache(int64_t seed) {
    where = "round " + std::to_string(seed);
    Random random(seed);
    diskCache.closeArchives();
    Borrowed<Js5> a[29];
    for (int i = 0; i < 29; i++) {
        a[i] = diskCache.archive<DamagedProvider>(i, seed, 2);
        if (i < Archives::COUNT) theClient().archives.all[i] = a[i];
    }
    attempt("lists", [&] {
        theClient().paramTypes.init(a[2]);
        theClient().floTypes.init(a[2]);
        theClient().fluTypes.init(a[2]);
        theClient().idkTypes.init(a[7], a[2]);
        theClient().locTypes.init(a[16], a[7]);
        theClient().npcTypes.init(a[7], a[18]);
        theClient().objTypes.init(a[19], nullptr, a[7]);
        theClient().structTypes.init(a[2]);
        theClient().seqTypes.init(a[1], a[20], a[0]);
        theClient().basTypes.init(a[2]);
        theClient().spotAnimTypes.init(a[7], a[21]);
        theClient().varbitTypes.init(a[22]);
        theClient().varpTypes.init(a[2]);
        theClient().invTypes.init(a[2]);
        theClient().enumTypes.init(a[17]);
        theClient().quickChatPhrases.init(a[25], a[24]);
        theClient().quickChatCategories.init(a[25], a[24]);
        theClient().lightTypes.init(a[2]);
        theClient().cursorTypes.init(a[2], a[8]);
        theClient().msiTypes.init(a[2], a[8]);
        theClient().interfaces.init(a[13], a[8], a[3], a[7]);
    });
    const auto files = [&](int archive, int group) { return a[archive]->getGroupCapacity(group); };
    const auto all = [&](int archive, int shift) { return a[archive]->capacity() << shift; };
    someOf("param", 60, files(2, 11), random, [](int id) { return theClient().paramTypes.get(id); });
    someOf("flo", 60, files(2, 4), random, [](int id) { return theClient().floTypes.get(id); });
    someOf("flu", 60, files(2, 1), random, [](int id) { return theClient().fluTypes.get(id); });
    someOf("idk", 60, files(2, 3), random, [](int id) { return theClient().idkTypes.get(id); });
    someOf("loc", 300, all(16, 8), random, [](int id) { return theClient().locTypes.get(id); });
    someOf("npc", 300, all(18, 7), random, [](int id) { return theClient().npcTypes.get(id); });
    someOf("obj", 300, all(19, 8), random, [](int id) { return theClient().objTypes.get(id); });
    someOf("struct", 60, files(2, 26), random, [](int id) { return theClient().structTypes.get(id); });
    someOf("seq", 300, all(20, 7), random, [](int id) { return theClient().seqTypes.get(id); });
    someOf("bas", 100, files(2, 32), random, [](int id) { return theClient().basTypes.get(id); });
    someOf("spotanim", 100, all(21, 8), random, [](int id) { return theClient().spotAnimTypes.get(id); });
    someOf("varbit", 60, all(22, 10), random, [](int id) { return theClient().varbitTypes.get(id); });
    someOf("varp", 60, files(2, 16), random, [](int id) { return theClient().varpTypes.get(id); });
    someOf("inv", 60, files(2, 5), random, [](int id) { return theClient().invTypes.get(id); });
    someOf("enum", 100, all(17, 8), random, [](int id) { return theClient().enumTypes.get(id); });
    someOf("phrase", 60, files(24, 1), random, [](int id) { return theClient().quickChatPhrases.get(id); });
    someOf("category", 60, files(24, 0), random, [](int id) { return theClient().quickChatCategories.get(id); });
    someOf("light", 30, files(2, 31), random, [](int id) { return theClient().lightTypes.get(id); });
    someOf("cursor", 30, files(2, 33), random, [](int id) { return theClient().cursorTypes.get(id); });
    someOf("msi", 30, files(2, 34), random, [](int id) { return theClient().msiTypes.get(id); });

    some("model", 150, a[7]->capacity(), random, [&](int id) { RawModel::create(a[7], id); });
    some("frames", 60, a[0]->capacity(), random, [](int id) { theClient().seqTypes.getAnimFrameset(id << 16, SeqType()); });
    some("sprite", 60, a[8]->capacity(), random, [&](int id) { SpriteFile(a[8], id).softwareSprites(); });
    some("indexed", 60, a[8]->capacity(), random, [&](int id) { SpriteFile::byId(a[8], id).softwareIndexedSprites(); });
    attempt("textures", [&] {
        const Owned<Textures> textures = makeOwned<Textures>(theClient(), a[9], a[26], a[8], 20, random.nextInt(2) == 0);
        some("texture", 15, a[9]->capacity(), random, [&](int id) { textures->getPixels(id); });
    });
    attempt("fonts", [&] {
        theClient().sprites.init(a[8]);
        theClient().fonts.init(a[8]);
        theClient().fonts.load(a[8], a[13]);
        theClient().sprites.load(a[8]);
    });
    attempt("huffman", [&] { HuffmanCodec(a[10]->fetchFile("huffman", "")); });
    theClient().scripts.scripts.clear();
    some("script", 200, a[12]->capacity(), random, [](int id) { theClient().scripts.decode(id); });
    some("interface", 30, a[3]->capacity(), random, [](int id) {
        theClient().interfaces.load(id);
        theClient().interfaces.topLevelInterface = id;
        InterfaceLayout::fitAll(theClient(), false);
    });
    theClient().interfaces.topLevelInterface = -1;

    Owned<VorbisSetup> vorbisSetup;
    some("vorbis", 8, a[14]->capacity(), random, [&](int id) {
        if (const Owned<VorbisSound> sound = VorbisSound::create(a[14], vorbisSetup, id, 0)) sound->toPcmSound();
    });
    some("synth", 40, a[4]->capacity(), random, [&](int id) {
        if (const Owned<SynthSound> sound = SynthSound::create(a[4], id, 0)) sound->toPcmSound();
    });
    some("instrument", 40, a[15]->capacity(), random, [&](int id) { MidiInstrument::load(a[15], id); });
    some("song", 1, a[6]->capacity(), random, [&](int id) {
        const Owned<Song> song = Song::create(a[6], id, 0);
        if (song == nullptr) return;
        const Ref<MidiPcmStream> stream = makeRef<MidiPcmStream>();
        SoundBank bank(a[4], a[14], vorbisSetup);
        for (int tries = 0; !stream->loadInstruments(*song, a[15], bank); tries++) if (tries > 100) return;
        stream->setVolume(255);
        stream->playSong(*song);
        Array<int> samples(256);
        for (int i = 0; i < 300; i++) stream->read(samples, 0, 256);
    });
}

// Damage that random numbers seldom find
bool isRefused(const char* name, const std::function<void()>& job) {
    try {
        job();
    } catch (const Error&) {
        return true;
    }
    std::printf("MISSED %s\n", name);
    failures++;
    return false;
}

void knownDamage() {
    for (const int part : {BasType::PARTS, 15, 255}) {
        isRefused("a part that a body doesn't have", [part] {
            Array<int8_t> data(15);
            data.at(0) = 27;
            data.at(1) = (int8_t)part;
            Buffer buffer(data);
            BasType().decode(buffer);
        });
        isRefused("the number of such a part", [part] { BasType::partIndex(part); });
    }
    isRefused("codes for more letters than there are", [] { HuffmanCodec(Array<int8_t>(257)); });
}

} // namespace

int main(int argc, char** argv) {
    if (argc < 4) {
        std::fprintf(stderr, "usage: test_damage <cache dir> <seed> <rounds>\n");
        return 2;
    }
    beginDamageTest();
    LocalizedText::setLanguage(0);
    setUpClient();
    diskCache.open(argv[1]);
    knownDamage();
    const int seed = std::atoi(argv[2]), rounds = std::atoi(argv[3]);
    for (int i = 0; i < rounds; i++) {
        damagedCache(seed + i);
        std::printf("%s\n", where.c_str());
        std::fflush(stdout);
    }
    int refused = 0;
    for (const auto& error : errors) {
        refused += error.second;
        if (std::getenv("RT4_ALL_ERRORS") != nullptr) std::printf("%5d %s\n", error.second, error.first.c_str());
    }
    std::printf("%d rounds, %d files read, %d turned down, %d missed\n", rounds, read, refused, failures);
    std::fflush(stdout);
    quickExit(failures == 0 ? 0 : 1);
}
