#include "rt4/client.h"

#include "platform/Platform.h"
#include "platform/Smaa.h"

#include "rt4/AudioChannel.h"
#include "rt4/BasTypeList.h"
#include "rt4/Buffer.h"
#include "rt4/BufferedFile.h"
#include "rt4/BufferedSocket.h"
#include "rt4/Cache.h"
#include "rt4/Camera.h"
#include "rt4/ChangeLocRequest.h"
#include "rt4/Chat.h"
#include "rt4/Cheat.h"
#include "rt4/ClanChat.h"
#include "rt4/ClanMember.h"
#include "rt4/ClientProt.h"
#include "rt4/ClientScriptList.h"
#include "rt4/CollisionMap.h"
#include "rt4/Component.h"
#include "rt4/ComponentPointer.h"
#include "rt4/CreateManager.h"
#include "rt4/Cs1ScriptRunner.h"
#include "rt4/CursorTypeList.h"
#include "rt4/DeadClass.h"
#include "rt4/DelayedStateChange.h"
#include "rt4/DisplayMode.h"
#include "rt4/EnumTypeList.h"
#include "rt4/Equipment.h"
#include "rt4/FileOnDisk.h"
#include "rt4/Flames.h"
#include "rt4/FloTypeList.h"
#include "rt4/FluTypeList.h"
#include "rt4/FogManager.h"
#include "rt4/Font.h"
#include "rt4/FontMetricsList.h"
#include "rt4/Fonts.h"
#include "rt4/FrameBuffer.h"
#include "rt4/FriendsList.h"
#include "rt4/GameShell.h"
#include "rt4/GlCleaner.h"
#include "rt4/GlModel.h"
#include "rt4/GlRenderer.h"
#include "rt4/GlobalConfig.h"
#include "rt4/GlobalJsonConfig.h"
#include "rt4/HashTable.h"
#include "rt4/HintArrowManager.h"
#include "rt4/HitBarList.h"
#include "rt4/HookRequest.h"
#include "rt4/HuffmanCodec.h"
#include "rt4/IdkTypeList.h"
#include "rt4/InterfaceList.h"
#include "rt4/Inv.h"
#include "rt4/InvTypeList.h"
#include "rt4/JagString.h"
#include "rt4/Js5.h"
#include "rt4/Js5CacheQueue.h"
#include "rt4/Js5CachedResourceProvider.h"
#include "rt4/Js5GlTextureProvider.h"
#include "rt4/Js5MasterIndex.h"
#include "rt4/Js5NetQueue.h"
#include "rt4/Js5QuickChatCommandDecoder.h"
#include "rt4/Keyboard.h"
#include "rt4/LangUtils.h"
#include "rt4/Light.h"
#include "rt4/LightTypeList.h"
#include "rt4/LightingManager.h"
#include "rt4/LinkedList.h"
#include "rt4/LoadingBar.h"
#include "rt4/LoadingBarAwt.h"
#include "rt4/LocEntity.h"
#include "rt4/LocType.h"
#include "rt4/LocTypeList.h"
#include "rt4/LocalizedText.h"
#include "rt4/LoginManager.h"
#include "rt4/LruHashTable.h"
#include "rt4/MapList.h"
#include "rt4/MapMarker.h"
#include "rt4/MaterialManager.h"
#include "rt4/MidiPcmStream.h"
#include "rt4/MidiPlayer.h"
#include "rt4/MiniMap.h"
#include "rt4/MiniMenu.h"
#include "rt4/MixerPcmStream.h"
#include "rt4/MonotonicClock.h"
#include "rt4/Mouse.h"
#include "rt4/MouseRecorder.h"
#include "rt4/MouseWheel.h"
#include "rt4/MsiTypeList.h"
#include "rt4/MusicPlayer.h"
#include "rt4/Node.h"
#include "rt4/Npc.h"
#include "rt4/NpcList.h"
#include "rt4/NpcType.h"
#include "rt4/NpcTypeList.h"
#include "rt4/ObjTypeList.h"
#include "rt4/Packet.h"
#include "rt4/ParamTypeList.h"
#include "rt4/ParticleSystem.h"
#include "rt4/PathFinder.h"
#include "rt4/PathingEntity.h"
#include "rt4/PcmResampler.h"
#include "rt4/PcmStream.h"
#include "rt4/Player.h"
#include "rt4/PlayerAppearance.h"
#include "rt4/PlayerList.h"
#include "rt4/PlayerSkillXpTable.h"
#include "rt4/PadFocus.h"
#include "rt4/PadSettings.h"
#include "rt4/PortMenu.h"
#include "rt4/ServerList.h"
#include "rt4/TextureDetail.h"
#include "rt4/Preferences.h"
#include "rt4/PrivilegedRequest.h"
#include "rt4/Protocol.h"
#include "rt4/QuickChatCatTypeList.h"
#include "rt4/QuickChatCommandDecoder.h"
#include "rt4/QuickChatPhraseTypeList.h"
#include "rt4/Rasteriser.h"
#include "rt4/ReflectionCheck.h"
#include "rt4/SceneGraph.h"
#include "rt4/ScriptRunner.h"
#include "rt4/SeqTypeList.h"
#include "rt4/ShadowManager.h"
#include "rt4/ShadowModelList.h"
#include "rt4/SignLink.h"
#include "rt4/SmaaMenu.h"
#include "rt4/SoftLruHashTable.h"
#include "rt4/SoftwareFont.h"
#include "rt4/SoftwareRaster.h"
#include "rt4/SoftwareSprite.h"
#include "rt4/SoundPlayer.h"
#include "rt4/SpotAnimTypeList.h"
#include "rt4/Sprite.h"
#include "rt4/Sprites.h"
#include "rt4/StockMarketManager.h"
#include "rt4/StockMarketOffer.h"
#include "rt4/StructTypeList.h"
#include "rt4/TextureProvider.h"
#include "rt4/TitleScreen.h"
#include "rt4/TracingException.h"
#include "rt4/VarbitTypeList.h"
#include "rt4/VarcDomain.h"
#include "rt4/VarpDomain.h"
#include "rt4/VarpTypeList.h"
#include "rt4/WordPack.h"
#include "rt4/WorldList.h"
#include "rt4/WorldMap.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

jvm::JArray<jvm::Ref<BufferedFile> > client::cacheIndexes;
jvm::JArray<jvm::Ref<Js5CachedResourceProvider> > client::js5Providers;
jvm::Ref<jvm::JRandom> client::aRandom1;
jvm::JArray<int> client::JS5_ARCHIVE_WEIGHTS;
jvm::Ref<JagString> client::LOADING_PERCENT_PREFIX;
jvm::Ref<JagString> client::SETTINGS;
jvm::Ref<JagString> client::LOGINSCREEN;
jvm::Ref<JagString> client::ZERO_PERCENT;
jvm::Ref<JagString> client::HUFFMAN_GROUP;
jvm::Ref<JagString> client::DETAILS;
jvm::Ref<JagString> client::BROWSER_REFRESH_CMD;
jvm::Ref<JagString> client::BROWSER_SHOW_AD_CMD;
jvm::Ref<JagString> client::TITLE_SONG;
jvm::Ref<JagString> client::DEFAULT_STATUS_TEXT;
jvm::Ref<JagString> client::mainLoadSecondaryText;
jvm::Ref<Js5> client::js5Archive23;
int client::worldListId = 1;
int client::modeWhere = 0;
int client::modeWhat = 0;
bool client::advertSuppressed = false;
int client::language = 0;
bool client::javaScript = false;
bool client::objectTag = false;
int client::game = 0;
int client::country;
bool client::haveIe6 = false;
int client::affiliate = 0;
jvm::Ref<JagString> client::settings;
jvm::Ref<client> client::instance;
jvm::Ref<AudioChannel> client::musicChannel;
jvm::Ref<MouseWheel> client::mouseWheel;
jvm::Ref<AudioChannel> client::soundChannel;
jvm::Ref<Js5NetQueue> client::js5NetQueue;
jvm::Ref<Js5CacheQueue> client::js5CacheQueue;
jvm::Ref<BufferedFile> client::cacheData;
jvm::Ref<BufferedFile> client::cacheMasterIndex;
jvm::Ref<BufferedFile> client::uid;
int client::gameState = 0;
bool client::clean_ = false;
int client::js5ConnectDelay = 0;
int client::defaultPort;
int client::alternatePort;
int client::port;
int client::worldListDefaultPort;
int client::worldListPort;
jvm::Ref<Js5MasterIndex> client::js5MasterIndex;
jvm::Ref<Js5> client::js5Archive0;
jvm::Ref<Js5> client::js5Archive1;
jvm::Ref<Js5> client::js5Archive2;
jvm::Ref<Js5> client::js5Archive3;
jvm::Ref<Js5> client::js5Archive4;
jvm::Ref<Js5> client::js5Archive5;
jvm::Ref<Js5> client::js5Archive6;
jvm::Ref<Js5> client::js5Archive7;
jvm::Ref<Js5> client::js5Archive8;
jvm::Ref<Js5> client::js5Archive9;
jvm::Ref<Js5> client::js5Archive10;
jvm::Ref<Js5> client::js5Archive11;
jvm::Ref<Js5> client::js5Archive12;
jvm::Ref<Js5> client::js5Archive13;
jvm::Ref<Js5> client::js5Archive14;
jvm::Ref<Js5> client::js5Archive15;
jvm::Ref<Js5> client::js5Archive16;
jvm::Ref<Js5> client::js5Archive17;
jvm::Ref<Js5> client::js5Archive18;
jvm::Ref<Js5> client::js5Archive19;
jvm::Ref<Js5> client::js5Archive20;
jvm::Ref<Js5> client::js5Archive21;
jvm::Ref<Js5> client::js5Archive22;
jvm::Ref<Js5> client::js5Archive24;
jvm::Ref<Js5> client::js5Archive25;
jvm::Ref<Js5> client::js5Archive26;
jvm::Ref<Js5> client::js5Archive27;
int client::mainLoadPercentage = 10;
int client::mainLoadState = 0;
jvm::Ref<Cache> client::masterCache;
jvm::Ref<MidiPcmStream> client::musicStream;
jvm::Ref<MixerPcmStream> client::soundStream;
jvm::Ref<PcmResampler> client::resampler;
int client::js5PrevErrors = 0;
jvm::String client::worldListHostname;
int client::worldListAlternatePort;
jvm::String client::hostname;
jvm::JArray<int16_t> client::scriptRecolorPalette;
jvm::JArray<int16_t> client::locRecolorPalette;
jvm::JArray<int16_t> client::npcRecolorPalette;
jvm::JArray<int16_t> client::objRecolorPalette;
jvm::Ref<PrivilegedRequest> client::js5SocketRequest;
jvm::Ref<BufferedSocket> client::js5Socket;
int client::js5ConnectState = 0;
int64_t client::js5ConnectTime;
int64_t client::firstGc = INT64_C(0);
int64_t client::prevGc = INT64_C(0);
int client::loop = 0;
jvm::Ref<JagString> client::mainLoadPrimaryText;
int client::peakMapFilesMissing = 1;
int client::peakLocModelsMissing = 1;
int client::startupClientMode;

