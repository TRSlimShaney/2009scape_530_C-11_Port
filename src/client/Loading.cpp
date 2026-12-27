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

namespace rt4 {

namespace {

const Text& phrase(Phrase which) { return LocalizedText::of(which); }

const Borrowed<Js5>& archive(Archives::Id id) { return theClient().archives.all[id]; }

Text percent(int part, int whole) { return Text::number(divide(part * 100, whole)) + "%"; }

// ---- the steps: each is done again every cycle until it gives true; text is what to show until then ----

bool start(Text&) { return true; }

bool makeCollisionMaps(Text&) {
    for (Owned<CollisionMap>& map : theClient().pathFinder.collisionMaps) map = makeOwned<CollisionMap>(104, 104);
    return true;
}

bool openArchives(Text& text) {
    if (theClient().archives.open()) return true;
    text = phrase(Phrase::MAINLOAD30);
    return false;
}

bool loadIndexes(Text& text) {
    const int done = theClient().archives.indexPercentage();
    if (done != 100) {
        if (done != 0) text = phrase(Phrase::CHECKING_FOR_UPDATES) + Text::number(done) + "%";
        return false;
    }
    theClient().sprites.init(archive(Archives::SPRITES));
    theClient().fonts.init(archive(Archives::SPRITES));
    theClient().titleScreen.init(archive(Archives::SPRITES));
    theClient().flames.init(archive(Archives::SPRITES));
    return true;
}

bool startAudio(Text&) {
    theClient().startAudio();
    theClient().midiPlayer.init(theClient().musicStream, archive(Archives::INSTRUMENTS), archive(Archives::SAMPLES), archive(Archives::SOUNDS));
    theClient().musicPlayer.titleSong = archive(Archives::MUSIC)->getGroupId("scape main");
    return true;
}

bool fetchFonts(Text& text) {
    const int ready = theClient().fonts.getReady(archive(Archives::SPRITES), archive(Archives::FONTS)), all = Fonts::TOTAL;
    if (ready >= all) return true;
    text = phrase(Phrase::MAINLOAD50) + percent(ready, all);
    return false;
}

bool fetchTitleScreen(Text& text) {
    const int ready = theClient().titleScreen.getReady(archive(Archives::SPRITES)), all = TitleScreen::TOTAL;
    if (ready >= all) return true;
    text = phrase(Phrase::MAINLOAD60) + percent(ready, all);
    return false;
}

bool showTitleScreen(Text&) {
    theClient().fonts.load(archive(Archives::SPRITES), archive(Archives::FONTS));
    theClient().setState(Client::LOADING);
    return true;
}

bool loadTypes(Text& text) {
    using A = Archives;
    int total = 0;
    for (A::Id id : {A::CONFIG, A::LOCS, A::ENUMS, A::NPCS, A::ITEMS, A::SEQUENCES, A::SPOT_ANIMS, A::VARBITS, A::PHRASES, A::GLOBAL_PHRASES, A::PARTICLES}) {
        archive(id)->fetchAll();
        total += archive(id)->getPercentageComplete();
    }
    if (total < 1100) {
        text = phrase(Phrase::MAINLOAD70) + Text::number(total / 11) + "%";
        return false;
    }
    const Borrowed<Js5>&config = archive(A::CONFIG), &models = archive(A::MODELS), &sprites = archive(A::SPRITES);
    theClient().paramTypes.init(config);
    theClient().floTypes.init(config);
    theClient().fluTypes.init(config);
    theClient().idkTypes.init(models, config);
    theClient().locTypes.init(archive(A::LOCS), models);
    theClient().npcTypes.init(models, archive(A::NPCS));
    theClient().objTypes.init(archive(A::ITEMS), theClient().fonts.p11FullSoftware, models);
    theClient().structTypes.init(config);
    theClient().seqTypes.init(archive(A::BASES), archive(A::SEQUENCES), archive(A::SKELETONS));
    theClient().basTypes.init(config);
    theClient().spotAnimTypes.init(models, archive(A::SPOT_ANIMS));
    theClient().varbitTypes.init(archive(A::VARBITS));
    theClient().varpTypes.init(config);
    theClient().interfaces.init(archive(A::FONTS), sprites, archive(A::INTERFACES), models);
    theClient().invTypes.init(config);
    theClient().enumTypes.init(archive(A::ENUMS));
    theClient().quickChatPhrases.init(archive(A::GLOBAL_PHRASES), archive(A::PHRASES));
    theClient().quickChatCategories.init(archive(A::GLOBAL_PHRASES), archive(A::PHRASES));
    theClient().lightTypes.init(config);
    theClient().cursorTypes.init(config, sprites);
    theClient().msiTypes.init(config, sprites);
    theClient().equipment.init();
    return true;
}

bool loadSprites(Text& text) {
    const int ready = theClient().sprites.getReady(archive(Archives::SPRITES)), all = Sprites::TOTAL;
    if (ready < all) {
        text = phrase(Phrase::MAINLOAD80) + percent(ready, all);
        return false;
    }
    theClient().sprites.load(archive(Archives::SPRITES));
    return true;
}

bool loadMaterials(Text& text) {
    const Borrowed<Js5>& materials = archive(Archives::MATERIALS);
    if (!materials->fetchAll()) {
        text = phrase(Phrase::MAINLOAD90) + Text::number(materials->getPercentageComplete()) + "%";
        return false;
    }
    theClient().rasteriser.textures = makeOwned<Textures>(archive(Archives::TEXTURE_OPS), materials, archive(Archives::SPRITES), 20, !theClient().preferences.highDetailTextures);
    theClient().displayMode.useBrightness();
    return true;
}

bool prepareTextures(Text& text) {
    if (theClient().textureDetail.prepare(30)) {  // not in the original
        text = Text("Preparing textures - ") + Text::number(theClient().textureDetail.percentage()) + "%";
        return false;
    }
    return theClient().flames.isReady(archive(Archives::SPRITES));
}

bool startRecorder(Text&) {
    theClient().mouseRecorder.start();
    return true;
}

bool loadChatCodes(Text& text) {
    const Borrowed<Js5>& binary = archive(Archives::BINARY);
    if (!binary->isFileReady("huffman", "")) {
        text = phrase(Phrase::MAINLOAD120) + "0%";
        return false;
    }
    theClient().chatCodec = makeOwned<HuffmanCodec>(binary->fetchFile("huffman", ""));
    return true;
}

bool fetchInterfaces(Text& text) {
    const auto wait = [&text](int percentage) {
        text = phrase(Phrase::MAINLOAD130) + Text::number(percentage) + "%";
        return false;
    };
    const Borrowed<Js5>&interfaces = archive(Archives::INTERFACES), &scripts = archive(Archives::SCRIPTS), &fonts = archive(Archives::FONTS), &maps = archive(Archives::WORLD_MAPS);
    if (!interfaces->fetchAll()) return wait(interfaces->getPercentageComplete() * 3 / 4);
    if (!scripts->fetchAll()) return wait(scripts->getPercentageComplete() / 10 + 75);
    if (!fonts->fetchAll()) return wait(fonts->getPercentageComplete() / 20 + 85);
    if (!maps->isGroupReady("details")) return wait(maps->getPercentageComplete("details") / 10 + 90);
    theClient().maps.init(theClient().sprites.mapfunctions, maps);
    return true;
}

bool fetchWorlds(Text& text) {
    const int answer = theClient().worlds.fetch();
    if (answer == -1) text = phrase(Phrase::MAINLOAD135);
    else if (answer == 7 || answer == 9) theClient().fail("worldlistfull");
    else if (theClient().worlds.loaded) return true;
    else theClient().fail("worldlistio_" + std::to_string(answer));
    return false;
}

bool discardNames(Text&) {
    theClient().login.loginScreenId = archive(Archives::INTERFACES)->getGroupId("loginscreen");
    archive(Archives::MAPS)->discardNames(false);
    for (Archives::Id id : {Archives::MUSIC, Archives::SPRITES, Archives::FONTS, Archives::BINARY, Archives::INTERFACES}) archive(id)->discardNames(true);
    theClient().loading.isDone = true;
    return true;
}

// Until the title screen is there, the settings are the safe ones: they may be why it never is.
bool useDisplayMode(Text&) {
    theClient().materials.prepareNoise();
    if (theClient().preferences.safeMode) {
        theClient().preferences.nextAntiAliasingMode = 0;
        theClient().preferences.antiAliasingMode = 0;
        theClient().preferences.windowMode = 0;
        theClient().preferences.buildArea = 0;
    }
    theClient().preferences.safeMode = true;
    theClient().preferences.write();
    theClient().displayMode.setWindowMode(false, theClient().preferences.windowMode, -1, -1);
    return true;
}

bool openTitleScreen(Text&) {
    theClient().titleScreen.open();
    return false;
}

const Phrase SAME = Phrase::COUNT;  // leaves the last text

const struct {
    bool (*isDone)(Text& text);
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

Loading::Loading() : hidden(new Hidden()) {}
Loading::~Loading() = default;

void Loading::update() {
    Hidden& my = *hidden;
    while (!theClient().preferences.safeMode && theClient().keyboard.nextKey()) theClient().preferences.safeMode = theClient().keyboard.keyChar == 's' || theClient().keyboard.keyChar == 'S';
    const auto& step = STEPS[my.step];
    const bool isStepDone = step.isDone(text);
    percentage = isStepDone ? step.done : step.waiting;
    if (!isStepDone) return;
    if (step.text != SAME) text = phrase(step.text);
    my.step++;
}

} // namespace rt4
