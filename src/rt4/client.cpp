// rt4/client.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/client.h"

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

// ---- client ----------------------------------------------------------------

jvm::JArray<jvm::Ref<BufferedFile> > client::cacheIndexes;
jvm::JArray<jvm::Ref<Js5CachedResourceProvider> > client::js5Providers;
jvm::Ref<jvm::JRandom> client::aRandom1;
jvm::JArray<jint> client::JS5_ARCHIVE_WEIGHTS;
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
jint client::worldListId = 1;
jint client::modeWhere = 0;
jint client::modeWhat = 0;
jboolean client::advertSuppressed = false;
jint client::language = 0;
jboolean client::javaScript = false;
jboolean client::objectTag = false;
jint client::game = 0;
jint client::country;
jboolean client::haveIe6 = false;
jint client::affiliate = 0;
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
jint client::gameState = 0;
jboolean client::clean_ = false;
jint client::js5ConnectDelay = 0;
jint client::defaultPort;
jint client::alternatePort;
jint client::port;
jint client::worldListDefaultPort;
jint client::worldListPort;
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
jint client::mainLoadPercentage = 10;
jint client::mainLoadState = 0;
jvm::Ref<Cache> client::masterCache;
jvm::Ref<MidiPcmStream> client::musicStream;
jvm::Ref<MixerPcmStream> client::soundStream;
jvm::Ref<PcmResampler> client::resampler;
jint client::js5PrevErrors = 0;
jvm::String client::worldListHostname;
jint client::worldListAlternatePort;
jvm::String client::hostname;
jvm::JArray<jshort> client::scriptRecolorPalette;
jvm::JArray<jshort> client::locRecolorPalette;
jvm::JArray<jshort> client::npcRecolorPalette;
jvm::JArray<jshort> client::objRecolorPalette;
jvm::Ref<PrivilegedRequest> client::js5SocketRequest;
jvm::Ref<BufferedSocket> client::js5Socket;
jint client::js5ConnectState = 0;
jlong client::js5ConnectTime;
jlong client::firstGc = INT64_C(0);
jlong client::prevGc = INT64_C(0);
jint client::loop = 0;
jvm::Ref<JagString> client::mainLoadPrimaryText;
jint client::peakMapFilesMissing = 1;
jint client::peakLocModelsMissing = 1;
jint client::startupClientMode;

client::client() {
}

client::~client() {
}

// client!client.main ([Ljava/lang/String;)V
void client::main_(jvm::JArray<jvm::String> args) {
    RT4_NOT_PORTED("client.main(String[])");
    /* Java:
    {
    try {
      String configPath = GlobalConfig.EXTENDED_CONFIG_PATH;
      boolean helpRequested = false;

      for (int i = 0; i < args.length; i++) {
        if ("--config".equals(args[i]) && i + 1 < args.length) {
          configPath = args[i + 1];
          i++; // Skip next argument since it's the config file path
        } else if ("--help".equals(args[i])) {
          helpRequested = true;
        }
      }

      if (helpRequested) {
        System.out.println("Usage: java path-to-jar.jra [--config <path>] [--help]");
        System.out.println("Custom Options:");
        System.out.println("  --config <path>  Path to the configuration file.");
        System.out.println("  --help               Display this help message.");
        System.out.println("\nDefault Arguments:");
        System.out.println("  worldListId: Identifier for the world list, usually an integer.");
        System.out.println("  modeWhat: Operational mode, where 'live' is normal operation, 'rc' for release candidate, and 'wip' for work-in-progress.");
        System.out.println("  language: Language setting, like 'english' or 'german'.");
        System.out.println("  game: Game version identifier, e.g., 'game0' or 'game1'.");
        System.out.println("\nThese arguments are kept for authentic purposes, reflecting original application parameters.");
        return;
      }

      System.out.println("Loading config path " + configPath);
      GlobalJsonConfig.load(configPath);
    } catch (Exception ex) {
      ex.printStackTrace();
    }
        try {
            if (args.length != 4) {
                args = new String[4];
                args[0] = "1";
                args[1] = "live";
                args[2] = "english";
                args[3] = "game0";
                // Static131.method2577("argument count");
            }
            int languageId = -1;
            worldListId = Integer.parseInt(args[0]);
            if (GlobalJsonConfig.instance != null) {
                worldListId = GlobalJsonConfig.instance.world;
            }
            modeWhere = 2;
            if (args[1].equals("live")) {
                modeWhat = 0;
            } else if (args[1].equals("rc")) {
                modeWhat = 1;
            } else if (args[1].equals("wip")) {
                modeWhat = 2;
            } else {
                printUsage("modewhat");
            }
            advertSuppressed = false;
            try {
                byte[] langBytes = args[2].getBytes(StandardCharsets.ISO_8859_1);
                languageId = LangUtils.getLanguageId(JagString.decodeString(langBytes, langBytes.length, 0));
            } catch (Exception ignored) {
            }
            if (languageId != -1) {
                language = languageId;
            } else if (args[2].equals("english")) {
                language = 0;
            } else if (args[2].equals("german")) {
                language = 1;
            } else {
                printUsage("language");
            }
            LocalizedText.setLanguage(language);
            javaScript = false;
            objectTag = false;
            if (args[3].equals("game0")) {
                game = 0;
            } else if (args[3].equals("game1")) {
                game = 1;
            } else {
                printUsage("game");
            }
            country = 0;
            haveIe6 = false;
            affiliate = 0;
            settings = JagString.EMPTY;
            client c = new client();
            instance = c;
            c.startApplication(modeWhat + 32, "runescape");
            GameShell.frame.setLocationRelativeTo(null);
            GameShell.frame.setSize(1024, 768); // set a reasonable size by default
        } catch (Exception ex) {
            TracingException.report(null, ex);
        }
    }
    */
}

// client!kd.a (Ljava/lang/String;B)V
void client::printUsage(jvm::String reason) {
    RT4_NOT_PORTED("client.printUsage(String)");
    /* Java:
    {
        System.out.println("Bad " + reason + ", Usage: worldid, <live/rc/wip>, <english/german>, <game0/game1>");
        System.exit(1);
    }
    */
}

// client!re.a (I)V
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