client::client() {
}

client::~client() {
}

void client::main_(jvm::JArray<jvm::String> args) {
    try {
        jvm::String configPath = GlobalConfig::EXTENDED_CONFIG_PATH;
        bool helpRequested = false;

        for (int i = 0; i < args.length(); i++) {
            if (jvm::String("--config") == args[i] && i + 1 < args.length()) {
                configPath = args[i + 1];
                i++; // Skip next argument since it's the config file path
            } else if (jvm::String("--help") == args[i]) {
                helpRequested = true;
            }
        }

        if (helpRequested) {
            jvm::println("Usage: java path-to-jar.jra [--config <path>] [--help]");
            jvm::println("Custom Options:");
            jvm::println("  --config <path>  Path to the configuration file.");
            jvm::println("  --help               Display this help message.");
            jvm::println("\nDefault Arguments:");
            jvm::println("  worldListId: Identifier for the world list, usually an integer.");
            jvm::println("  modeWhat: Operational mode, where 'live' is normal operation, 'rc' for release candidate, and 'wip' for work-in-progress.");
            jvm::println("  language: Language setting, like 'english' or 'german'.");
            jvm::println("  game: Game version identifier, e.g., 'game0' or 'game1'.");
            jvm::println("\nThese arguments are kept for authentic purposes, reflecting original application parameters.");
            platform::exit(0);  // Java returns from main with no window and no other thread: the VM exits
        }

        jvm::println("Loading config path " + configPath);
        GlobalJsonConfig::load(configPath);
        // This port's own: "smaa" in config.json, or -Drt4.smaa=<preset> over it.
        jvm::String smaa = jvm::getPropertyOrEmpty("rt4.smaa");
        if (smaa.empty() && GlobalJsonConfig::instance != nullptr) smaa = GlobalJsonConfig::instance->smaa;
        platform::Smaa::Preset smaaPreset = platform::Smaa::OFF;
        if (!smaa.empty() && !platform::Smaa::parse(smaa, smaaPreset)) jvm::eprintln("smaa: expected off, low, medium, high or ultra, not " + smaa);
        platform::Smaa::setPreset(smaaPreset);  // until Preferences.read finds a saved choice
        SmaaMenu::enabled = true;
    } catch (const jvm::Exception& ex) {
        jvm::printStackTrace(ex);
    }
    try {
        if (args.length() != 4) {
            args = JArray<jvm::String>(4);
            args[0] = "1";
            args[1] = "live";
            args[2] = "english";
            args[3] = "game0";
        }
        int languageId = -1;
        worldListId = jvm::parseInt(args[0]);
        if (GlobalJsonConfig::instance != nullptr) {
            worldListId = GlobalJsonConfig::instance->world;
        }
        modeWhere = 2;
        if (args[1] == "live") {
            modeWhat = 0;
        } else if (args[1] == "rc") {
            modeWhat = 1;
        } else if (args[1] == "wip") {
            modeWhat = 2;
        } else {
            printUsage("modewhat");
        }
        advertSuppressed = false;
        try {
            JArray<int8_t> langBytes = jvm::getBytesLatin1(args[2]);
            languageId = LangUtils::getLanguageId(JagString::decodeString(langBytes, langBytes.length(), 0));
        } catch (const jvm::Exception& ignored) {
        }
        if (languageId != -1) {
            language = languageId;
        } else if (args[2] == "english") {
            language = 0;
        } else if (args[2] == "german") {
            language = 1;
        } else {
            printUsage("language");
        }
        LocalizedText::setLanguage(language);
        javaScript = false;
        objectTag = false;
        if (args[3] == "game0") {
            game = 0;
        } else if (args[3] == "game1") {
            game = 1;
        } else {
            printUsage("game");
        }
        country = 0;
        haveIe6 = false;
        affiliate = 0;
        settings = JagString::EMPTY;
        Ref<client> c = jnew<client>();
        instance = c;
        c->startApplication(modeWhat + 32, "runescape");
        GameShell::frame->setLocationRelativeTo(nullptr);
        GameShell::frame->setSize(1024, 768); // set a reasonable size by default
    } catch (const jvm::Exception& ex) {
        TracingException::report(nullptr, ex);
    }
}

void client::printUsage(jvm::String reason) {
    jvm::println("Bad " + reason + ", Usage: worldid, <live/rc/wip>, <english/german>, <game0/game1>");
    platform::exit(1);
}

void client::clean() {
    FloTypeList::clean();
    FluTypeList::clean();
    IdkTypeList::clean();
    LocTypeList::clean();
    NpcTypeList::clean();
    ObjTypeList::clean();
    SeqTypeList::clean();
    SpotAnimTypeList::clean();
    VarbitTypeList::clean();
    VarpTypeList::clean();
    BasTypeList::clean();
    MsiTypeList::clean();
    LightTypeList::clean();
    CursorTypeList::clean();
    PlayerAppearance::clean();
    Component::clean();
    HintArrowManager::clean();
    ShadowModelList::clean();
    HitBarList::hitBars->clean(5);
    FontMetricsList::fontMetrics->clean(5);
}

void client::setGameState(int state) {
    if (state == 30) {
        (void)0;
    }
    if (gameState == state) {
        return;
    }
    if (gameState == 0) {
        LoadingBarAwt::clear();
    }
    if (state == 40) {
        LoginManager::clear();
    }
    bool enteringTitleScreen = (state == 5) || (state == 10) || (state == 28);
    if (state != 40 && Protocol::previousSocket != nullptr) {
        Protocol::previousSocket->close();
        Protocol::previousSocket = nullptr;
    }
    if ((state == 25) || (state == 28)) {
        LoginManager::missingLocModelCount = 0;
        peakMapFilesMissing = 1;
        LoginManager::loadingScreenState = 0;
        peakLocModelsMissing = 1;
        LoginManager::mapFilesMissingCount = 0;
        WorldMap::clear(true);
    }
    if ((state == 25) || (state == 10)) {
        topBannerRefresh();
    }
    if (state == 5) {
        TitleScreen::load(js5Archive8);
    } else {
        TitleScreen::clear();
    }
    bool wasTitleScreen = (gameState == 5) || (gameState == 10) || (gameState == 28);
    if (wasTitleScreen != enteringTitleScreen) {
        if (enteringTitleScreen) {
            MusicPlayer::groupId = MusicPlayer::titleSong;
            if (Preferences::musicVolume == 0) {
                MidiPlayer::playFadeOut();
            } else {
                MidiPlayer::playFadeOut(MusicPlayer::titleSong, js5Archive6, Preferences::musicVolume);
            }
            js5NetQueue->writeLoggedIn(false);
        } else {
            MidiPlayer::playFadeOut();
            js5NetQueue->writeLoggedIn(true);
        }
    }
    if (GlRenderer::enabled && ((state == 25) || (state == 28) || (state == 40))) {
        GlRenderer::draw();
    }
    gameState = state;
}

jvm::Ref<Js5> client::createJs5(bool discardPacked, bool prefetchAll, bool discardUnpacked, int archive) {
    jvm::Ref<Cache> cache = nullptr;
    if (cacheData != nullptr) {
        cache = jvm::jnew<Cache>(archive, cacheData, cacheIndexes[archive], 1000000);
    }
    js5Providers[archive] = js5MasterIndex->getResourceProvider(archive, masterCache, cache);
    if (prefetchAll) {
        js5Providers[archive]->prefetchAll();
    }
    return jvm::jnew<Js5>(js5Providers[archive], discardPacked, discardUnpacked);
}

