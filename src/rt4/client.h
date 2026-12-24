// rt4/client.java -> C++11. Hand-ported.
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

// client!client
class client : public GameShell {  // Java class
public:
    static jvm::JArray<jvm::Ref<BufferedFile> > cacheIndexes;  // client!dk.j [Lclient!en;
    static jvm::JArray<jvm::Ref<Js5CachedResourceProvider> > js5Providers;  // client!wa.Eb [Lclient!bg;
    static jvm::Ref<jvm::JRandom> aRandom1;  // client!d.S Ljava/util/Random;; initializer not ported
    static jvm::JArray<jint> JS5_ARCHIVE_WEIGHTS;  // client!nh.fb [I
    static jvm::Ref<JagString> LOADING_PERCENT_PREFIX;  // client!si.gb Lclient!na;
    static jvm::Ref<JagString> SETTINGS;  // client!sg.e Lclient!na;
    static jvm::Ref<JagString> LOGINSCREEN;  // client!km.Mc Lclient!na;
    static jvm::Ref<JagString> ZERO_PERCENT;  // client!qk.a Lclient!na;
    static jvm::Ref<JagString> HUFFMAN_GROUP;  // client!uh.Y Lclient!na;
    static jvm::Ref<JagString> DETAILS;  // client!nb.n Lclient!na;
    static jvm::Ref<JagString> BROWSER_REFRESH_CMD;  // client!qk.b Lclient!na;
    static jvm::Ref<JagString> BROWSER_SHOW_AD_CMD;  // client!al.r Lclient!na;
    static jvm::Ref<JagString> TITLE_SONG;  // client!a.e Lclient!na;
    static jvm::Ref<JagString> DEFAULT_STATUS_TEXT;  // client!jm.A Lclient!na;
    static jvm::Ref<JagString> mainLoadSecondaryText;  // client!jm.z Lclient!na;
    static jvm::Ref<Js5> js5Archive23;  // client!sg.k Lclient!ve;
    static jint worldListId;  // client!pb.Q I
    static jint modeWhere;  // client!gj.b I
    static jint modeWhat;  // client!gg.U I
    static jboolean advertSuppressed;  // client!ud.S Z
    static jint language;  // client!lb.v I
    static jboolean javaScript;  // client!t.x Z
    static jboolean objectTag;  // client!lk.U Z
    static jint game;  // client!vk.n I
    static jint country;  // client!wk.w I
    static jboolean haveIe6;  // client!od.n Z
    static jint affiliate;  // client!qi.r I
    static jvm::Ref<JagString> settings;  // client!dk.h Lclient!na;
    static jvm::Ref<client> instance;  // client!rh.j Lclient!client;
    static jvm::Ref<AudioChannel> musicChannel;  // client!ba.D Lclient!vh;
    static jvm::Ref<MouseWheel> mouseWheel;  // client!fk.q Lclient!uc;
    static jvm::Ref<AudioChannel> soundChannel;  // client!lh.s Lclient!vh;
    static jvm::Ref<Js5NetQueue> js5NetQueue;  // client!id.l Lclient!jb;
    static jvm::Ref<Js5CacheQueue> js5CacheQueue;  // client!gm.T Lclient!k;
    static jvm::Ref<BufferedFile> cacheData;  // client!nj.f Lclient!en;
    static jvm::Ref<BufferedFile> cacheMasterIndex;  // client!pf.f Lclient!en;
    static jvm::Ref<BufferedFile> uid;  // client!jg.c Lclient!en;
    static jint gameState;  // client!tl.d I
    static jboolean clean_;  // client!id.f Z
    static jint js5ConnectDelay;  // client!bl.P I
    static jint defaultPort;  // client!wc.c I
    static jint alternatePort;  // client!ee.g I
    static jint port;  // client!ra.s I
    static jint worldListDefaultPort;  // client!ud.K I
    static jint worldListPort;  // client!r.f I
    static jvm::Ref<Js5MasterIndex> js5MasterIndex;  // client!v.f Lclient!al;
    static jvm::Ref<Js5> js5Archive0;  // client!re.B Lclient!ve;
    static jvm::Ref<Js5> js5Archive1;  // client!ud.J Lclient!ve;
    static jvm::Ref<Js5> js5Archive2;  // client!wf.g Lclient!ve;
    static jvm::Ref<Js5> js5Archive3;  // client!dc.z Lclient!ve;
    static jvm::Ref<Js5> js5Archive4;  // client!uc.c Lclient!ve;
    static jvm::Ref<Js5> js5Archive5;  // client!ca.Z Lclient!ve;
    static jvm::Ref<Js5> js5Archive6;  // client!kc.w Lclient!ve;
    static jvm::Ref<Js5> js5Archive7;  // client!vl.g Lclient!ve;
    static jvm::Ref<Js5> js5Archive8;  // client!ra.K Lclient!ve;
    static jvm::Ref<Js5> js5Archive9;  // client!pk.Z Lclient!ve;
    static jvm::Ref<Js5> js5Archive10;  // client!ol.U Lclient!ve;
    static jvm::Ref<Js5> js5Archive11;  // client!rg.z Lclient!ve;
    static jvm::Ref<Js5> js5Archive12;  // client!bf.s Lclient!ve;
    static jvm::Ref<Js5> js5Archive13;  // client!ve.l Lclient!ve;
    static jvm::Ref<Js5> js5Archive14;  // client!kl.r Lclient!ve;
    static jvm::Ref<Js5> js5Archive15;  // client!km.Oc Lclient!ve;
    static jvm::Ref<Js5> js5Archive16;  // client!wl.s Lclient!ve;
    static jvm::Ref<Js5> js5Archive17;  // client!km.Nc Lclient!ve;
    static jvm::Ref<Js5> js5Archive18;  // client!nj.l Lclient!ve;
    static jvm::Ref<Js5> js5Archive19;  // client!ni.k Lclient!ve;
    static jvm::Ref<Js5> js5Archive20;  // client!ui.cb Lclient!ve;
    static jvm::Ref<Js5> js5Archive21;  // client!jh.p Lclient!ve;
    static jvm::Ref<Js5> js5Archive22;  // client!mf.W Lclient!ve;
    static jvm::Ref<Js5> js5Archive24;  // client!uj.J Lclient!ve;
    static jvm::Ref<Js5> js5Archive25;  // client!cd.B Lclient!ve;
    static jvm::Ref<Js5> js5Archive26;  // client!nd.t Lclient!ve;
    static jvm::Ref<Js5> js5Archive27;  // client!sf.b Lclient!ve;
    static jint mainLoadPercentage;  // client!qc.P I
    static jint mainLoadState;  // client!nc.j I
    static jvm::Ref<Cache> masterCache;  // client!li.l Lclient!ge;
    static jvm::Ref<MidiPcmStream> musicStream;  // client!li.v Lclient!va;
    static jvm::Ref<MixerPcmStream> soundStream;  // client!qi.C Lclient!ei;
    static jvm::Ref<PcmResampler> resampler;  // client!ef.p Lclient!vj;
    static jint js5PrevErrors;  // client!t.F I
    static jvm::String worldListHostname;  // client!ld.k Ljava/lang/String;
    static jint worldListAlternatePort;  // client!hi.g I
    static jvm::String hostname;  // client!em.v Ljava/lang/String;
    static jvm::JArray<jshort> scriptRecolorPalette;  // client!vc.db [S
    static jvm::JArray<jshort> locRecolorPalette;  // client!f.T [S
    static jvm::JArray<jshort> npcRecolorPalette;  // client!sm.l [S
    static jvm::JArray<jshort> objRecolorPalette;  // client!vc.bb [S
    static jvm::Ref<PrivilegedRequest> js5SocketRequest;  // client!cm.f Lsignlink!im;
    static jvm::Ref<BufferedSocket> js5Socket;  // client!qk.g Lclient!ma;
    static jint js5ConnectState;  // client!ac.c I
    static jlong js5ConnectTime;  // client!rj.Y J
    static jlong firstGc;  // client!nm.Y J
    static jlong prevGc;  // client!mj.A J
    static jint loop;  // client!gj.d I
    static jvm::Ref<JagString> mainLoadPrimaryText;  // client!wj.e Lclient!na;
    static jint peakMapFilesMissing;  // client!sj.p I
    static jint peakLocModelsMissing;  // client!cn.B I
    static jint startupClientMode;  // client!ah.t I