// client!pl.a (II)V
void client::setGameState(jint state) {
    if (state == 30) {
        (void)0;
    }
    if (client::gameState == state) {
        return;
    }
    if (client::gameState == 0) {
        LoadingBarAwt::clear();
    }
    if (state == 40) {
        LoginManager::clear();
    }
    jboolean enteringTitleScreen = (state == 5) || (state == 10) || (state == 28);
    if (state != 40 && Protocol::previousSocket != nullptr) {
        Protocol::previousSocket->close();
        Protocol::previousSocket = nullptr;
    }
    if ((state == 25) || (state == 28)) {
        LoginManager::missingLocModelCount = 0;
        client::peakMapFilesMissing = 1;
        LoginManager::loadingScreenState = 0;
        client::peakLocModelsMissing = 1;
        LoginManager::mapFilesMissingCount = 0;
        WorldMap::clear(true);
    }
    if ((state == 25) || (state == 10)) {
        client::topBannerRefresh();
    }
    if (state == 5) {
        TitleScreen::load(client::js5Archive8);
    } else {
        TitleScreen::clear();
    }
    jboolean wasTitleScreen = (client::gameState == 5) || (client::gameState == 10) || (client::gameState == 28);
    if (wasTitleScreen != enteringTitleScreen) {
        if (enteringTitleScreen) {
            MusicPlayer::groupId = MusicPlayer::titleSong;
            if (Preferences::musicVolume == 0) {
                MidiPlayer::playFadeOut();
            } else {
                MidiPlayer::playFadeOut(MusicPlayer::titleSong, client::js5Archive6, Preferences::musicVolume);
            }
            client::js5NetQueue->writeLoggedIn(false);
        } else {
            MidiPlayer::playFadeOut();
            client::js5NetQueue->writeLoggedIn(true);
        }
    }
    if (GlRenderer::enabled && ((state == 25) || (state == 28) || (state == 40))) {
        GlRenderer::draw();
    }
    client::gameState = state;
}

// client!al.a (ZZZIZ)Lclient!ve;
jvm::Ref<Js5> client::createJs5(jboolean discardPacked, jboolean prefetchAll, jboolean discardUnpacked, jint archive) {
    jvm::Ref<Cache> cache = nullptr;
    if (client::cacheData != nullptr) {
        cache = jvm::jnew<Cache>(archive, client::cacheData, client::cacheIndexes[archive], 1000000);
    }
    client::js5Providers[archive] = client::js5MasterIndex->getResourceProvider(archive, client::masterCache, cache);
    if (prefetchAll) {
        client::js5Providers[archive]->prefetchAll();
    }
    return jvm::jnew<Js5>(client::js5Providers[archive], discardPacked, discardUnpacked);
}

// client!je.h (I)V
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