void client::unloadSoft() {
    FloTypeList::removeSoft();
    FluTypeList::removeSoft();
    IdkTypeList::removeSoft();
    LocTypeList::removeSoft();
    NpcTypeList::removeSoft();
    ObjTypeList::removeSoft();
    SeqTypeList::removeSoft();
    SpotAnimTypeList::removeSoft();
    VarbitTypeList::removeSoft();
    VarpTypeList::removeSoft();
    BasTypeList::removeSoft();
    MsiTypeList::removeSoft();
    LightTypeList::removeSoft();
    CursorTypeList::removeSoft();
    PlayerAppearance::removeSoft();
    Component::removeSoft();
    HintArrowManager::removeSoft();
    ShadowModelList::removeSoft();
    HitBarList::hitBars->removeSoft();
    FontMetricsList::fontMetrics->removeSoft();
}

void client::unload() {
    FloTypeList::clear();
    FluTypeList::clear();
    IdkTypeList::clear();
    LocTypeList::clear();
    NpcTypeList::clear();
    ObjTypeList::clear();
    SeqTypeList::clear();
    SpotAnimTypeList::clear();
    VarbitTypeList::clear();
    VarpTypeList::clear();
    BasTypeList::clear();
    MsiTypeList::clear();
    LightTypeList::clear();
    CursorTypeList::clear();
    PlayerAppearance::clear();
    Component::clear();
    if (modeWhat != 0) {
        for (int i = 0; i < Player::glPaddingBuffers.length(); i++) {
            Player::glPaddingBuffers[i] = nullptr;
        }
        Player::glPaddingCount = 0;
    }
    HintArrowManager::clear();
    ShadowModelList::clear();
    FontMetricsList::fontMetrics->clear();
    if (!GlRenderer::enabled) {
        (jvm::jcast<Js5GlTextureProvider>(Rasteriser::textureProvider))->clear();
    }
    ClientScriptList::scripts->clear();
    js5Archive0->discardUnpacked();
    js5Archive1->discardUnpacked();
    js5Archive3->discardUnpacked();
    js5Archive4->discardUnpacked();
    js5Archive5->discardUnpacked();
    js5Archive6->discardUnpacked();
    js5Archive7->discardUnpacked();
    js5Archive8->discardUnpacked();
    js5Archive10->discardUnpacked();
    js5Archive11->discardUnpacked();
    js5Archive12->discardUnpacked();
    HitBarList::hitBars->clear();
}

void client::audioLoop() {
    if (soundChannel != nullptr) {
        soundChannel->loop();
    }
    if (musicChannel != nullptr) {
        musicChannel->loop();
    }
}

void client::writeUid(jvm::Ref<Buffer> buffer) {
    jvm::JArray<int8_t> uidBytes = jvm::JArray<int8_t>(24);
    if (uid != nullptr) {
        try {
            uid->seek(INT64_C(0));
            uid->read(uidBytes);
            int i = 0;
            for (i = 0; i < 24 && uidBytes[i] == 0; i++) {
            }
            if (i >= 24) {
                throw jvm::IOException();
            }
        } catch (const jvm::Exception&) {
            for (int j = 0; j < 24; j++) {
                uidBytes[j] = (int8_t)-1;
            }
        }
    }
    buffer->pdata(uidBytes, 24);
}

void client::reloadResourcesOnDisplayModeChange() {
    SceneGraph::clear();
    MiniMap::sprite = nullptr;
    LightingManager::minimapRenderedPlane = -1;
    unload();
    DeadClass::cache->clear();
    LocType::tempLocEntity = jvm::jnew<LocEntity>();
    (jvm::jcast<Js5GlTextureProvider>(Rasteriser::textureProvider))->clear();
    LightingManager::lightCount = 0;
    LightingManager::lights = jvm::JArray<jvm::Ref<Light> >(255);
    GlModel::initCopyTargets();
    ShadowManager::destroy();
    Sprites::clear();
    WorldMap::clear(false);
    TitleScreen::clear();
    for (int i = 0; i < 2048; i++) {
        jvm::Ref<Player> player = PlayerList::players[i];
        if (player != nullptr) {
            player->attachment = nullptr;
        }
    }
    if (GlRenderer::enabled) {
        ShadowManager::init();
        ParticleSystem::load();
    }
    Fonts::load(js5Archive13, js5Archive8);
    Sprites::load(js5Archive8);
    LoginManager::menuBottomEdgeSprite = nullptr;
    LoginManager::menuHeaderFillSprite = nullptr;
    LoginManager::menuSideFillSprite = nullptr;
    LoginManager::menuBottomFillSprite = nullptr;
    LoginManager::menuHeaderEdgeSprite = nullptr;
    if (gameState == 5) {
        TitleScreen::load(js5Archive8);
    }
    if (gameState == 10) {
        InterfaceList::resetToLoginScreen(false);
    }
    if (gameState == 30) {
        setGameState(25);
    }
}

void client::resetGameSessionState() {
    Protocol::mouseIdleSamples = 0;
    Protocol::prevFocus = true;
    Mouse::prevClickTime = INT64_C(0);
    MouseRecorder::instance->samples = 0;
    GameShell::focus = true;
    ReflectionCheck::clear();
    Protocol::opcode4 = -1;
    Protocol::opcode3 = -1;
    Protocol::opcode = -1;
    Protocol::logoutOnDisconnectTimer = 0;
    Player::rebootTimer = 0;
    Protocol::outboundBuffer->offset = 0;
    Protocol::opcode2 = -1;
    LoginManager::ticksSinceLastPacket = 0;
    Protocol::inboundBuffer->offset = 0;
    int i = 0;
    for (i = 0; i < MiniMap::hintMapMarkers.length(); i++) {
        MiniMap::hintMapMarkers[i] = nullptr;
    }
    MiniMenu::size = 0;
    Cs1ScriptRunner::isMenuOpen = false;
    Mouse::setIdleLoops(0);
    for (i = 0; i < 100; i++) {
        Chat::messages[i] = nullptr;
    }
    MiniMenu::itemTargetMode = 0;
    Camera::cameraOffsetX = jvm::d2i((jvm::mathRandom() * 100.0)) - 50;
    LoginManager::mapFlagY = 0;
    Camera::yawTarget = (double)((jvm::d2i((jvm::mathRandom() * 20.0)) - 10) & 0x7FF);
    LightingManager::minimapRenderedPlane = -1;
    PlayerList::size = 0;
    MiniMap::state = 0;
    Camera::cameraOffsetY = jvm::d2i((jvm::mathRandom() * 110.0)) - 55;
    MiniMenu::isTargeting = false;
    MiniMap::zoomOffset = jvm::d2i((jvm::mathRandom() * 30.0)) - 20;
    SoundPlayer::size = 0;
    LoginManager::mapFlagX = 0;
    MiniMap::compassAngleOffset = jvm::d2i((jvm::mathRandom() * 120.0)) - 60;
    Chat::size = 0;
    Camera::yawDrift = jvm::d2i((jvm::mathRandom() * 80.0)) - 40;
    NpcList::size = 0;
    for (i = 0; i < 2048; i++) {
        PlayerList::players[i] = nullptr;
        PlayerList::appearanceCache[i] = nullptr;
    }
    for (i = 0; i < 32768; i++) {
        NpcList::npcs[i] = nullptr;
    }
    PlayerList::self = PlayerList::players[2047] = jvm::jnew<Player>();
    SceneGraph::projectiles->clear();
    SceneGraph::spotanims->clear();
    if (SceneGraph::objStacks != nullptr) {
        for (i = 0; i < 4; i++) {
            for (int x = 0; x < 104; x++) {
                for (int y = 0; y < 104; y++) {
                    SceneGraph::objStacks[i][x][y] = nullptr;
                }
            }
        }
    }
    ChangeLocRequest::queue = jvm::jnew<LinkedList>();
    FriendsList::state = 0;
    FriendsList::size = 0;
    VarpDomain::reset();
    DelayedStateChange::clear();
    Camera::lockedMinStep = 0;
    Camera::lockedAngleSpeed = 0;
    Camera::lockedLookAtY = 0;
    Camera::lockedTargetHeight = 0;
    Camera::lockedTargetY = 0;
    Camera::lockedTargetX = 0;
    Camera::lockedLookAtHeight = 0;
    Camera::lockedLookAtX = 0;
    Camera::lockedMoveSpeed = 0;
    Camera::lockedMinMoveStep = 0;
    for (i = 0; i < VarcDomain::varcs.length(); i++) {
        VarcDomain::varcs[i] = -1;
    }
    if (InterfaceList::topLevelInterface != -1) {
        InterfaceList::unload(InterfaceList::topLevelInterface);
    }
    for (jvm::Ref<ComponentPointer> pointer = jvm::jcast<ComponentPointer>(InterfaceList::openInterfaces->head()); pointer != nullptr; pointer = jvm::jcast<ComponentPointer>(InterfaceList::openInterfaces->next())) {
        InterfaceList::closeInterface(true, pointer);
    }
    InterfaceList::topLevelInterface = -1;
    InterfaceList::openInterfaces = jvm::jnew<HashTable>(8);
    InterfaceList::reset();
    Cs1ScriptRunner::pleaseWaitComponent = nullptr;
    Cs1ScriptRunner::isMenuOpen = false;
    MiniMenu::size = 0;
    PlayerAppearance::DEFAULT->set(jvm::JArray<int>{0, 0, 0, 0, 0}, -1, false, nullptr, -1);
    for (i = 0; i < 8; i++) {
        Player::options[i] = nullptr;
        Player::secondaryOptions[i] = false;
        Player::cursors[i] = -1;
    }
    Inv::clear();
    ScriptRunner::loadingScene = true;
    for (i = 0; i < 100; i++) {
        InterfaceList::rectangleDirty[i] = true;
    }
    ClanChat::size = 0;
    ClanChat::members = nullptr;
    ClanChat::name = nullptr;
    for (i = 0; i < 6; i++) {
        StockMarketManager::offers[i] = jvm::jnew<StockMarketOffer>();
    }
    for (i = 0; i < 25; i++) {
        PlayerSkillXpTable::boostedLevels[i] = 0;
        PlayerSkillXpTable::baseLevels[i] = 0;
        PlayerSkillXpTable::experience[i] = 0;
    }
    if (GlRenderer::enabled) {
        FogManager::setInstantFade();
    }
    Protocol::cameraPositionChanged = true;
    Protocol::verifyId = 0;
    MiniMenu::walkText = LocalizedText::WALKHERE;
    ScriptRunner::neverRemoveRoofs = false;
    scriptRecolorPalette = locRecolorPalette = npcRecolorPalette = objRecolorPalette = jvm::JArray<int16_t>(256);
    LoginManager::clearLoginScreenSprites();
    InterfaceList::useStyledMenu = false;
    ClientProt::sendWindowDetails();
}

