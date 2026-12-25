#ifndef RT4_CLIENT_H
#define RT4_CLIENT_H

#include "jvm/jvm.h"
#include "rt4/gen/JavaExternals.h"
#include "rt4/GameShell.h"

namespace rt4 {

class AudioChannel;
class Buffer;
class BufferedFile;
class BufferedSocket;
class Cache;
class JagString;
class Js5;
class Js5CacheQueue;
class Js5CachedResourceProvider;
class Js5MasterIndex;
class Js5NetQueue;
class MidiPcmStream;
class MixerPcmStream;
class MouseWheel;
class PcmResampler;
class PrivilegedRequest;

class client : public GameShell {
public:
    static jvm::JArray<jvm::Ref<BufferedFile> > cacheIndexes;
    static jvm::JArray<jvm::Ref<Js5CachedResourceProvider> > js5Providers;
    static jvm::Ref<jvm::JRandom> aRandom1;  // initializer not ported
    static jvm::JArray<int> JS5_ARCHIVE_WEIGHTS;
    static jvm::Ref<JagString> LOADING_PERCENT_PREFIX;
    static jvm::Ref<JagString> SETTINGS;
    static jvm::Ref<JagString> LOGINSCREEN;
    static jvm::Ref<JagString> ZERO_PERCENT;
    static jvm::Ref<JagString> HUFFMAN_GROUP;
    static jvm::Ref<JagString> DETAILS;
    static jvm::Ref<JagString> BROWSER_REFRESH_CMD;
    static jvm::Ref<JagString> BROWSER_SHOW_AD_CMD;
    static jvm::Ref<JagString> TITLE_SONG;
    static jvm::Ref<JagString> DEFAULT_STATUS_TEXT;
    static jvm::Ref<JagString> mainLoadSecondaryText;
    static jvm::Ref<Js5> js5Archive23;
    static int worldListId;
    static int modeWhere;
    static int modeWhat;
    static bool advertSuppressed;
    static int language;
    static bool javaScript;
    static bool objectTag;
    static int game;
    static int country;
    static bool haveIe6;
    static int affiliate;
    static jvm::Ref<JagString> settings;
    static jvm::Ref<client> instance;
    static jvm::Ref<AudioChannel> musicChannel;
    static jvm::Ref<MouseWheel> mouseWheel;
    static jvm::Ref<AudioChannel> soundChannel;
    static jvm::Ref<Js5NetQueue> js5NetQueue;
    static jvm::Ref<Js5CacheQueue> js5CacheQueue;
    static jvm::Ref<BufferedFile> cacheData;
    static jvm::Ref<BufferedFile> cacheMasterIndex;
    static jvm::Ref<BufferedFile> uid;
    static int gameState;
    static bool clean_;
    static int js5ConnectDelay;
    static int defaultPort;
    static int alternatePort;
    static int port;
    static int worldListDefaultPort;
    static int worldListPort;
    static jvm::Ref<Js5MasterIndex> js5MasterIndex;
    static jvm::Ref<Js5> js5Archive0;
    static jvm::Ref<Js5> js5Archive1;
    static jvm::Ref<Js5> js5Archive2;
    static jvm::Ref<Js5> js5Archive3;
    static jvm::Ref<Js5> js5Archive4;
    static jvm::Ref<Js5> js5Archive5;
    static jvm::Ref<Js5> js5Archive6;
    static jvm::Ref<Js5> js5Archive7;
    static jvm::Ref<Js5> js5Archive8;
    static jvm::Ref<Js5> js5Archive9;
    static jvm::Ref<Js5> js5Archive10;
    static jvm::Ref<Js5> js5Archive11;
    static jvm::Ref<Js5> js5Archive12;
    static jvm::Ref<Js5> js5Archive13;
    static jvm::Ref<Js5> js5Archive14;
    static jvm::Ref<Js5> js5Archive15;
    static jvm::Ref<Js5> js5Archive16;
    static jvm::Ref<Js5> js5Archive17;
    static jvm::Ref<Js5> js5Archive18;
    static jvm::Ref<Js5> js5Archive19;
    static jvm::Ref<Js5> js5Archive20;
    static jvm::Ref<Js5> js5Archive21;
    static jvm::Ref<Js5> js5Archive22;
    static jvm::Ref<Js5> js5Archive24;
    static jvm::Ref<Js5> js5Archive25;
    static jvm::Ref<Js5> js5Archive26;
    static jvm::Ref<Js5> js5Archive27;
    static int mainLoadPercentage;
    static int mainLoadState;
    static jvm::Ref<Cache> masterCache;
    static jvm::Ref<MidiPcmStream> musicStream;
    static jvm::Ref<MixerPcmStream> soundStream;
    static jvm::Ref<PcmResampler> resampler;
    static int js5PrevErrors;
    static jvm::String worldListHostname;
    static int worldListAlternatePort;
    static jvm::String hostname;
    static jvm::JArray<int16_t> scriptRecolorPalette;
    static jvm::JArray<int16_t> locRecolorPalette;
    static jvm::JArray<int16_t> npcRecolorPalette;
    static jvm::JArray<int16_t> objRecolorPalette;
    static jvm::Ref<PrivilegedRequest> js5SocketRequest;
    static jvm::Ref<BufferedSocket> js5Socket;
    static int js5ConnectState;
    static int64_t js5ConnectTime;
    static int64_t firstGc;
    static int64_t prevGc;
    static int loop;
    static jvm::Ref<JagString> mainLoadPrimaryText;
    static int peakMapFilesMissing;
    static int peakLocModelsMissing;
    static int startupClientMode;

    client();
    virtual ~client();

    static void main_(jvm::JArray<jvm::String> args);
    static void printUsage(jvm::String reason);
    static void clean();
    static void setGameState(int state);
    static jvm::Ref<Js5> createJs5(bool discardPacked, bool prefetchAll, bool discardUnpacked, int archive);
    static void unloadSoft();
    static void unload();
    static void audioLoop();
    static void writeUid(jvm::Ref<Buffer> buffer);
    // Not ported: saveScreenshot. Only the plugin API calls it, and the port has no plugins.
    static void reloadResourcesOnDisplayModeChange();
    static void resetGameSessionState();
    static void reinitAudio();
    static void clearScene();
    static void topBannerRefresh();
    static bool showVideoAd();
    virtual void mainRedraw() override;
    virtual void mainQuit() override;
    virtual void init() override;
    virtual void mainInit() override;
    virtual void reset() override;
    void setJs5Response(int response);
    void mainUpdate();
    void js5NetworkLoop();
    void js5Connect();
    void mainLoad();
    virtual void mainLoop() override;

    static void clinit();
};

} // namespace rt4

#endif
