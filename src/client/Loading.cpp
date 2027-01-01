#include "client/Loading.h"

#include <initializer_list>
#include <string>

#include "audio/MidiPlayer.h"
#include "audio/MusicPlayer.h"
#include "cache/Js5.h"
#include "client/Archives.h"
#include "client/Client.h"
#include "config/BasTypeList.h"
#include "config/CursorTypeList.h"
#include "config/EnumTypeList.h"
#include "config/FloTypeList.h"
#include "config/FluTypeList.h"
#include "config/IdkTypeList.h"
#include "config/InvTypeList.h"
#include "config/LightTypeList.h"
#include "config/LocTypeList.h"
#include "config/MsiTypeList.h"
#include "config/NpcTypeList.h"
#include "config/ObjTypeList.h"
#include "config/ParamTypeList.h"
#include "config/Preferences.h"
#include "config/QuickChatCatTypeList.h"
#include "config/QuickChatPhraseTypeList.h"
#include "config/SeqTypeList.h"
#include "config/SpotAnimTypeList.h"
#include "config/StructTypeList.h"
#include "config/VarbitTypeList.h"
#include "config/VarpTypeList.h"
#include "core/Arithmetic.h"
#include "core/HuffmanCodec.h"
#include "core/LocalizedText.h"
#include "graphics/Flames.h"
#include "graphics/Fonts.h"
#include "graphics/Materials.h"
#include "graphics/Rasteriser.h"
#include "graphics/SoftwareFont.h"
#include "graphics/Sprites.h"
#include "graphics/TextureDetail.h"
#include "graphics/Textures.h"
#include "net/LoginManager.h"
#include "net/WorldList.h"
#include "ui/DisplayMode.h"
#include "ui/InterfaceList.h"
#include "ui/Keyboard.h"
#include "ui/MapList.h"
#include "ui/MouseRecorder.h"
#include "ui/TitleScreen.h"
#include "world/CollisionMap.h"
#include "world/Equipment.h"
#include "world/PathFinder.h"
#include "core/Owned.h"

#include "config/ConsoleProfile.h"
#include "world/User.h"