void client::reinitAudio() {
    if (musicChannel != nullptr) {
        musicChannel->quit();
    }
    if (soundChannel != nullptr) {
        soundChannel->quit();
    }
    AudioChannel::init(Preferences::stereo);
    musicChannel = AudioChannel::create(GlobalConfig::AUDIO_SAMPLE_RATE, GameShell::signLink, GameShell::canvas, 0);
    musicChannel->setStream(musicStream);
    soundChannel = AudioChannel::create(2048, GameShell::signLink, GameShell::canvas, 1);
    soundChannel->setStream(soundStream);
}

void client::clearScene() {
    SceneGraph::clear();
    for (int i = 0; i < 4; i++) {
        PathFinder::collisionMaps[i]->clear();
    }
    (void)0;
}

void client::topBannerRefresh() {
    if (!advertSuppressed && client::modeWhere != 2) {
        try {
            BROWSER_REFRESH_CMD->browserControlCall(instance);
        } catch (const jvm::Throwable&) {
        }
    }
}

bool client::showVideoAd() {
    if (objectTag) {
        try {
            BROWSER_SHOW_AD_CMD->browserControlCall(GameShell::signLink->applet);
            return true;
        } catch (const jvm::Throwable&) {
        }
    }
    return false;
}

void client::mainRedraw() {
    if (DisplayMode::resizableSD && !GlRenderer::enabled) {
        GameShell::fullRedraw = true;
        InterfaceList::fullRedrawAllInterfaces();
    }
    if (gameState == 1000) {
        return;
    }
    bool songStarted = MidiPlayer::tryStartLoadedSong();
    if (songStarted && MidiPlayer::jingle && client::musicChannel != nullptr) {
        musicChannel->forceClose();
    }
    if (((gameState == 30) || (gameState == 10)) && (GameShell::replaceCanvas || (DisplayMode::canvasReplaceTime != INT64_C(0) && DisplayMode::canvasReplaceTime < MonotonicClock::currentTimeMillis()))) {
        DisplayMode::setWindowMode(GameShell::replaceCanvas, DisplayMode::getWindowMode(), Preferences::fullScreenWidth, Preferences::fullScreenHeight);
    }
    int w = 0;
    int h = 0;
    if (GameShell::fullScreenFrame == nullptr) {
        jvm::Ref<jext::java_awt_Container> container;
        if (GameShell::fullScreenFrame != nullptr) {
            container = GameShell::fullScreenFrame;
        } else if (GameShell::frame == nullptr) {
            container = GameShell::signLink->applet;
        } else {
            container = GameShell::frame;
        }
        w = container->getSize()->width;
        h = container->getSize()->height;
        if (static_cast<const jvm::JObject*>(container.get()) == static_cast<const jvm::JObject*>(GameShell::frame.get())) {
            jvm::Ref<jext::java_awt_Insets> insets = GameShell::frame->getInsets();
            w -= insets->right + insets->left;
            h -= insets->top + insets->bottom;
        }
        if ((w != GameShell::frameWidth) || (h != GameShell::frameHeight)) {
            GameShell::updateCanvasSize();
            DisplayMode::canvasReplaceTime = MonotonicClock::currentTimeMillis() + INT64_C(500);
        }
    }
    if (GameShell::fullScreenFrame != nullptr && !GameShell::focus && ((gameState == 30) || (gameState == 10))) {
        DisplayMode::setWindowMode(false, Preferences::favoriteWorlds, -1, -1);
    }
    bool fullRedraw = false;
    if (GameShell::fullRedraw) {
        fullRedraw = true;
        GameShell::fullRedraw = false;
    }
    if (fullRedraw) {
        GameShell::paintFrameLetterbox();
    }
    if (GlRenderer::enabled) {
        for (w = 0; w < 100; w++) {
            InterfaceList::rectangleDirty[w] = true;
        }
    }
    if (gameState == 0) {
        LoadingBarAwt::render(nullptr, fullRedraw, mainLoadSecondaryText, mainLoadPercentage);
    } else if (gameState == 5) {
        LoadingBar::render(false, Fonts::b12Full);
    } else if (gameState == 10) {
        InterfaceList::updateLoginScreen();
    } else if ((gameState == 25) || (gameState == 28)) {
        if (LoginManager::loadingScreenState == 1) {
            if (peakMapFilesMissing < LoginManager::mapFilesMissingCount) {
                peakMapFilesMissing = LoginManager::mapFilesMissingCount;
            }
            w = jvm::idiv((peakMapFilesMissing - LoginManager::mapFilesMissingCount) * 50, peakMapFilesMissing);
            Fonts::drawTextOnScreen(false, JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{LocalizedText::LOADING, LOADING_PERCENT_PREFIX, JagString::parseInt(w), Cs1ScriptRunner::CACHE_STAT_SUFFIX}));
        } else if (LoginManager::loadingScreenState == 2) {
            if (peakLocModelsMissing < LoginManager::missingLocModelCount) {
                peakLocModelsMissing = LoginManager::missingLocModelCount;
            }
            w = jvm::idiv((peakLocModelsMissing - LoginManager::missingLocModelCount) * 50, peakLocModelsMissing) + 50;
            Fonts::drawTextOnScreen(false, JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{LocalizedText::LOADING, LOADING_PERCENT_PREFIX, JagString::parseInt(w), Cs1ScriptRunner::CACHE_STAT_SUFFIX}));
        } else {
            Fonts::drawTextOnScreen(false, LocalizedText::LOADING);
        }
    } else if (gameState == 30) {
        LoginManager::processInterface();
    } else if (gameState == 40) {
        Fonts::drawTextOnScreen(false, JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{LocalizedText::CONLOST, JagString::LINE_BREAK, LocalizedText::ATTEMPT_TO_REESTABLISH}));
    }
    if (GlRenderer::enabled && client::gameState != 0) {
        GlRenderer::swapBuffers();
        for (w = 0; w < InterfaceList::rectangles; w++) {
            InterfaceList::rectangleRedraw[w] = false;
        }
    } else {
        jvm::Ref<jext::java_awt_Graphics> graphics;
        if (((gameState == 30) || (gameState == 10)) && Cheat::rectDebug == 0 && !fullRedraw) {
            try {
                graphics = GameShell::canvas->getGraphics();
                for (h = 0; h < InterfaceList::rectangles; h++) {
                    if (InterfaceList::rectangleRedraw[h]) {
                        SoftwareRaster::frameBuffer->drawAt(InterfaceList::rectangleWidth[h], InterfaceList::rectangleX[h], InterfaceList::rectangleHeight[h], graphics, InterfaceList::rectangleY[h]);
                        InterfaceList::rectangleRedraw[h] = false;
                    }
                }
            } catch (const jvm::Exception&) {
                GameShell::canvas->repaint();
            }
        } else if (gameState != 0) {
            try {
                graphics = GameShell::canvas->getGraphics();
                SoftwareRaster::frameBuffer->draw(graphics);
                for (h = 0; h < InterfaceList::rectangles; h++) {
                    InterfaceList::rectangleRedraw[h] = false;
                }
            } catch (const jvm::Exception&) {
                GameShell::canvas->repaint();
            }
        }
    }
    if (clean_) {
        clean();
    }
    if (Preferences::safeMode && client::gameState == 10 && InterfaceList::topLevelInterface != -1) {
        Preferences::safeMode = false;
        Preferences::write(GameShell::signLink);
    }
    (void)0;
}