// client!rj.f (B)V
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
    if (client::modeWhat != 0) {
        for (jint i = 0; i < Player::glPaddingBuffers.length(); i++) {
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
    client::js5Archive0->discardUnpacked();
    client::js5Archive1->discardUnpacked();
    client::js5Archive3->discardUnpacked();
    client::js5Archive4->discardUnpacked();
    client::js5Archive5->discardUnpacked();
    client::js5Archive6->discardUnpacked();
    client::js5Archive7->discardUnpacked();
    client::js5Archive8->discardUnpacked();
    client::js5Archive10->discardUnpacked();
    client::js5Archive11->discardUnpacked();
    client::js5Archive12->discardUnpacked();
    HitBarList::hitBars->clear();
}

// client!id.b (I)V
void client::audioLoop() {
    if (client::soundChannel != nullptr) {
        client::soundChannel->loop();
    }
    if (client::musicChannel != nullptr) {
        client::musicChannel->loop();
    }
}

// client!la.a (Lclient!wa;Z)V
void client::writeUid(jvm::Ref<Buffer> buffer) {
    jvm::JArray<jbyte> uidBytes = jvm::JArray<jbyte>(24);
    if (client::uid != nullptr) {
        try {
            client::uid->seek(INT64_C(0));
            client::uid->read(uidBytes);
            jint i = 0;
            for (i = 0; i < 24 && uidBytes[i] == 0; i++) {
            }
            if (i >= 24) {
                throw jvm::IOException();
            }
        } catch (const jvm::Exception&) {
            for (jint j = 0; j < 24; j++) {
                uidBytes[j] = (jbyte)-1;
            }
        }
    }
    buffer->pdata(uidBytes, 24);
}

void client::saveScreenshot(jvm::String filename, jvm::JArray<jvm::String> subfolders) {
    RT4_NOT_PORTED("client.saveScreenshot(String, String)");
    /* Java:
    {
        String homeDirOverride = System.getProperty("clientHomeOverride");
        String homeDir = null;
        String osNameRaw = "";
        String osName = "";
        try {
            osNameRaw = System.getProperty("os.name");
        } catch (Exception ignored) {
            osNameRaw = "Unknown";
        }
        osName = osNameRaw.toLowerCase();
        if (homeDirOverride != null) {
            homeDir = homeDirOverride;
        } else {
            try {
                if (homeDir == null)
                    homeDir = System.getProperty("user.home") + File.separatorChar;

                if (osName.startsWith("linux")) {
                    String xdgHome = System.getenv("XDG_DATA_HOME");

                    if (xdgHome != null) {
                        homeDir = xdgHome + "/2009scape/";
                    } else {
                        homeDir += ".local/share/2009scape/";
                    }
                } else if (osName.startsWith("mac")) {
                    homeDir += "Library/Application Support/2009scape/";
                } else if (osName.startsWith("windows")) {
                    homeDir += "2009scape\\";
                }
            } catch (Exception ex) {
            }
        }

        String subfolderPath = String.join(File.separator, subfolders);
        if (!subfolderPath.isEmpty()) {
            subfolderPath += File.separator;
        }

        File outputFolder = new File(homeDir + File.separatorChar + "screenshots" + File.separatorChar + subfolderPath);
        if (!outputFolder.exists()){
            outputFolder.mkdirs();
        }

        try {
            Window window = KeyboardFocusManager.getCurrentKeyboardFocusManager().getFocusedWindow();
            if (window == null) {
                return;
            }
            Point point = window.getLocationOnScreen();
            int x = (int) point.getX();
            int y = (int) point.getY();
            int w = window.getWidth();
            int h = window.getHeight();
            Robot robot = new Robot(window.getGraphicsConfiguration().getDevice());
            Rectangle captureSize = new Rectangle(x, y, w, h);
            BufferedImage image = robot.createScreenCapture(captureSize);
            File outputFile = new File(outputFolder, filename);
            ImageIO.write(image, "png", outputFile);
        } catch (Exception e) {
            e.printStackTrace();
        }
    }
    */
}

// client!lb.a (Z)V
void client::reloadResourcesOnDisplayModeChange() {
    SceneGraph::clear();
    MiniMap::sprite = nullptr;
    LightingManager::minimapRenderedPlane = -1;
    client::unload();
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
    for (jint i = 0; i < 2048; i++) {
        jvm::Ref<Player> player = PlayerList::players[i];
        if (player != nullptr) {
            player->attachment = nullptr;
        }
    }
    if (GlRenderer::enabled) {
        ShadowManager::init();
        ParticleSystem::load();
    }
    Fonts::load(client::js5Archive13, client::js5Archive8);
    Sprites::load(client::js5Archive8);
    LoginManager::menuBottomEdgeSprite = nullptr;
    LoginManager::menuHeaderFillSprite = nullptr;
    LoginManager::menuSideFillSprite = nullptr;
    LoginManager::menuBottomFillSprite = nullptr;
    LoginManager::menuHeaderEdgeSprite = nullptr;
    if (client::gameState == 5) {
        TitleScreen::load(client::js5Archive8);
    }
    if (client::gameState == 10) {
        InterfaceList::resetToLoginScreen(false);
    }
    if (client::gameState == 30) {
        client::setGameState(25);
    }
}

// client!tk.a (Z)V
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
    jint i = 0;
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
    Camera::yawTarget = (jdouble)((jvm::d2i((jvm::mathRandom() * 20.0)) - 10) & 0x7FF);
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
            for (jint x = 0; x < 104; x++) {
                for (jint y = 0; y < 104; y++) {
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
    PlayerAppearance::DEFAULT->set(jvm::JArray<jint>{0, 0, 0, 0, 0}, -1, false, nullptr, -1);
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
    client::scriptRecolorPalette = client::locRecolorPalette = client::npcRecolorPalette = client::objRecolorPalette = jvm::JArray<jshort>(256);
    LoginManager::clearLoginScreenSprites();
    InterfaceList::useStyledMenu = false;
    ClientProt::sendWindowDetails();
}

// client!rc.d (I)V
void client::reinitAudio() {
    if (client::musicChannel != nullptr) {
        client::musicChannel->quit();
    }
    if (client::soundChannel != nullptr) {
        client::soundChannel->quit();
    }
    AudioChannel::init(Preferences::stereo);
    client::musicChannel = AudioChannel::create(GlobalConfig::AUDIO_SAMPLE_RATE, GameShell::signLink, GameShell::canvas, 0);
    client::musicChannel->setStream(client::musicStream);
    client::soundChannel = AudioChannel::create(2048, GameShell::signLink, GameShell::canvas, 1);
    client::soundChannel->setStream(client::soundStream);
}

// client!ag.j (I)V
void client::clearScene() {
    SceneGraph::clear();
    for (jint i = 0; i < 4; i++) {
        PathFinder::collisionMaps[i]->clear();
    }
    (void)0;
}

// client!jj.a (Z)V
void client::topBannerRefresh() {
    if (!client::advertSuppressed && client::modeWhere != 2) {
        try {
            client::BROWSER_REFRESH_CMD->browserControlCall(client::instance);
        } catch (const jvm::Throwable&) {
        }
    }
}

// client!gn.a (Z)Z
jboolean client::showVideoAd() {
    if (client::objectTag) {
        try {
            client::BROWSER_SHOW_AD_CMD->browserControlCall(GameShell::signLink->applet);
            return true;
        } catch (const jvm::Throwable&) {
        }
    }
    return false;
}

// client!client.f (I)V
void client::mainRedraw() {
    RT4_NOT_PORTED("client.mainRedraw()");
    /* Java:
    {
        if(DisplayMode.resizableSD && !GlRenderer.enabled){
            GameShell.fullRedraw = true;
            InterfaceList.fullRedrawAllInterfaces();
        }
        if (gameState == 1000) {
            return;
        }
        boolean songStarted = MidiPlayer.tryStartLoadedSong();
        if (songStarted && MidiPlayer.jingle && musicChannel != null) {
            musicChannel.forceClose();
        }
        if ((gameState == 30 || gameState == 10) && (GameShell.replaceCanvas || DisplayMode.canvasReplaceTime != 0L && DisplayMode.canvasReplaceTime < MonotonicClock.currentTimeMillis())) {
            DisplayMode.setWindowMode(GameShell.replaceCanvas, DisplayMode.getWindowMode(), Preferences.fullScreenWidth, Preferences.fullScreenHeight);
        }
        int w;
        int h;
        if (GameShell.fullScreenFrame == null) {
            Container container;
            if (GameShell.fullScreenFrame != null) {
                container = GameShell.fullScreenFrame;
            } else if (GameShell.frame == null) {
                container = GameShell.signLink.applet;
            } else {
                container = GameShell.frame;
            }
            w = container.getSize().width;
            h = container.getSize().height;
            if (container == GameShell.frame) {
                Insets insets = GameShell.frame.getInsets();
                w -= insets.right + insets.left;
                h -= insets.top + insets.bottom;
            }
            if (w != GameShell.frameWidth || h != GameShell.frameHeight) {
                GameShell.updateCanvasSize();
                DisplayMode.canvasReplaceTime = MonotonicClock.currentTimeMillis() + 500L;
            }
        }
        /\**
         *  If the game is running in fullscreen mode and focus is lost, by alt tab or ctrl alt tab, the client exits
         *  fullscreen mode and enters window mode.
         *  This line can also be used to launch back into full screen when out of focus and refocused by sending mode 3
         *  with the right width and height, by Preference.width and Preference.height for exmaple.
         *\/
        if (GameShell.fullScreenFrame != null && !GameShell.focus && (gameState == 30 || gameState == 10)) {
            DisplayMode.setWindowMode(false, Preferences.favoriteWorlds, -1, -1);
        }
        boolean fullRedraw = false;
        if (GameShell.fullRedraw) {
            fullRedraw = true;
            GameShell.fullRedraw = false;
        }
        if (fullRedraw) {
            GameShell.paintFrameLetterbox(); // Creates a black background for SD Mode gameplay frame to render on top of.
        }
        if (GlRenderer.enabled) {
            for (w = 0; w < 100; w++) {
                InterfaceList.rectangleDirty[w] = true;
            }
        }
        if (gameState == 0) {
            LoadingBarAwt.render(null, fullRedraw, mainLoadSecondaryText, mainLoadPercentage);
        } else if (gameState == 5) {
            LoadingBar.render(false, Fonts.b12Full);
        } else if (gameState == 10) {
            InterfaceList.updateLoginScreen();
        } else if (gameState == 25 || gameState == 28) {
            if (LoginManager.loadingScreenState == 1) {
                if (peakMapFilesMissing < LoginManager.mapFilesMissingCount) {
                    peakMapFilesMissing = LoginManager.mapFilesMissingCount;
                }
                w = (peakMapFilesMissing - LoginManager.mapFilesMissingCount) * 50 / peakMapFilesMissing;
                Fonts.drawTextOnScreen(false, JagString.concatenate(new JagString[]{LocalizedText.LOADING, LOADING_PERCENT_PREFIX, JagString.parseInt(w), Cs1ScriptRunner.CACHE_STAT_SUFFIX}));
            } else if (LoginManager.loadingScreenState == 2) {
                if (peakLocModelsMissing < LoginManager.missingLocModelCount) {
                    peakLocModelsMissing = LoginManager.missingLocModelCount;
                }
                w = (peakLocModelsMissing - LoginManager.missingLocModelCount) * 50 / peakLocModelsMissing + 50;
                Fonts.drawTextOnScreen(false, JagString.concatenate(new JagString[]{LocalizedText.LOADING, LOADING_PERCENT_PREFIX, JagString.parseInt(w), Cs1ScriptRunner.CACHE_STAT_SUFFIX}));
            } else {
                Fonts.drawTextOnScreen(false, LocalizedText.LOADING);
            }
        } else if (gameState == 30) {
            LoginManager.processInterface();
        } else if (gameState == 40) {
            Fonts.drawTextOnScreen(false, JagString.concatenate(new JagString[]{LocalizedText.CONLOST, JagString.LINE_BREAK, LocalizedText.ATTEMPT_TO_REESTABLISH}));
        }
        if (GlRenderer.enabled && gameState != 0) {
            GlRenderer.swapBuffers();
            for (w = 0; w < InterfaceList.rectangles; w++) {
                InterfaceList.rectangleRedraw[w] = false;
            }
        } else {
            Graphics graphics;
            if ((gameState == 30 || gameState == 10) && Cheat.rectDebug == 0 && !fullRedraw) {
                try {
                    graphics = GameShell.canvas.getGraphics();
                    for (h = 0; h < InterfaceList.rectangles; h++) {
                        if (InterfaceList.rectangleRedraw[h]) {
                            SoftwareRaster.frameBuffer.drawAt(InterfaceList.rectangleWidth[h], InterfaceList.rectangleX[h], InterfaceList.rectangleHeight[h], graphics, InterfaceList.rectangleY[h]);
                            InterfaceList.rectangleRedraw[h] = false;
                        }
                    }
                } catch (Exception ignored) {
                    GameShell.canvas.repaint();
                }
            } else if (gameState != 0) {
                try {
                    graphics = GameShell.canvas.getGraphics();
                    SoftwareRaster.frameBuffer.draw(graphics);
                    for (h = 0; h < InterfaceList.rectangles; h++) {
                        InterfaceList.rectangleRedraw[h] = false;
                    }
                } catch (Exception ignored) {
                    GameShell.canvas.repaint();
                }
            }
        }
        if (clean) {
            clean();
        }
        if (Preferences.safeMode && gameState == 10 && InterfaceList.topLevelInterface != -1) {
            Preferences.safeMode = false;
            Preferences.write(GameShell.signLink);
        }
        PluginRepository.LateDraw();
    }
    */
}

// client!client.c (B)V
void client::mainQuit() {
    RT4_NOT_PORTED("client.mainQuit()");
    /* Java:
    {
        if (GlRenderer.enabled) {
            GlRenderer.quit();
        }
        if (GameShell.fullScreenFrame != null) {
            DisplayMode.exitFullScreen(GameShell.fullScreenFrame, GameShell.signLink);
            GameShell.fullScreenFrame = null;
        }
        if (GameShell.signLink != null) {
            GameShell.signLink.unloadGlNatives(this.getClass());
        }
        if (MouseRecorder.instance != null) {
            MouseRecorder.instance.running = false;
        }
        MouseRecorder.instance = null;
        if (Protocol.socket != null) {
            Protocol.socket.close();
            Protocol.socket = null;
        }
        Keyboard.stop(GameShell.canvas);
        Mouse.stop(GameShell.canvas);
        if (mouseWheel != null) {
            mouseWheel.stop(GameShell.canvas);
        }
        Keyboard.quit();
        Mouse.quit();
        mouseWheel = null;
        if (musicChannel != null) {
            musicChannel.quit();
        }
        if (soundChannel != null) {
            soundChannel.quit();
        }
        js5NetQueue.quit();
        js5CacheQueue.quit();
        try {
            if (cacheData != null) {
                cacheData.close();
            }
            if (cacheIndexes != null) {
                for (int i = 0; i < cacheIndexes.length; i++) {
                    if (cacheIndexes[i] != null) {
                        cacheIndexes[i].close();
                    }
                }
            }
            if (cacheMasterIndex != null) {
                cacheMasterIndex.close();
            }
            if (uid != null) {
                uid.close();
            }
        } catch (IOException ignored) {
        }
    }
    */
}

// client!client.init ()V
void client::init() {
    RT4_NOT_PORTED("client.init()");
    /* Java:
    {
        if (!this.isHostnameValid()) {
            return;
        }
        worldListId = Integer.parseInt(this.getParameter("worldid"));
        modeWhere = Integer.parseInt(this.getParameter("modewhere"));
        if (modeWhere < 0 || modeWhere > 1) {
            modeWhere = 0;
        }
        modeWhat = Integer.parseInt(this.getParameter("modewhat"));
        if (modeWhat < 0 || modeWhat > 2) {
            modeWhat = 0;
        }
        String advertParam = this.getParameter("advertsuppressed");
        advertSuppressed = advertParam != null && advertParam.equals("1");
        try {
            language = Integer.parseInt(this.getParameter("lang"));
        } catch (Exception ignored) {
            language = 0;
        }
        LocalizedText.setLanguage(language);
        String objectTagParam = this.getParameter("objecttag");
        javaScript = objectTagParam != null && objectTagParam.equals("1");
        String jsParam = this.getParameter("js");
        objectTag = jsParam != null && jsParam.equals("1");
        String gameParam = this.getParameter("game");
        if (gameParam != null && gameParam.equals("1")) {
            game = 1;
        } else {
            game = 0;
        }
        try {
            affiliate = Integer.parseInt(this.getParameter("affid"));
        } catch (Exception ignored) {
            affiliate = 0;
        }
        settings = SETTINGS.fromParameters(this);
        if (settings == null) {
            settings = JagString.EMPTY;
        }
        String countryParam = this.getParameter("country");
        if (countryParam != null) {
            try {
                country = Integer.parseInt(countryParam);
            } catch (Exception ignored) {
                country = 0;
            }
        }
        String ie6Param = this.getParameter("haveie6");
        haveIe6 = ie6Param != null && ie6Param.equals("1");
        instance = this;
        this.startApplet(modeWhat + 32);
    }
    */
}

// client!client.g (I)V
void client::mainInit() {
    GameShell::updateCanvasSize();
    client::js5CacheQueue = jvm::jnew<Js5CacheQueue>();
    client::js5NetQueue = jvm::jnew<Js5NetQueue>();
    if (client::modeWhat != 0) {
        Player::glPaddingBuffers = jvm::JArray<jvm::JArray<jbyte> >(50);
    }
    Preferences::read(GameShell::signLink);
    if (client::modeWhere == 0) {
        client::worldListHostname = GlobalConfig::DEFAULT_HOSTNAME;
        client::worldListAlternatePort = GlobalConfig::ALTERNATE_PORT + 1;
        client::worldListDefaultPort = GlobalConfig::DEFAULT_PORT + 1;
    } else if (client::modeWhere == 1) {
        client::worldListHostname = GlobalConfig::DEFAULT_HOSTNAME;
        client::worldListAlternatePort = GlobalConfig::ALTERNATE_PORT + client::worldListId;
        client::worldListDefaultPort = GlobalConfig::DEFAULT_PORT + client::worldListId;
    } else if (client::modeWhere == 2) {
        client::worldListHostname = GlobalConfig::DEFAULT_HOSTNAME;
        client::worldListAlternatePort = GlobalConfig::ALTERNATE_PORT + client::worldListId;
        client::worldListDefaultPort = GlobalConfig::DEFAULT_PORT + client::worldListId;
    }
    if (GlobalJsonConfig::instance != nullptr) {
        client::worldListHostname = GlobalJsonConfig::instance->ip_address;
        client::worldListAlternatePort = GlobalJsonConfig::instance->server_port + client::worldListId;
        client::worldListDefaultPort = GlobalJsonConfig::instance->server_port;
    }
    if (client::game == 1) {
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
    client::alternatePort = client::worldListAlternatePort;
    client::defaultPort = client::worldListDefaultPort;
    client::hostname = client::worldListHostname;
    client::worldListPort = client::worldListDefaultPort;
    client::scriptRecolorPalette = client::locRecolorPalette = client::npcRecolorPalette = client::objRecolorPalette = jvm::JArray<jshort>(256);
    client::port = client::worldListPort;
    if ((SignLink::clientMode == 3 && client::modeWhere != 2) || GlobalConfig::SELECT_DEFAULT_WORLD) {
        Player::worldId = client::worldListId;
    }
    Keyboard::init();
    Keyboard::start(GameShell::canvas);
    Mouse::start(GameShell::canvas);
    client::mouseWheel = MouseWheel::create();
    if (client::mouseWheel != nullptr) {
        client::mouseWheel->start(GameShell::canvas);
    }
    client::startupClientMode = SignLink::clientMode;
    try {
        if (GameShell::signLink->cacheData != nullptr) {
            client::cacheData = jvm::jnew<BufferedFile>(GameShell::signLink->cacheData, 5200, 0);
            for (jint i = 0; i < 28; i++) {
                client::cacheIndexes[i] = jvm::jnew<BufferedFile>(GameShell::signLink->cacheIndexes[i], 6000, 0);
            }
            client::cacheMasterIndex = jvm::jnew<BufferedFile>(GameShell::signLink->cacheMasterIndex, 6000, 0);
            client::masterCache = jvm::jnew<Cache>(255, client::cacheData, client::cacheMasterIndex, 500000);
            client::uid = jvm::jnew<BufferedFile>(GameShell::signLink->uid, 24, 0);
            GameShell::signLink->cacheIndexes = nullptr;
            GameShell::signLink->cacheMasterIndex = nullptr;
            GameShell::signLink->uid = nullptr;
            GameShell::signLink->cacheData = nullptr;
        }
    } catch (const jvm::IOException&) {
        client::uid = nullptr;
        client::cacheData = nullptr;
        client::cacheMasterIndex = nullptr;
        client::masterCache = nullptr;
    }
    client::mainLoadPrimaryText = LocalizedText::GAME0_LOADING;
    if (client::modeWhere != 0) {
    }
    (void)0;
}

// client!client.c (I)V
void client::reset() {
}

// client!client.a (ZI)V
void client::setJs5Response(jint response) {
    client::js5NetQueue->errors++;
    client::js5SocketRequest = nullptr;
    client::js5NetQueue->response = response;
    client::js5Socket = nullptr;
    client::js5ConnectState = 0;
}

// client!client.d (B)V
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
        for (jint n = 0; n < 32768; n++) {
            {
                jvm::Ref<Npc> npc = NpcList::npcs[n];
                if (npc != nullptr) {
                    jbyte properties = npc->type->loginscreenproperties;
                    if ((properties & 0x2) > 0 && npc->movementQueueSize == 0 && jvm::mathRandom() * 1000.0 < 10.0) {
                        jint dx = (jint)jvm::roundD((jvm::mathRandom() * 2.0 - 1.0));
                        jint dy = (jint)jvm::roundD((jvm::mathRandom() * 2.0 - 1.0));
                        if ((dx != 0) || (dy != 0)) {
                            npc->movementQueueSpeed[0] = (jbyte)1;
                            npc->movementQueueX[0] = dx + (npc->xFine >> 7);
                            npc->movementQueueY[0] = dy + (npc->yFine >> 7);
                            [&]() { jvm::Ref<CollisionMap> seq1 = PathFinder::collisionMaps[Player::plane]; jint seq2 = npc->xFine >> 7; jint seq3 = npc->getSize(); seq1->unflagScenery(seq2, seq3, false, 0, npc->getSize(), npc->yFine >> 7); }();
                            if (npc->movementQueueX[0] >= 0 && npc->movementQueueX[0] <= 104 - npc->getSize() && npc->movementQueueY[0] >= 0 && npc->movementQueueY[0] <= 104 - npc->getSize() && PathFinder::collisionMaps[Player::plane]->isPathClear(npc->yFine >> 7, npc->movementQueueY[0], npc->movementQueueX[0], npc->xFine >> 7)) {
                                if (npc->getSize() > 1) {
                                    for (jint tileX = npc->movementQueueX[0]; npc->movementQueueX[0] + npc->getSize() > tileX; tileX++) {
                                        for (jint tileY = npc->movementQueueY[0]; npc->movementQueueY[0] + npc->getSize() > tileY; tileY++) {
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
                    [&]() { jvm::Ref<CollisionMap> seq4 = PathFinder::collisionMaps[Player::plane]; jint seq5 = npc->xFine >> 7; jint seq6 = npc->yFine >> 7; jint seq7 = npc->getSize(); seq4->flagScenery(seq5, false, seq6, seq7, npc->getSize()); }();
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
                                        if (client::loop % 1500 == 0) {
                                            client::topBannerRefresh();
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

// client!client.d (Z)V
void client::js5NetworkLoop() {
    jboolean idle = client::js5NetQueue->loop();
    if (!idle) {
        this->js5Connect();
    }
}

// client!client.h (I)V
void client::js5Connect() {
    if (client::js5PrevErrors < client::js5NetQueue->errors) {
        client::js5ConnectDelay = 5 * 50 * (client::js5NetQueue->errors - 1);
        if (client::defaultPort == client::port) {
            client::port = client::alternatePort;
        } else {
            client::port = client::defaultPort;
        }
        if (client::js5ConnectDelay > 3000) {
            client::js5ConnectDelay = 3000;
        }
        if (client::js5NetQueue->errors >= 2 && client::js5NetQueue->response == 6) {
            this->error(jvm::String("js5connect_outofdate"));
            client::gameState = 1000;
            return;
        }
        if (client::js5NetQueue->errors >= 4 && client::js5NetQueue->response == -1) {
            this->error(jvm::String("js5crc"));
            client::gameState = 1000;
            return;
        }
        if (client::js5NetQueue->errors >= 4 && ((client::gameState == 0) || (client::gameState == 5))) {
            if ((client::js5NetQueue->response == 7) || (client::js5NetQueue->response == 9)) {
                this->error(jvm::String("js5connect_full"));
            } else if (client::js5NetQueue->response > 0) {
                this->error(jvm::String("js5connect"));
            } else {
                this->error(jvm::String("js5io"));
            }
            client::gameState = 1000;
            return;
        }
    }
    client::js5PrevErrors = client::js5NetQueue->errors;
    if (client::js5ConnectDelay > 0) {
        client::js5ConnectDelay--;
        return;
    }
    try {
        if (client::js5ConnectState == 0) {
            if (GlobalJsonConfig::instance != nullptr) {
                client::hostname = GlobalJsonConfig::instance->ip_management;
                client::port = GlobalJsonConfig::instance->server_port + client::worldListId;
            }
            client::js5SocketRequest = GameShell::signLink->openSocket(client::hostname, client::port);
            client::js5ConnectState++;
        }
        if (client::js5ConnectState == 1) {
            if (client::js5SocketRequest->status == 2) {
                this->setJs5Response(1000);
                return;
            }
            if (client::js5SocketRequest->status == 1) {
                client::js5ConnectState++;
            }
        }
        if (client::js5ConnectState == 2) {
            client::js5Socket = jvm::jnew<BufferedSocket>(jvm::jcast<jext::java_net_Socket>(client::js5SocketRequest->result), GameShell::signLink);
            jvm::Ref<Buffer> buffer = jvm::jnew<Buffer>(5);
            buffer->p1(15);
            buffer->p4(530);
            client::js5Socket->write(buffer->data, 5);
            client::js5ConnectState++;
            client::js5ConnectTime = MonotonicClock::currentTimeMillis();
        }
        if (client::js5ConnectState == 3) {
            if ((client::gameState == 0) || (client::gameState == 5) || (client::js5Socket->available() > 0)) {
                jint response = client::js5Socket->read();
                if (response != 0) {
                    this->setJs5Response(response);
                    return;
                }
                client::js5ConnectState++;
            } else if (MonotonicClock::currentTimeMillis() - client::js5ConnectTime > INT64_C(30000)) {
                this->setJs5Response(1001);
                return;
            }
        }
        if (client::js5ConnectState == 4) {
            jboolean loggedOut = (client::gameState == 5) || (client::gameState == 10) || (client::gameState == 28);
            client::js5NetQueue->start(!loggedOut, client::js5Socket);
            client::js5Socket = nullptr;
            client::js5SocketRequest = nullptr;
            client::js5ConnectState = 0;
        }
    } catch (const jvm::IOException&) {
        this->setJs5Response(1002);
    }
}

// client!client.i (I)V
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
    jint i = 0;
    if (client::mainLoadState == 0) {
        jvm::Ref<jext::java_lang_Runtime> runtime = nullptr;
        i = (jint)(INT64_C(0) / INT64_C(1024));
        jlong now = MonotonicClock::currentTimeMillis();
        if (client::firstGc == INT64_C(0)) {
            client::firstGc = now;
        }
        if (i > 16384 && now - client::firstGc < INT64_C(5000)) {
            if (now - client::prevGc > INT64_C(1000)) {
                (void)0;
                client::prevGc = now;
            }
            client::mainLoadPercentage = 5;
            client::mainLoadSecondaryText = LocalizedText::MAINLOAD0;
        } else {
            client::mainLoadSecondaryText = LocalizedText::MAINLOAD0B;
            client::mainLoadState = 10;
            client::mainLoadPercentage = 5;
        }
        return;
    }
    jint percentage = 0;
    if (client::mainLoadState == 10) {
        LightingManager::initLightGrid();
        for (percentage = 0; percentage < 4; percentage++) {
            PathFinder::collisionMaps[percentage] = jvm::jnew<CollisionMap>(104, 104);
        }
        client::mainLoadPercentage = 10;
        client::mainLoadState = 30;
        client::mainLoadSecondaryText = LocalizedText::MAINLOAD10B;
    } else if (client::mainLoadState == 30) {
        if (client::js5MasterIndex == nullptr) {
            client::js5MasterIndex = jvm::jnew<Js5MasterIndex>(client::js5NetQueue, client::js5CacheQueue);
        }
        if (client::js5MasterIndex->isReady()) {
            client::js5Archive0 = client::createJs5(false, true, true, 0);
            client::js5Archive1 = client::createJs5(false, true, true, 1);
            client::js5Archive2 = client::createJs5(true, true, false, 2);
            client::js5Archive3 = client::createJs5(false, true, true, 3);
            client::js5Archive4 = client::createJs5(false, true, true, 4);
            client::js5Archive5 = client::createJs5(true, true, true, 5);
            client::js5Archive6 = client::createJs5(true, false, true, 6);
            client::js5Archive7 = client::createJs5(false, true, true, 7);
            client::js5Archive8 = client::createJs5(false, true, true, 8);
            client::js5Archive9 = client::createJs5(false, true, true, 9);
            client::js5Archive10 = client::createJs5(false, true, true, 10);
            client::js5Archive11 = client::createJs5(false, true, true, 11);
            client::js5Archive12 = client::createJs5(false, true, true, 12);
            client::js5Archive13 = client::createJs5(false, true, true, 13);
            client::js5Archive14 = client::createJs5(false, false, true, 14);
            client::js5Archive15 = client::createJs5(false, true, true, 15);
            client::js5Archive16 = client::createJs5(false, true, true, 16);
            client::js5Archive17 = client::createJs5(false, true, true, 17);
            client::js5Archive18 = client::createJs5(false, true, true, 18);
            client::js5Archive19 = client::createJs5(false, true, true, 19);
            client::js5Archive20 = client::createJs5(false, true, true, 20);
            client::js5Archive21 = client::createJs5(false, true, true, 21);
            client::js5Archive22 = client::createJs5(false, true, true, 22);
            client::js5Archive23 = client::createJs5(true, true, true, 23);
            client::js5Archive24 = client::createJs5(false, true, true, 24);
            client::js5Archive25 = client::createJs5(false, true, true, 25);
            client::js5Archive26 = client::createJs5(true, true, true, 26);
            client::js5Archive27 = client::createJs5(false, true, true, 27);
            client::mainLoadPercentage = 15;
            client::mainLoadSecondaryText = LocalizedText::MAINLOAD30B;
            client::mainLoadState = 40;
        } else {
            client::mainLoadSecondaryText = LocalizedText::MAINLOAD30;
            client::mainLoadPercentage = 12;
        }
    } else if (client::mainLoadState == 40) {
        percentage = 0;
        for (i = 0; i < 28; i++) {
            percentage += client::js5Providers[i]->getIndexPercentageComplete() * client::JS5_ARCHIVE_WEIGHTS[i] / 100;
        }
        if (percentage == 100) {
            client::mainLoadPercentage = 20;
            client::mainLoadSecondaryText = LocalizedText::MAINLOAD40B;
            Sprites::init(client::js5Archive8);
            TitleScreen::init(client::js5Archive8);
            Flames::init(client::js5Archive8);
            client::mainLoadState = 45;
        } else {
            if (percentage != 0) {
                client::mainLoadSecondaryText = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{LocalizedText::CHECKING_FOR_UPDATES, JagString::parseInt(percentage), JagString::PERCENT_SIGN});
            }
            client::mainLoadPercentage = 20;
        }
    } else if (client::mainLoadState == 45) {
        AudioChannel::init(Preferences::stereo);
        client::musicStream = jvm::jnew<MidiPcmStream>();
        client::musicStream->init();
        client::musicChannel = AudioChannel::create(GlobalConfig::AUDIO_SAMPLE_RATE, GameShell::signLink, GameShell::canvas, 0);
        client::musicChannel->setStream(client::musicStream);
        MidiPlayer::init(client::musicStream, client::js5Archive15, client::js5Archive14, client::js5Archive4);
        client::soundChannel = AudioChannel::create(2048, GameShell::signLink, GameShell::canvas, 1);
        client::soundStream = jvm::jnew<MixerPcmStream>();
        client::soundChannel->setStream(client::soundStream);
        client::resampler = jvm::jnew<PcmResampler>(GlobalConfig::AUDIO_SAMPLE_RATE, AudioChannel::sampleRate);
        MusicPlayer::titleSong = client::js5Archive6->getGroupId(client::TITLE_SONG);
        client::mainLoadPercentage = 30;
        client::mainLoadState = 50;
        client::mainLoadSecondaryText = LocalizedText::MAINLOAD45B;
    } else if (client::mainLoadState == 50) {
        percentage = Fonts::getReady(client::js5Archive8, client::js5Archive13);
        i = Fonts::getTotal();
        if (percentage >= i) {
            client::mainLoadSecondaryText = LocalizedText::MAINLOAD50B;
            client::mainLoadPercentage = 35;
            client::mainLoadState = 60;
        } else {
            client::mainLoadSecondaryText = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{LocalizedText::MAINLOAD50, JagString::parseInt(jvm::idiv(percentage * 100, i)), JagString::PERCENT_SIGN});
            client::mainLoadPercentage = 35;
        }
    } else if (client::mainLoadState == 60) {
        percentage = TitleScreen::getReady(client::js5Archive8);
        i = TitleScreen::getTotal();
        if (i <= percentage) {
            client::mainLoadSecondaryText = LocalizedText::MAINLOAD60B;
            client::mainLoadState = 65;
            client::mainLoadPercentage = 40;
        } else {
            client::mainLoadSecondaryText = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{LocalizedText::MAINLOAD60, JagString::parseInt(jvm::idiv(percentage * 100, i)), JagString::PERCENT_SIGN});
            client::mainLoadPercentage = 40;
        }
    } else if (client::mainLoadState == 65) {
        Fonts::load(client::js5Archive13, client::js5Archive8);
        client::mainLoadPercentage = 45;
        client::mainLoadSecondaryText = LocalizedText::MAINLOAD65B;
        client::setGameState(5);
        client::mainLoadState = 70;
    } else if (client::mainLoadState == 70) {
        client::js5Archive2->fetchAll();
        percentage = client::js5Archive2->getPercentageComplete();
        client::js5Archive16->fetchAll();
        percentage += client::js5Archive16->getPercentageComplete();
        client::js5Archive17->fetchAll();
        percentage += client::js5Archive17->getPercentageComplete();
        client::js5Archive18->fetchAll();
        percentage += client::js5Archive18->getPercentageComplete();
        client::js5Archive19->fetchAll();
        percentage += client::js5Archive19->getPercentageComplete();
        client::js5Archive20->fetchAll();
        percentage += client::js5Archive20->getPercentageComplete();
        client::js5Archive21->fetchAll();
        percentage += client::js5Archive21->getPercentageComplete();
        client::js5Archive22->fetchAll();
        percentage += client::js5Archive22->getPercentageComplete();
        client::js5Archive24->fetchAll();
        percentage += client::js5Archive24->getPercentageComplete();
        client::js5Archive25->fetchAll();
        percentage += client::js5Archive25->getPercentageComplete();
        client::js5Archive27->fetchAll();
        percentage += client::js5Archive27->getPercentageComplete();
        if (percentage >= 1100) {
            ParamTypeList::init(client::js5Archive2);
            FloTypeList::init(client::js5Archive2);
            FluTypeList::init(client::js5Archive2);
            IdkTypeList::init(client::js5Archive7, client::js5Archive2);
            LocTypeList::init(client::js5Archive16, client::js5Archive7);
            NpcTypeList::init(client::js5Archive7, client::js5Archive18);
            ObjTypeList::init(client::js5Archive19, Fonts::p11FullSoftware, client::js5Archive7);
            StructTypeList::init(client::js5Archive2);
            SeqTypeList::init(client::js5Archive1, client::js5Archive20, client::js5Archive0);
            BasTypeList::init(client::js5Archive2);
            SpotAnimTypeList::init(client::js5Archive7, client::js5Archive21);
            VarbitTypeList::init(client::js5Archive22);
            VarpTypeList::init(client::js5Archive2);
            InterfaceList::init(client::js5Archive13, client::js5Archive8, client::js5Archive3, client::js5Archive7);
            InvTypeList::init(client::js5Archive2);
            EnumTypeList::init(client::js5Archive17);
            QuickChatPhraseTypeList::init(client::js5Archive25, client::js5Archive24, jvm::jnew<Js5QuickChatCommandDecoder>());
            QuickChatCatTypeList::init(client::js5Archive25, client::js5Archive24);
            LightTypeList::init(client::js5Archive2);
            CursorTypeList::init(client::js5Archive2, client::js5Archive8);
            MsiTypeList::init(client::js5Archive2, client::js5Archive8);
            client::mainLoadPercentage = 50;
            client::mainLoadSecondaryText = LocalizedText::MAINLOAD70B;
            Equipment::init();
            client::mainLoadState = 80;
        } else {
            client::mainLoadSecondaryText = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{LocalizedText::MAINLOAD70, JagString::parseInt(percentage / 11), JagString::PERCENT_SIGN});
            client::mainLoadPercentage = 50;
        }
    } else if (client::mainLoadState == 80) {
        percentage = Sprites::getReady(client::js5Archive8);
        i = Sprites::total();
        if (i > percentage) {
            client::mainLoadSecondaryText = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{LocalizedText::MAINLOAD80, JagString::parseInt(jvm::idiv(percentage * 100, i)), JagString::PERCENT_SIGN});
            client::mainLoadPercentage = 60;
        } else {
            Sprites::load(client::js5Archive8);
            client::mainLoadState = 90;
            client::mainLoadPercentage = 60;
            client::mainLoadSecondaryText = LocalizedText::MAINLOAD80B;
        }
    } else if (client::mainLoadState == 90) {
        if (client::js5Archive26->fetchAll()) {
            jvm::Ref<Js5GlTextureProvider> textureProvider = jvm::jnew<Js5GlTextureProvider>(client::js5Archive9, client::js5Archive26, client::js5Archive8, 20, !Preferences::highDetailTextures);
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
            client::mainLoadSecondaryText = LocalizedText::MAINLOAD90B;
            client::mainLoadState = 100;
            client::mainLoadPercentage = 70;
        } else {
            client::mainLoadSecondaryText = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{LocalizedText::MAINLOAD90, JagString::parseInt(client::js5Archive26->getPercentageComplete()), JagString::PERCENT_SIGN});
            client::mainLoadPercentage = 70;
        }
    } else if (client::mainLoadState == 100) {
        if (Flames::isReady(client::js5Archive8)) {
            client::mainLoadState = 110;
        }
    } else if (client::mainLoadState == 110) {
        MouseRecorder::instance = jvm::jnew<MouseRecorder>();
        GameShell::signLink->startThread(10, MouseRecorder::instance);
        client::mainLoadSecondaryText = LocalizedText::MAINLOAD110B;
        client::mainLoadPercentage = 75;
        client::mainLoadState = 120;
    } else if (client::mainLoadState == 120) {
        if (client::js5Archive10->isFileReady(JagString::EMPTY, client::HUFFMAN_GROUP)) {
            jvm::Ref<HuffmanCodec> codec = jvm::jnew<HuffmanCodec>(client::js5Archive10->fetchFile(JagString::EMPTY, client::HUFFMAN_GROUP));
            WordPack::init(codec);
            client::mainLoadSecondaryText = LocalizedText::MAINLOAD120B;
            client::mainLoadState = 130;
            client::mainLoadPercentage = 80;
        } else {
            client::mainLoadSecondaryText = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{LocalizedText::MAINLOAD120, client::ZERO_PERCENT});
            client::mainLoadPercentage = 80;
        }
    } else if (client::mainLoadState == 130) {
        if (!client::js5Archive3->fetchAll()) {
            client::mainLoadSecondaryText = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{LocalizedText::MAINLOAD130, JagString::parseInt(client::js5Archive3->getPercentageComplete() * 3 / 4), JagString::PERCENT_SIGN});
            client::mainLoadPercentage = 85;
        } else if (!client::js5Archive12->fetchAll()) {
            client::mainLoadSecondaryText = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{LocalizedText::MAINLOAD130, JagString::parseInt(client::js5Archive12->getPercentageComplete() / 10 + 75), JagString::PERCENT_SIGN});
            client::mainLoadPercentage = 85;
        } else if (!client::js5Archive13->fetchAll()) {
            client::mainLoadSecondaryText = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{LocalizedText::MAINLOAD130, JagString::parseInt(client::js5Archive13->getPercentageComplete() / 20 + 85), JagString::PERCENT_SIGN});
            client::mainLoadPercentage = 85;
        } else if (client::js5Archive23->isGroupReady(client::DETAILS)) {
            MapList::init(Sprites::mapfunctions, client::js5Archive23);
            client::mainLoadPercentage = 95;
            client::mainLoadSecondaryText = LocalizedText::MAINLOAD130B;
            client::mainLoadState = 135;
        } else {
            client::mainLoadSecondaryText = JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{LocalizedText::MAINLOAD130, JagString::parseInt(client::js5Archive23->getPercentageComplete(client::DETAILS) / 10 + 90), JagString::PERCENT_SIGN});
            client::mainLoadPercentage = 85;
        }
    } else if (client::mainLoadState == 135) {
        percentage = WorldList::fetch();
        if (percentage == -1) {
            client::mainLoadPercentage = 95;
            client::mainLoadSecondaryText = LocalizedText::MAINLOAD135;
        } else if ((percentage == 7) || (percentage == 9)) {
            this->error(jvm::String("worldlistfull"));
            client::setGameState(1000);
        } else if (WorldList::loaded) {
            client::mainLoadSecondaryText = LocalizedText::MAINLOAD135B;
            client::mainLoadState = 140;
            client::mainLoadPercentage = 96;
        } else {
            this->error(jvm::String("worldlistio_") + jvm::str(percentage));
            client::setGameState(1000);
        }
    } else if (client::mainLoadState == 140) {
        LoginManager::loginScreenId = client::js5Archive3->getGroupId(client::LOGINSCREEN);
        client::js5Archive5->discardNames(false);
        client::js5Archive6->discardNames(true);
        client::js5Archive8->discardNames(true);
        client::js5Archive13->discardNames(true);
        client::js5Archive10->discardNames(true);
        client::js5Archive3->discardNames(true);
        client::mainLoadPercentage = 97;
        client::mainLoadSecondaryText = LocalizedText::MAINLOAD140;
        client::mainLoadState = 150;
        client::clean_ = true;
    } else if (client::mainLoadState == 150) {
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
        client::mainLoadPercentage = 100;
        client::mainLoadState = 160;
        client::mainLoadSecondaryText = LocalizedText::MAINLOAD150B;
    } else if (client::mainLoadState == 160) {
        InterfaceList::resetToLoginScreen(true);
    }
}

// client!client.a (B)V
void client::mainLoop() {
    RT4_NOT_PORTED("client.mainLoop()");
    /* Java:
    {
        if (gameState == 1000) {
            return;
        }
        loop++;
        if (loop % 1000 == 1) {
            GregorianCalendar gregorianCalendar = new GregorianCalendar();
            MiniMenu.gregorianDateSeed = gregorianCalendar.get(Calendar.HOUR_OF_DAY) * 600 + gregorianCalendar.get(Calendar.MINUTE) * 10 + gregorianCalendar.get(Calendar.SECOND) / 6;
            aRandom1.setSeed(MiniMenu.gregorianDateSeed);
            PluginRepository.Update();
        }
        this.js5NetworkLoop();
        if (js5MasterIndex != null) {
            js5MasterIndex.processResourceProviders();
        }
        MidiPlayer.loop();
        audioLoop();
        Keyboard.loop();
        Mouse.loop();
        if (GlRenderer.enabled) {
            GlCleaner.process();
        }
        if (mouseWheel != null) {
            int wheelRotation = mouseWheel.getRotation();
            MouseWheel.wheelRotation = wheelRotation;
        }
        if (gameState == 0) {
            this.mainLoad();
            GameShell.resetTimer();
        } else if (gameState == 5) {
            this.mainLoad();
            GameShell.resetTimer();
        } else if (gameState == 25 || gameState == 28) {
            LoginManager.rebuildMap();
        }
        if (gameState == 10) {
            this.mainUpdate();
            CreateManager.loop();
            LoginManager.loopAuto();
            LoginManager.loop();
        } else if (gameState == 30) {
            Protocol.loop();
        } else if (gameState == 40) {
            LoginManager.loop();
            if (LoginManager.reply != -3) {
                if (LoginManager.reply == 15) {
                    LoginManager.reconnect();
                } else if (LoginManager.reply != 2) {
                    LoginManager.processLogout();
                }
            }
        }
    }
    */
}

// static initializers, in Java's textual order
void client::clinit() {
    cacheIndexes = jvm::JArray<jvm::Ref<BufferedFile> >(28);
    js5Providers = jvm::JArray<jvm::Ref<Js5CachedResourceProvider> >(28);
    aRandom1 = jvm::jnew<jvm::JRandom>();
    JS5_ARCHIVE_WEIGHTS = jvm::JArray<jint>{4, 4, 1, 2, 6, 4, 2, 49, 2, 2, 2, 2, 2, 2, 2, 2, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1};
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
    locRecolorPalette = jvm::JArray<jshort>(256);
    npcRecolorPalette = jvm::JArray<jshort>(256);
    objRecolorPalette = jvm::JArray<jshort>(256);
}


} // namespace rt4