namespace rt4 {

namespace {

const Text& phrase(Phrase which) { return LocalizedText::of(which); }

const Borrowed<Js5>& archive(Client& client, Archives::Id id) { return client.archives.all[id]; }

Text percent(int part, int whole) { return Text::number(divide(part * 100, whole)) + "%"; }

// ---- the steps: each is done again every cycle until it gives true; text is what to show until then ----

bool start(Client& client, Text&) { return true; }

bool makeCollisionMaps(Client& client, Text&) {
    for (Owned<CollisionMap>& map : client.pathFinder.collisionMaps) map = makeOwned<CollisionMap>(104, 104);
    return true;
}

bool openArchives(Client& client, Text& text) {
    if (client.archives.open()) return true;
    text = phrase(Phrase::MAINLOAD30);
    return false;
}

bool loadIndexes(Client& client, Text& text) {
    const int done = client.archives.indexPercentage();
    if (done != 100) {
        if (done != 0) text = phrase(Phrase::CHECKING_FOR_UPDATES) + Text::number(done) + "%";
        return false;
    }
    client.sprites.init(archive(client, Archives::SPRITES));
    client.fonts.init(archive(client, Archives::SPRITES));
    client.titleScreen.init(archive(client, Archives::SPRITES));
    client.flames.init(archive(client, Archives::SPRITES));
    return true;
}

bool startAudio(Client& client, Text&) {
    client.startAudio();
    client.midiPlayer.init(client.musicStream, archive(client, Archives::INSTRUMENTS), archive(client, Archives::SAMPLES), archive(client, Archives::SOUNDS));
    client.musicPlayer.titleSong = archive(client, Archives::MUSIC)->getGroupId("scape main");
    return true;
}

bool fetchFonts(Client& client, Text& text) {
    const int ready = client.fonts.getReady(archive(client, Archives::SPRITES), archive(client, Archives::FONTS)), all = Fonts::TOTAL;
    if (ready >= all) return true;
    text = phrase(Phrase::MAINLOAD50) + percent(ready, all);
    return false;
}

bool fetchTitleScreen(Client& client, Text& text) {
    const int ready = client.titleScreen.getReady(archive(client, Archives::SPRITES)), all = TitleScreen::TOTAL;
    if (ready >= all) return true;
    text = phrase(Phrase::MAINLOAD60) + percent(ready, all);
    return false;
}

bool showTitleScreen(Client& client, Text&) {
    client.fonts.load(archive(client, Archives::SPRITES), archive(client, Archives::FONTS));
    client.setState(Client::LOADING);
    return true;
}

bool loadTypes(Client& client, Text& text) {
    using A = Archives;
    int total = 0;
    for (A::Id id : {A::CONFIG, A::LOCS, A::ENUMS, A::NPCS, A::ITEMS, A::SEQUENCES, A::SPOT_ANIMS, A::VARBITS, A::PHRASES, A::GLOBAL_PHRASES, A::PARTICLES}) {
        archive(client, id)->fetchAll();
        total += archive(client, id)->getPercentageComplete();
    }
    if (total < 1100) {
        text = phrase(Phrase::MAINLOAD70) + Text::number(total / 11) + "%";
        return false;
    }
    const Borrowed<Js5>&config = archive(client, A::CONFIG), &models = archive(client, A::MODELS), &sprites = archive(client, A::SPRITES);
    client.paramTypes.init(config);
    client.floTypes.init(config);
    client.fluTypes.init(config);
    client.idkTypes.init(models, config);
    client.locTypes.init(archive(client, A::LOCS), models);
    client.npcTypes.init(models, archive(client, A::NPCS));
    client.objTypes.init(archive(client, A::ITEMS), client.fonts.p11FullSoftware, models);
    client.structTypes.init(config);
    client.seqTypes.init(archive(client, A::BASES), archive(client, A::SEQUENCES), archive(client, A::SKELETONS));
    client.basTypes.init(config);
    client.spotAnimTypes.init(models, archive(client, A::SPOT_ANIMS));
    client.varbitTypes.init(archive(client, A::VARBITS));
    client.varpTypes.init(config);
    client.interfaces.init(archive(client, A::FONTS), sprites, archive(client, A::INTERFACES), models);
    client.invTypes.init(config);
    client.enumTypes.init(archive(client, A::ENUMS));
    client.quickChatPhrases.init(archive(client, A::GLOBAL_PHRASES), archive(client, A::PHRASES));
    client.quickChatCategories.init(archive(client, A::GLOBAL_PHRASES), archive(client, A::PHRASES));
    client.lightTypes.init(config);
    client.cursorTypes.init(config, sprites);
    client.msiTypes.init(config, sprites);
    client.equipment.init();
    return true;
}

bool loadSprites(Client& client, Text& text) {
    const int ready = client.sprites.getReady(archive(client, Archives::SPRITES)), all = Sprites::TOTAL;
    if (ready < all) {
        text = phrase(Phrase::MAINLOAD80) + percent(ready, all);
        return false;
    }
    client.sprites.load(archive(client, Archives::SPRITES));
    return true;
}

bool loadMaterials(Client& client, Text& text) {
    const Borrowed<Js5>& materials = archive(client, Archives::MATERIALS);
    if (!materials->fetchAll()) {
        text = phrase(Phrase::MAINLOAD90) + Text::number(materials->getPercentageComplete()) + "%";
        return false;
    }
    client.rasteriser.textures = makeOwned<Textures>(client, archive(client, Archives::TEXTURE_OPS), materials, archive(client, Archives::SPRITES), 20, !client.preferences.highDetailTextures);
    client.displayMode.useBrightness();
    return true;
}

bool prepareTextures(Client& client, Text& text) {
    if (client.textureDetail.prepare(30)) {  // not in the original
        text = Text("Preparing textures - ") + Text::number(client.textureDetail.percentage()) + "%";
        return false;
    }
    return client.flames.isReady(archive(client, Archives::SPRITES));
}

bool startRecorder(Client& client, Text&) {
    client.mouseRecorder.start();
    return true;
}

bool loadChatCodes(Client& client, Text& text) {
    const Borrowed<Js5>& binary = archive(client, Archives::BINARY);
    if (!binary->isFileReady("huffman", "")) {
        text = phrase(Phrase::MAINLOAD120) + "0%";
        return false;
    }
    client.chatCodec = makeOwned<HuffmanCodec>(binary->fetchFile("huffman", ""));
    return true;
}

bool fetchInterfaces(Client& client, Text& text) {
    const auto wait = [&text](int percentage) {
        text = phrase(Phrase::MAINLOAD130) + Text::number(percentage) + "%";
        return false;
    };
    const Borrowed<Js5>&interfaces = archive(client, Archives::INTERFACES), &scripts = archive(client, Archives::SCRIPTS), &fonts = archive(client, Archives::FONTS), &maps = archive(client, Archives::WORLD_MAPS);
    if (!interfaces->fetchAll()) return wait(interfaces->getPercentageComplete() * 3 / 4);
    if (!scripts->fetchAll()) return wait(scripts->getPercentageComplete() / 10 + 75);
    if (!fonts->fetchAll()) return wait(fonts->getPercentageComplete() / 20 + 85);
    if (!maps->isGroupReady("details")) return wait(maps->getPercentageComplete("details") / 10 + 90);
    client.maps.init(client.sprites.mapfunctions, maps);
    return true;
}

bool fetchWorlds(Client& client, Text& text) {
    if (client.archives.isWithoutServer()) {  // not in the original
        client.worlds.haveOnly(client.user.worldId);
        return true;
    }
    const int answer = client.worlds.fetch();
    if (answer == -1) text = phrase(Phrase::MAINLOAD135);
    else if (answer == 7 || answer == 9) client.fail("worldlistfull");
    else if (client.worlds.loaded) return true;
    else client.fail("worldlistio_" + std::to_string(answer));
    return false;
}

bool discardNames(Client& client, Text&) {
    client.login.loginScreenId = archive(client, Archives::INTERFACES)->getGroupId("loginscreen");
    archive(client, Archives::MAPS)->discardNames(false);
    for (Archives::Id id : {Archives::MUSIC, Archives::SPRITES, Archives::FONTS, Archives::BINARY, Archives::INTERFACES}) archive(client, id)->discardNames(true);
    client.loading.isDone = true;
    return true;
}

// Until the title screen is there, the settings are the safe ones: they may be why it never is.
bool useDisplayMode(Client& client, Text&) {
    if (!ConsoleProfile::isSd()) client.materials.prepareNoise();
    if (client.preferences.safeMode) {
        client.preferences.nextAntiAliasingMode = 0;
        client.preferences.antiAliasingMode = 0;
        client.preferences.windowMode = 0;
        client.preferences.buildArea = 0;
    }
    client.preferences.safeMode = true;
    client.preferences.write();
    client.displayMode.setWindowMode(false, client.preferences.windowMode, -1, -1);
    return true;
}

bool openTitleScreen(Client& client, Text&) {
    client.titleScreen.open();
    return false;
}

const Phrase SAME = Phrase::COUNT;  // leaves the last text

const struct {
    bool (*isDone)(Client& client, Text& text);
    int waiting, done;  // percentages
    Phrase text;        // when it is done
} STEPS[] = {
    {start, 5, 5, Phrase::MAINLOAD0B},
    {makeCollisionMaps, 10, 10, Phrase::MAINLOAD10B},
    {openArchives, 12, 15, Phrase::MAINLOAD30B},
    {loadIndexes, 20, 20, Phrase::MAINLOAD40B},
    {startAudio, 30, 30, Phrase::MAINLOAD45B},
    {fetchFonts, 35, 35, Phrase::MAINLOAD50B},
    {fetchTitleScreen, 40, 40, Phrase::MAINLOAD60B},
    {showTitleScreen, 45, 45, Phrase::MAINLOAD65B},
    {loadTypes, 50, 50, Phrase::MAINLOAD70B},
    {loadSprites, 60, 60, Phrase::MAINLOAD80B},
    {loadMaterials, 70, 70, Phrase::MAINLOAD90B},
    {prepareTextures, 70, 70, SAME},
    {startRecorder, 75, 75, Phrase::MAINLOAD110B},
    {loadChatCodes, 80, 80, Phrase::MAINLOAD120B},
    {fetchInterfaces, 85, 95, Phrase::MAINLOAD130B},
    {fetchWorlds, 95, 96, Phrase::MAINLOAD135B},
    {discardNames, 97, 97, Phrase::MAINLOAD140},
    {useDisplayMode, 100, 100, Phrase::MAINLOAD150B},
    {openTitleScreen, 100, 100, SAME},
};

} // namespace

struct Loading::Hidden {
    int step = 0;
};

namespace {

typedef Loading::Hidden Hidden;

} // namespace

Loading::Loading(Client& client) : client_(client), hidden(new Hidden()) {}
Loading::~Loading() = default;

void Loading::update() {
    Hidden& my = *hidden;
    while (!client_.preferences.safeMode && client_.keyboard.nextKey()) client_.preferences.safeMode = client_.keyboard.keyChar == 's' || client_.keyboard.keyChar == 'S';
    const auto& step = STEPS[my.step];
    const bool isStepDone = step.isDone(client_, text);
    percentage = isStepDone ? step.done : step.waiting;
    if (!isStepDone) return;
    if (step.text != SAME) text = phrase(step.text);
    my.step++;
}

} // namespace rt4