void client::mainQuit() {
    if (GlRenderer::enabled) {
        GlRenderer::quit();
    }
    if (GameShell::fullScreenFrame != nullptr) {
        DisplayMode::exitFullScreen(GameShell::fullScreenFrame, GameShell::signLink);
        GameShell::fullScreenFrame = nullptr;
    }
    if (GameShell::signLink != nullptr) {
        GameShell::signLink->unloadGlNatives(Ref<jext::java_lang_Class>());
    }
    if (MouseRecorder::instance != nullptr) {
        MouseRecorder::instance->running = false;
    }
    MouseRecorder::instance = nullptr;
    if (Protocol::socket != nullptr) {
        Protocol::socket->close();
        Protocol::socket = nullptr;
    }
    Keyboard::stop(Ref<jext::java_awt_Component>(GameShell::canvas));
    Mouse::stop(Ref<jext::java_awt_Component>(GameShell::canvas));
    if (mouseWheel != nullptr) {
        mouseWheel->stop(Ref<jext::java_awt_Component>(GameShell::canvas));
    }
    Keyboard::quit();
    Mouse::quit();
    mouseWheel = nullptr;
    if (musicChannel != nullptr) {
        musicChannel->quit();
    }
    if (soundChannel != nullptr) {
        soundChannel->quit();
    }
    js5NetQueue->quit();
    js5CacheQueue->quit();
    try {
        if (cacheData != nullptr) {
            cacheData->close();
        }
        if (cacheIndexes) {
            for (int i = 0; i < cacheIndexes.length(); i++) {
                if (cacheIndexes[i] != nullptr) {
                    cacheIndexes[i]->close();
                }
            }
        }
        if (cacheMasterIndex != nullptr) {
            cacheMasterIndex->close();
        }
        if (uid != nullptr) {
            uid->close();
        }
    } catch (const jvm::IOException& ex) {
    }
}

void client::init() {
    // Applet entry point (Applet.init with the page's <param>s). The port runs as an application.
    startApplet(modeWhat + 32);
}

void client::mainInit() {
    GameShell::updateCanvasSize();
    js5CacheQueue = jvm::jnew<Js5CacheQueue>();
    js5NetQueue = jvm::jnew<Js5NetQueue>();
    if (modeWhat != 0) {
        Player::glPaddingBuffers = jvm::JArray<jvm::JArray<int8_t> >(50);
    }
    Preferences::read(GameShell::signLink);
    PortMenu::applySaved();  // not in Java
    PadSettings::load();
    ServerList::apply();
    if (modeWhere == 0) {
        worldListHostname = GlobalConfig::DEFAULT_HOSTNAME;
        worldListAlternatePort = GlobalConfig::ALTERNATE_PORT + 1;
        worldListDefaultPort = GlobalConfig::DEFAULT_PORT + 1;
    } else if (modeWhere == 1) {
        worldListHostname = GlobalConfig::DEFAULT_HOSTNAME;
        worldListAlternatePort = GlobalConfig::ALTERNATE_PORT + worldListId;
        worldListDefaultPort = GlobalConfig::DEFAULT_PORT + worldListId;
    } else if (modeWhere == 2) {
        worldListHostname = GlobalConfig::DEFAULT_HOSTNAME;
        worldListAlternatePort = GlobalConfig::ALTERNATE_PORT + worldListId;
        worldListDefaultPort = GlobalConfig::DEFAULT_PORT + worldListId;
    }
    if (GlobalJsonConfig::instance != nullptr) {
        worldListHostname = GlobalJsonConfig::instance->ip_address;
        worldListAlternatePort = GlobalJsonConfig::instance->server_port + worldListId;
        worldListDefaultPort = GlobalJsonConfig::instance->server_port;
    }
    if (game == 1) {
        Cheat::shiftClick = true;
        FogManager::defaultLightColorRgb = 16777215;
        FogManager::defaulFogColorRgb = 0;
        PlayerAppearance::destinationBodyColors = PlayerAppearance::GAME1_DESTINATION_BODY_COLORS;
        PlayerAppearance::destinationSkinColors = PlayerAppearance::GAME1_DESTINATION_SKIN_COLORS;
        PlayerAppearance::sourceBodyColors = PlayerAppearance::GAME1_SOURCE_BODY_COLORS;
        PlayerAppearance::sourceSkinColors = PlayerAppearance::GAME1_SOURCE_SKIN_COLORS;
    } else {
        PlayerAppearance::destinationBodyColors = PlayerAppearance::GAME0_DESTINATION_BODY_COLORS;
        PlayerAppearance::sourceSkinColors = PlayerAppearance::GAME0_SOURCE_SKIN_COLORS;
        PlayerAppearance::destinationSkinColors = PlayerAppearance::GAME0_DESTINATION_SKIN_COLORS;
        PlayerAppearance::sourceBodyColors = PlayerAppearance::GAME0_SOURCE_BODY_COLORS;
    }
    alternatePort = worldListAlternatePort;
    defaultPort = worldListDefaultPort;
    hostname = worldListHostname;
    worldListPort = worldListDefaultPort;
    scriptRecolorPalette = locRecolorPalette = npcRecolorPalette = objRecolorPalette = jvm::JArray<int16_t>(256);
    port = worldListPort;
    if ((SignLink::clientMode == 3 && client::modeWhere != 2) || GlobalConfig::SELECT_DEFAULT_WORLD) {
        Player::worldId = worldListId;
    }
    Keyboard::init();
    Keyboard::start(GameShell::canvas);
    Mouse::start(GameShell::canvas);
    mouseWheel = MouseWheel::create();
    if (mouseWheel != nullptr) {
        mouseWheel->start(GameShell::canvas);
    }
    startupClientMode = SignLink::clientMode;
    try {
        if (GameShell::signLink->cacheData != nullptr) {
            cacheData = jvm::jnew<BufferedFile>(GameShell::signLink->cacheData, 5200, 0);
            for (int i = 0; i < 28; i++) {
                cacheIndexes[i] = jvm::jnew<BufferedFile>(GameShell::signLink->cacheIndexes[i], 6000, 0);
            }
            cacheMasterIndex = jvm::jnew<BufferedFile>(GameShell::signLink->cacheMasterIndex, 6000, 0);
            masterCache = jvm::jnew<Cache>(255, cacheData, cacheMasterIndex, 500000);
            uid = jvm::jnew<BufferedFile>(GameShell::signLink->uid, 24, 0);
            GameShell::signLink->cacheIndexes = nullptr;
            GameShell::signLink->cacheMasterIndex = nullptr;
            GameShell::signLink->uid = nullptr;
            GameShell::signLink->cacheData = nullptr;
        }
    } catch (const jvm::IOException&) {
        uid = nullptr;
        cacheData = nullptr;
        cacheMasterIndex = nullptr;
        masterCache = nullptr;
    }
    mainLoadPrimaryText = LocalizedText::GAME0_LOADING;
    if (modeWhere != 0) {
    }
    (void)0;
}

void client::reset() {
}

void client::setJs5Response(int response) {
    js5NetQueue->errors++;
    js5SocketRequest = nullptr;
    js5NetQueue->response = response;
    js5Socket = nullptr;
    js5ConnectState = 0;
}