    client();
    virtual ~client();

    static void main_(jvm::JArray<jvm::String> args);  // client!client.main ([Ljava/lang/String;)V; Java name: main
    static void printUsage(jvm::String reason);  // client!kd.a (Ljava/lang/String;B)V
    static void clean();  // client!re.a (I)V
    static void setGameState(jint state);  // client!pl.a (II)V
    static jvm::Ref<Js5> createJs5(jboolean discardPacked, jboolean prefetchAll, jboolean discardUnpacked, jint archive);  // client!al.a (ZZZIZ)Lclient!ve;
    static void unloadSoft();  // client!je.h (I)V
    static void unload();  // client!rj.f (B)V
    static void audioLoop();  // client!id.b (I)V
    static void writeUid(jvm::Ref<Buffer> buffer);  // client!la.a (Lclient!wa;Z)V
    // Not ported: saveScreenshot. Only the plugin API calls it, and the port has no plugins.
    static void reloadResourcesOnDisplayModeChange();  // client!lb.a (Z)V
    static void resetGameSessionState();  // client!tk.a (Z)V
    static void reinitAudio();  // client!rc.d (I)V
    static void clearScene();  // client!ag.j (I)V
    static void topBannerRefresh();  // client!jj.a (Z)V
    static jboolean showVideoAd();  // client!gn.a (Z)Z
    virtual void mainRedraw() override;  // client!client.f (I)V
    virtual void mainQuit() override;  // client!client.c (B)V
    virtual void init() override;  // client!client.init ()V
    virtual void mainInit() override;  // client!client.g (I)V
    virtual void reset() override;  // client!client.c (I)V
    void setJs5Response(jint response);  // client!client.a (ZI)V
    void mainUpdate();  // client!client.d (B)V
    void js5NetworkLoop();  // client!client.d (Z)V
    void js5Connect();  // client!client.h (I)V
    void mainLoad();  // client!client.i (I)V
    virtual void mainLoop() override;  // client!client.a (B)V

    static void clinit();
};

} // namespace rt4

#endif