void client::mainUpdate() {
    for (InterfaceList::keyQueueSize = 0; Keyboard::nextKey() && InterfaceList::keyQueueSize < 128; InterfaceList::keyQueueSize++) {
        InterfaceList::keyCodes[InterfaceList::keyQueueSize] = Keyboard::keyCode;
        InterfaceList::keyChars[InterfaceList::keyQueueSize] = Keyboard::keyChar;
    }
    Protocol::sceneDelta++;
    if (InterfaceList::topLevelInterface != -1) {
        InterfaceList::processSubInterface(0, 0, 0, GameShell::canvasWidth, InterfaceList::topLevelInterface, 0, GameShell::canvasHeight);
    }
    InterfaceList::transmitTimer++;
    if (GlRenderer::enabled) {
        for (int n = 0; n < 32768; n++) {
            {
                jvm::Ref<Npc> npc = NpcList::npcs[n];
                if (npc != nullptr) {
                    int8_t properties = npc->type->loginscreenproperties;
                    if ((properties & 0x2) > 0 && npc->movementQueueSize == 0 && jvm::mathRandom() * 1000.0 < 10.0) {
                        int dx = (int)jvm::roundD((jvm::mathRandom() * 2.0 - 1.0));
                        int dy = (int)jvm::roundD((jvm::mathRandom() * 2.0 - 1.0));
                        if ((dx != 0) || (dy != 0)) {
                            npc->movementQueueSpeed[0] = (int8_t)1;
                            npc->movementQueueX[0] = dx + (npc->xFine >> 7);
                            npc->movementQueueY[0] = dy + (npc->yFine >> 7);
                            [&]() { jvm::Ref<CollisionMap> seq1 = PathFinder::collisionMaps[Player::plane]; int seq2 = npc->xFine >> 7; int seq3 = npc->getSize(); seq1->unflagScenery(seq2, seq3, false, 0, npc->getSize(), npc->yFine >> 7); }();
                            if (npc->movementQueueX[0] >= 0 && npc->movementQueueX[0] <= 104 - npc->getSize() && npc->movementQueueY[0] >= 0 && npc->movementQueueY[0] <= 104 - npc->getSize() && PathFinder::collisionMaps[Player::plane]->isPathClear(npc->yFine >> 7, npc->movementQueueY[0], npc->movementQueueX[0], npc->xFine >> 7)) {
                                if (npc->getSize() > 1) {
                                    for (int tileX = npc->movementQueueX[0]; npc->movementQueueX[0] + npc->getSize() > tileX; tileX++) {
                                        for (int tileY = npc->movementQueueY[0]; npc->movementQueueY[0] + npc->getSize() > tileY; tileY++) {
                                            if ((PathFinder::collisionMaps[Player::plane]->flags[tileX][tileY] & 0x12401FF) != 0) {
                                                goto nextNpc_continue1;
                                            }
                                        }
                                    }
                                }
                                npc->movementQueueSize = 1;
                            }
                        }
                    }
                    NpcList::processMovement(npc);
                    NpcList::processFacing(npc);
                    NpcList::processAnimations(npc);
                    [&]() { jvm::Ref<CollisionMap> seq4 = PathFinder::collisionMaps[Player::plane]; int seq5 = npc->xFine >> 7; int seq6 = npc->yFine >> 7; int seq7 = npc->getSize(); seq4->flagScenery(seq5, false, seq6, seq7, npc->getSize()); }();
                }
            }
            nextNpc_continue1:;
        }
    }
    if (!GlRenderer::enabled) {
        Flames::update();
    } else if (LoginManager::step == 0 && CreateManager::step == 0) {
        if (Camera::cameraType == 2) {
            Camera::updateLockedCamera();
        } else {
            Camera::updateLoginScreenCamera();
        }
        if ((Camera::renderX >> 7 < 14) || (Camera::renderX >> 7 >= 90) || (Camera::renderY >> 7 < 14) || (Camera::renderY >> 7 >= 90)) {
            LoginManager::setupLoadingScreenRegion();
        }
    }
    while (true) {
        jvm::Ref<HookRequest> priorityRequest;
        jvm::Ref<Component> prioritySource;
        jvm::Ref<Component> priorityComponent;
        do {
            priorityRequest = jvm::jcast<HookRequest>(InterfaceList::highPriorityRequests->removeHead());
            if (priorityRequest == nullptr) {
                while (true) {
                    do {
                        priorityRequest = jvm::jcast<HookRequest>(InterfaceList::mediumPriorityRequests->removeHead());
                        if (priorityRequest == nullptr) {
                            while (true) {
                                do {
                                    priorityRequest = jvm::jcast<HookRequest>(InterfaceList::lowPriorityRequests->removeHead());
                                    if (priorityRequest == nullptr) {
                                        if (Cs1ScriptRunner::draggedComponent != nullptr) {
                                            Cs1ScriptRunner::updateComponentDrag();
                                        }
                                        if (Protocol::openUrlRequest != nullptr && Protocol::openUrlRequest->status == 1) {
                                            if (Protocol::openUrlRequest->result != nullptr) {
                                                ScriptRunner::openUrl(ScriptRunner::url, Protocol::newTab);
                                            }
                                            Protocol::newTab = false;
                                            ScriptRunner::url = nullptr;
                                            Protocol::openUrlRequest = nullptr;
                                        }
                                        if (loop % 1500 == 0) {
                                            topBannerRefresh();
                                        }
                                        return;
                                    }
                                    prioritySource = priorityRequest->source;
                                    if (prioritySource->createdComponentId < 0) {
                                        break;
                                    }
                                    priorityComponent = InterfaceList::getComponent(prioritySource->overlayer);
                                } while ((priorityComponent == nullptr) || (priorityComponent->createdComponents == nullptr) || (priorityComponent->createdComponents.length() <= prioritySource->createdComponentId) || (prioritySource != priorityComponent->createdComponents[prioritySource->createdComponentId]));
                                ScriptRunner::run(priorityRequest);
                            }
                        }
                        prioritySource = priorityRequest->source;
                        if (prioritySource->createdComponentId < 0) {
                            break;
                        }
                        priorityComponent = InterfaceList::getComponent(prioritySource->overlayer);
                    } while ((priorityComponent == nullptr) || (priorityComponent->createdComponents == nullptr) || (prioritySource->createdComponentId >= priorityComponent->createdComponents.length()) || (prioritySource != priorityComponent->createdComponents[prioritySource->createdComponentId]));
                    ScriptRunner::run(priorityRequest);
                }
            }
            prioritySource = priorityRequest->source;
            if (prioritySource->createdComponentId < 0) {
                break;
            }
            priorityComponent = InterfaceList::getComponent(prioritySource->overlayer);
        } while ((priorityComponent == nullptr) || (priorityComponent->createdComponents == nullptr) || (priorityComponent->createdComponents.length() <= prioritySource->createdComponentId) || (prioritySource != priorityComponent->createdComponents[prioritySource->createdComponentId]));
        ScriptRunner::run(priorityRequest);
    }
}

void client::js5NetworkLoop() {
    bool idle = js5NetQueue->loop();
    if (!idle) {
        js5Connect();
    }
}

void client::js5Connect() {
    if (js5PrevErrors < js5NetQueue->errors) {
        js5ConnectDelay = 5 * 50 * (js5NetQueue->errors - 1);
        if (defaultPort == port) {
            port = alternatePort;
        } else {
            port = defaultPort;
        }
        if (js5ConnectDelay > 3000) {
            js5ConnectDelay = 3000;
        }
        if (js5NetQueue->errors >= 2 && client::js5NetQueue->response == 6) {
            error(jvm::String("js5connect_outofdate"));
            gameState = 1000;
            return;
        }
        if (js5NetQueue->errors >= 4 && client::js5NetQueue->response == -1) {
            error(jvm::String("js5crc"));
            gameState = 1000;
            return;
        }
        if (js5NetQueue->errors >= 4 && ((gameState == 0) || (gameState == 5))) {
            if ((js5NetQueue->response == 7) || (js5NetQueue->response == 9)) {
                error(jvm::String("js5connect_full"));
            } else if (js5NetQueue->response > 0) {
                error(jvm::String("js5connect"));
            } else {
                error(jvm::String("js5io"));
            }
            gameState = 1000;
            return;
        }
    }
    js5PrevErrors = js5NetQueue->errors;
    if (js5ConnectDelay > 0) {
        js5ConnectDelay--;
        return;
    }
    try {
        if (js5ConnectState == 0) {
            if (GlobalJsonConfig::instance != nullptr) {
                hostname = GlobalJsonConfig::instance->ip_management;
                port = GlobalJsonConfig::instance->server_port + worldListId;
            }
            js5SocketRequest = GameShell::signLink->openSocket(hostname, port);
            js5ConnectState++;
        }
        if (js5ConnectState == 1) {
            if (js5SocketRequest->status == 2) {
                setJs5Response(1000);
                return;
            }
            if (js5SocketRequest->status == 1) {
                js5ConnectState++;
            }
        }
        if (js5ConnectState == 2) {
            js5Socket = jvm::jnew<BufferedSocket>(jvm::jcast<jext::java_net_Socket>(js5SocketRequest->result), GameShell::signLink);
            jvm::Ref<Buffer> buffer = jvm::jnew<Buffer>(5);
            buffer->p1(15);
            buffer->p4(530);
            js5Socket->write(buffer->data, 5);
            js5ConnectState++;
            js5ConnectTime = MonotonicClock::currentTimeMillis();
        }
        if (js5ConnectState == 3) {
            if ((gameState == 0) || (gameState == 5) || (js5Socket->available() > 0)) {
                int response = js5Socket->read();
                if (response != 0) {
                    setJs5Response(response);
                    return;
                }
                js5ConnectState++;
            } else if (MonotonicClock::currentTimeMillis() - js5ConnectTime > INT64_C(30000)) {
                setJs5Response(1001);
                return;
            }
        }
        if (js5ConnectState == 4) {
            bool loggedOut = (gameState == 5) || (gameState == 10) || (gameState == 28);
            js5NetQueue->start(!loggedOut, js5Socket);
            js5Socket = nullptr;
            js5SocketRequest = nullptr;
            js5ConnectState = 0;
        }
    } catch (const jvm::IOException&) {
        setJs5Response(1002);
    }
}

void client::mainLoad() {
    if (!Preferences::safeMode) {
        while (true) {
            do {
                if (!Keyboard::nextKey()) {
                    goto noSafeMode_break1;
                }
            } while (Keyboard::keyChar != 115 && Keyboard::keyChar != 83);
            Preferences::safeMode = true;
        }
        noSafeMode_break1:;
    }
    int i = 0;
    if (mainLoadState == 0) {
        jvm::Ref<jext::java_lang_Runtime> runtime = nullptr;
        i = (int)(INT64_C(0) / INT64_C(1024));
        int64_t now = MonotonicClock::currentTimeMillis();
        if (firstGc == INT64_C(0)) {
            firstGc = now;
        }
        if (i > 16384 && now - firstGc < INT64_C(5000)) {
            if (now - prevGc > INT64_C(1000)) {
                (void)0;
                prevGc = now;
            }
            mainLoadPercentage = 5;
            mainLoadSecondaryText = LocalizedText::MAINLOAD0;
        } else {
            mainLoadSecondaryText = LocalizedText::MAINLOAD0B;
            mainLoadState = 10;
            mainLoadPercentage = 5;
        }
        return;
    }
    int percentage = 0;
    if (mainLoadState == 10) {
        LightingManager::initLightGrid();
        for (percentage = 0; percentage < 4; percentage++) {
            PathFinder::collisionMaps[percentage] = jvm::jnew<CollisionMap>(104, 104);
        }
        mainLoadPercentage = 10;
        mainLoadState = 30;
        mainLoadSecondaryText = LocalizedText::MAINLOAD10B;
    } else if (mainLoadState == 30) {
        if (js5MasterIndex == nullptr) {
            js5MasterIndex = jvm::jnew<Js5MasterIndex>(js5NetQueue, js5CacheQueue);
        }
        if (js5MasterIndex->isReady()) {
            js5Archive0 = createJs5(false, true, true, 0);
            js5Archive1 = createJs5(false, true, true, 1);
            js5Archive2 = createJs5(true, true, false, 2);
            js5Archive3 = createJs5(false, true, true, 3);
            js5Archive4 = createJs5(false, true, true, 4);
            js5Archive5 = createJs5(true, true, true, 5);
            js5Archive6 = createJs5(true, false, true, 6);
            js5Archive7 = createJs5(false, true, true, 7);
            js5Archive8 = createJs5(false, true, true, 8);
            js5Archive9 = createJs5(false, true, true, 9);
            js5Archive10 = createJs5(false, true, true, 10);
            js5Archive11 = createJs5(false, true, true, 11);
            js5Archive12 = createJs5(false, true, true, 12);
            js5Archive13 = createJs5(false, true, true, 13);
            js5Archive14 = createJs5(false, false, true, 14);
            js5Archive15 = createJs5(false, true, true, 15);
            js5Archive16 = createJs5(false, true, true, 16);
            js5Archive17 = createJs5(false, true, true, 17);
            js5Archive18 = createJs5(false, true, true, 18);
            js5Archive19 = createJs5(false, true, true, 19);
            js5Archive20 = createJs5(false, true, true, 20);
            js5Archive21 = createJs5(false, true, true, 21);
            js5Archive22 = createJs5(false, true, true, 22);
            js5Archive23 = createJs5(true, true, true, 23);
            js5Archive24 = createJs5(false, true, true, 24);
            js5Archive25 = createJs5(false, true, true, 25);
            js5Archive26 = createJs5(true, true, true, 26);
            js5Archive27 = createJs5(false, true, true, 27);
            mainLoadPercentage = 15;
            mainLoadSecondaryText = LocalizedText::MAINLOAD30B;
            mainLoadState = 40;
        } else {
            mainLoadSecondaryText = LocalizedText::MAINLOAD30;
            mainLoadPercentage = 12;
        }
    } else if (mainLoadState == 40) {
        percentage = 0;
        for (i = 0; i < 28; i++) {
            percentage += js5Providers[i]->getIndexPercentageComplete() * JS5_ARCHIVE_WEIGHTS[i] / 100;
        }
        if (percentage == 100) {
            mainLoadPercentage = 20;
            mainLoadSecondaryText = LocalizedText::MAINLOAD40B;
            Sprites::init(js5Archive8);
            TitleScreen::init(js5Archive8);
            Flames::init(js5Archive8);
            mainLoadState = 45;
        } else {
            if (percentage != 0) {
                mainLoadSecondaryText = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{LocalizedText::CHECKING_FOR_UPDATES, JagString::parseInt(percentage), JagString::PERCENT_SIGN});
            }
            mainLoadPercentage = 20;
        }
    } else if (mainLoadState == 45) {
        AudioChannel::init(Preferences::stereo);
        musicStream = jvm::jnew<MidiPcmStream>();
        musicStream->init();
        musicChannel = AudioChannel::create(GlobalConfig::AUDIO_SAMPLE_RATE, GameShell::signLink, GameShell::canvas, 0);
        musicChannel->setStream(musicStream);
        MidiPlayer::init(musicStream, js5Archive15, js5Archive14, js5Archive4);
        soundChannel = AudioChannel::create(2048, GameShell::signLink, GameShell::canvas, 1);
        soundStream = jvm::jnew<MixerPcmStream>();
        soundChannel->setStream(soundStream);
        resampler = jvm::jnew<PcmResampler>(GlobalConfig::AUDIO_SAMPLE_RATE, AudioChannel::sampleRate);
        MusicPlayer::titleSong = js5Archive6->getGroupId(TITLE_SONG);
        mainLoadPercentage = 30;
        mainLoadState = 50;
        mainLoadSecondaryText = LocalizedText::MAINLOAD45B;
    } else if (mainLoadState == 50) {
        percentage = Fonts::getReady(js5Archive8, js5Archive13);
        i = Fonts::getTotal();
        if (percentage >= i) {
            mainLoadSecondaryText = LocalizedText::MAINLOAD50B;
            mainLoadPercentage = 35;
            mainLoadState = 60;
        } else {
            mainLoadSecondaryText = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{LocalizedText::MAINLOAD50, JagString::parseInt(jvm::idiv(percentage * 100, i)), JagString::PERCENT_SIGN});
            mainLoadPercentage = 35;
        }
    } else if (mainLoadState == 60) {
        percentage = TitleScreen::getReady(js5Archive8);
        i = TitleScreen::getTotal();
        if (i <= percentage) {
            mainLoadSecondaryText = LocalizedText::MAINLOAD60B;
            mainLoadState = 65;
            mainLoadPercentage = 40;
        } else {
            mainLoadSecondaryText = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{LocalizedText::MAINLOAD60, JagString::parseInt(jvm::idiv(percentage * 100, i)), JagString::PERCENT_SIGN});
            mainLoadPercentage = 40;
        }
    } else if (mainLoadState == 65) {
        Fonts::load(js5Archive13, js5Archive8);
        mainLoadPercentage = 45;
        mainLoadSecondaryText = LocalizedText::MAINLOAD65B;
        setGameState(5);
        mainLoadState = 70;
    } else if (mainLoadState == 70) {
        js5Archive2->fetchAll();
        percentage = js5Archive2->getPercentageComplete();
        js5Archive16->fetchAll();
        percentage += js5Archive16->getPercentageComplete();
        js5Archive17->fetchAll();
        percentage += js5Archive17->getPercentageComplete();
        js5Archive18->fetchAll();
        percentage += js5Archive18->getPercentageComplete();
        js5Archive19->fetchAll();
        percentage += js5Archive19->getPercentageComplete();
        js5Archive20->fetchAll();
        percentage += js5Archive20->getPercentageComplete();
        js5Archive21->fetchAll();
        percentage += js5Archive21->getPercentageComplete();
        js5Archive22->fetchAll();
        percentage += js5Archive22->getPercentageComplete();
        js5Archive24->fetchAll();
        percentage += js5Archive24->getPercentageComplete();
        js5Archive25->fetchAll();
        percentage += js5Archive25->getPercentageComplete();
        js5Archive27->fetchAll();
        percentage += js5Archive27->getPercentageComplete();
        if (percentage >= 1100) {
            ParamTypeList::init(js5Archive2);
            FloTypeList::init(js5Archive2);
            FluTypeList::init(js5Archive2);
            IdkTypeList::init(js5Archive7, js5Archive2);
            LocTypeList::init(js5Archive16, js5Archive7);
            NpcTypeList::init(js5Archive7, js5Archive18);
            ObjTypeList::init(js5Archive19, Fonts::p11FullSoftware, js5Archive7);
            StructTypeList::init(js5Archive2);
            SeqTypeList::init(js5Archive1, js5Archive20, js5Archive0);
            BasTypeList::init(js5Archive2);
            SpotAnimTypeList::init(js5Archive7, js5Archive21);
            VarbitTypeList::init(js5Archive22);
            VarpTypeList::init(js5Archive2);
            InterfaceList::init(js5Archive13, js5Archive8, js5Archive3, js5Archive7);
            InvTypeList::init(js5Archive2);
            EnumTypeList::init(js5Archive17);
            QuickChatPhraseTypeList::init(js5Archive25, js5Archive24, jvm::jnew<Js5QuickChatCommandDecoder>());
            QuickChatCatTypeList::init(js5Archive25, js5Archive24);
            LightTypeList::init(js5Archive2);
            CursorTypeList::init(js5Archive2, js5Archive8);
            MsiTypeList::init(js5Archive2, js5Archive8);
            mainLoadPercentage = 50;
            mainLoadSecondaryText = LocalizedText::MAINLOAD70B;
            Equipment::init();
            mainLoadState = 80;
        } else {
            mainLoadSecondaryText = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{LocalizedText::MAINLOAD70, JagString::parseInt(percentage / 11), JagString::PERCENT_SIGN});
            mainLoadPercentage = 50;
        }
    } else if (mainLoadState == 80) {
        percentage = Sprites::getReady(js5Archive8);
        i = Sprites::total();
        if (i > percentage) {
            mainLoadSecondaryText = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{LocalizedText::MAINLOAD80, JagString::parseInt(jvm::idiv(percentage * 100, i)), JagString::PERCENT_SIGN});
            mainLoadPercentage = 60;
        } else {
            Sprites::load(js5Archive8);
            mainLoadState = 90;
            mainLoadPercentage = 60;
            mainLoadSecondaryText = LocalizedText::MAINLOAD80B;
        }
    } else if (mainLoadState == 90) {
        if (js5Archive26->fetchAll()) {
            jvm::Ref<Js5GlTextureProvider> textureProvider = jvm::jnew<Js5GlTextureProvider>(js5Archive9, js5Archive26, js5Archive8, 20, !Preferences::highDetailTextures);
            Rasteriser::unpackTextures(textureProvider);
            if (Preferences::brightness == 1) {
                Rasteriser::setBrightness(0.9f);
            }
            if (Preferences::brightness == 2) {
                Rasteriser::setBrightness(0.8f);
            }
            if (Preferences::brightness == 3) {
                Rasteriser::setBrightness(0.7f);
            }
            if (Preferences::brightness == 4) {
                Rasteriser::setBrightness(0.6f);
            }
            mainLoadSecondaryText = LocalizedText::MAINLOAD90B;
            mainLoadState = 100;
            mainLoadPercentage = 70;
        } else {
            mainLoadSecondaryText = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{LocalizedText::MAINLOAD90, JagString::parseInt(js5Archive26->getPercentageComplete()), JagString::PERCENT_SIGN});
            mainLoadPercentage = 70;
        }
    } else if (mainLoadState == 100) {
        if (TextureDetail::prepare(30)) {  // not in Java
            mainLoadSecondaryText = JagString::of("Preparing textures - " + jvm::str(TextureDetail::percentage()) + "%");
        } else if (Flames::isReady(js5Archive8)) {
            mainLoadState = 110;
        }
    } else if (mainLoadState == 110) {
        MouseRecorder::instance = jvm::jnew<MouseRecorder>();
        GameShell::signLink->startThread(10, MouseRecorder::instance);
        mainLoadSecondaryText = LocalizedText::MAINLOAD110B;
        mainLoadPercentage = 75;
        mainLoadState = 120;
    } else if (mainLoadState == 120) {
        if (js5Archive10->isFileReady(JagString::EMPTY, HUFFMAN_GROUP)) {
            jvm::Ref<HuffmanCodec> codec = jvm::jnew<HuffmanCodec>(js5Archive10->fetchFile(JagString::EMPTY, HUFFMAN_GROUP));
            WordPack::init(codec);
            mainLoadSecondaryText = LocalizedText::MAINLOAD120B;
            mainLoadState = 130;
            mainLoadPercentage = 80;
        } else {
            mainLoadSecondaryText = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{LocalizedText::MAINLOAD120, ZERO_PERCENT});
            mainLoadPercentage = 80;
        }
    } else if (mainLoadState == 130) {
        if (!js5Archive3->fetchAll()) {
            mainLoadSecondaryText = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{LocalizedText::MAINLOAD130, JagString::parseInt(js5Archive3->getPercentageComplete() * 3 / 4), JagString::PERCENT_SIGN});
            mainLoadPercentage = 85;
        } else if (!js5Archive12->fetchAll()) {
            mainLoadSecondaryText = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{LocalizedText::MAINLOAD130, JagString::parseInt(js5Archive12->getPercentageComplete() / 10 + 75), JagString::PERCENT_SIGN});
            mainLoadPercentage = 85;
        } else if (!js5Archive13->fetchAll()) {
            mainLoadSecondaryText = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{LocalizedText::MAINLOAD130, JagString::parseInt(js5Archive13->getPercentageComplete() / 20 + 85), JagString::PERCENT_SIGN});
            mainLoadPercentage = 85;
        } else if (js5Archive23->isGroupReady(DETAILS)) {
            MapList::init(Sprites::mapfunctions, js5Archive23);
            mainLoadPercentage = 95;
            mainLoadSecondaryText = LocalizedText::MAINLOAD130B;
            mainLoadState = 135;
        } else {
            mainLoadSecondaryText = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{LocalizedText::MAINLOAD130, JagString::parseInt(js5Archive23->getPercentageComplete(DETAILS) / 10 + 90), JagString::PERCENT_SIGN});
            mainLoadPercentage = 85;
        }
    } else if (mainLoadState == 135) {
        percentage = WorldList::fetch();
        if (percentage == -1) {
            mainLoadPercentage = 95;
            mainLoadSecondaryText = LocalizedText::MAINLOAD135;
        } else if ((percentage == 7) || (percentage == 9)) {
            error(jvm::String("worldlistfull"));
            setGameState(1000);
        } else if (WorldList::loaded) {
            mainLoadSecondaryText = LocalizedText::MAINLOAD135B;
            mainLoadState = 140;
            mainLoadPercentage = 96;
        } else {
            error(jvm::String("worldlistio_") + jvm::str(percentage));
            setGameState(1000);
        }
    } else if (mainLoadState == 140) {
        LoginManager::loginScreenId = js5Archive3->getGroupId(LOGINSCREEN);
        js5Archive5->discardNames(false);
        js5Archive6->discardNames(true);
        js5Archive8->discardNames(true);
        js5Archive13->discardNames(true);
        js5Archive10->discardNames(true);
        js5Archive3->discardNames(true);
        mainLoadPercentage = 97;
        mainLoadSecondaryText = LocalizedText::MAINLOAD140;
        mainLoadState = 150;
        clean_ = true;
    } else if (mainLoadState == 150) {
        MaterialManager::initNoiseTextures();
        if (Preferences::safeMode) {
            Preferences::windowMode = 0;
            Preferences::antiAliasingMode = 0;
            Preferences::favoriteWorlds = 0;
            Preferences::buildArea = 0;
        }
        Preferences::safeMode = true;
        Preferences::write(GameShell::signLink);
        DisplayMode::setWindowMode(false, Preferences::favoriteWorlds, -1, -1);
        mainLoadPercentage = 100;
        mainLoadState = 160;
        mainLoadSecondaryText = LocalizedText::MAINLOAD150B;
    } else if (mainLoadState == 160) {
        InterfaceList::resetToLoginScreen(true);
    }
}

void client::mainLoop() {
    if (gameState == 1000) {
        return;
    }
    loop++;
    if (loop % 1000 == 1) {
        jvm::Ref<jext::java_util_GregorianCalendar> gregorianCalendar = jvm::jnew<jext::java_util_GregorianCalendar>();
        MiniMenu::gregorianDateSeed = [&]() -> int { int seq2 = [&]() -> int { int seq1 = gregorianCalendar->get(jext::java_util_Calendar::HOUR_OF_DAY) * 600; return seq1 + gregorianCalendar->get(jext::java_util_Calendar::MINUTE) * 10; }(); return seq2 + gregorianCalendar->get(jext::java_util_Calendar::SECOND) / 6; }();
        aRandom1->setSeed((int64_t)MiniMenu::gregorianDateSeed);
        (void)0;
    }
    js5NetworkLoop();
    if (js5MasterIndex != nullptr) {
        js5MasterIndex->processResourceProviders();
    }
    MidiPlayer::loop();
    audioLoop();
    Keyboard::loop();
    Mouse::loop();
    if (GlRenderer::enabled) {
        GlCleaner::process();
    }
    if (mouseWheel != nullptr) {
        int wheelRotation = mouseWheel->getRotation();
        MouseWheel::wheelRotation = wheelRotation + PadFocus::takeWheel();  // not in Java: the controller's
    }
    if (gameState == 0) {
        mainLoad();
        GameShell::resetTimer();
    } else if (gameState == 5) {
        mainLoad();
        GameShell::resetTimer();
    } else if ((gameState == 25) || (gameState == 28)) {
        LoginManager::rebuildMap();
    }
    if (gameState == 10) {
        mainUpdate();
        CreateManager::loop();
        LoginManager::loopAuto();
        LoginManager::loop();
    } else if (gameState == 30) {
        Protocol::loop();
    } else if (gameState == 40) {
        LoginManager::loop();
        if (LoginManager::reply != -3) {
            if (LoginManager::reply == 15) {
                LoginManager::reconnect();
            } else if (LoginManager::reply != 2) {
                LoginManager::processLogout();
            }
        }
    }
}

// static initializers, in Java's textual order
void client::clinit() {
    cacheIndexes = jvm::JArray<jvm::Ref<BufferedFile> >(28);
    js5Providers = jvm::JArray<jvm::Ref<Js5CachedResourceProvider> >(28);
    aRandom1 = jvm::jnew<jvm::JRandom>();
    JS5_ARCHIVE_WEIGHTS = jvm::JArray<int>{4, 4, 1, 2, 6, 4, 2, 49, 2, 2, 2, 2, 2, 2, 2, 2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1};
    LOADING_PERCENT_PREFIX = JagString::parse(jvm::String("<br>(X"));
    SETTINGS = JagString::parse(jvm::String("settings"));
    LOGINSCREEN = JagString::parse(jvm::String("loginscreen"));
    ZERO_PERCENT = JagString::parse(jvm::String("0(U"));
    HUFFMAN_GROUP = JagString::parse(jvm::String("huffman"));
    DETAILS = JagString::parse(jvm::String("details"));
    BROWSER_REFRESH_CMD = JagString::parse(jvm::String("tbrefresh"));
    BROWSER_SHOW_AD_CMD = JagString::parse(jvm::String("showVideoAd"));
    TITLE_SONG = JagString::parse(jvm::String("scape main"));
    DEFAULT_STATUS_TEXT = JagString::parse(jvm::String(""));
    mainLoadSecondaryText = client::DEFAULT_STATUS_TEXT;
    locRecolorPalette = jvm::JArray<int16_t>(256);
    npcRecolorPalette = jvm::JArray<int16_t>(256);
    objRecolorPalette = jvm::JArray<int16_t>(256);
}

} // namespace rt4
