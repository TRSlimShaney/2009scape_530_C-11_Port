#ifndef RT4_SIGNLINK_H
#define RT4_SIGNLINK_H

#include <map>
#include <mutex>
#include "jvm/jvm.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

class AudioSource;
class CursorManager;
class FileOnDisk;
class FullScreenManager;
class PrivilegedRequest;

// The privileged-request thread of the applet's signed jar. Requests are queued by the game and run
// here: sockets, threads, cache files, full screen, cursor. Java's reflective requests
// (getDeclaredMethod/Field, used by ReflectionCheck) cannot be answered by native code and fail
// with status 2, as Java's do for the JDK's classes (see ReflectionCheck.classForName).
class SignLink : public jext::java_lang_Runnable {
public:
    static jvm::String javaVersion;
    static jvm::String osName;
    static jvm::String osNameRaw;
    static jvm::String homeDir;
    static jvm::String osVersion;
    static jvm::String javaVendor;
    static jvm::String osArch;
    // Java: the reflective Method objects of Container.setFocusCycleRoot and
    // Component.setFocusTraversalKeysEnabled (null when missing). Java 1.4+ has both, so they are set
    // to placeholder objects; their callers (GameShell.run, Keyboard.start) call the method directly.
    static Ref<jext::java_lang_reflect_Method> setFocusCycleRoot;
    static Ref<jext::java_lang_reflect_Method> setFocusTraversalKeysEnabled;
    static constexpr int clientMode = 1;
    static std::map<jvm::String, Ref<jvm::File>>* fileCache;
    static std::mutex* fileCacheLock;
    static std::atomic<int64_t> breakConnectionsUntil;
    Ref<AudioSource> audioSource;
    Ref<FileOnDisk> cacheData;
    Ref<PrivilegedRequest> requestQueueTail;
    bool stop_{};
    Ref<FileOnDisk> cacheMasterIndex;
    Ref<FileOnDisk> uid;
    Ref<PrivilegedRequest> requestQueueHead;
    Ref<jext::java_applet_Applet> applet;
    jvm::String cacheSubDir;  // (empty: null)
    int cacheId{};
    Ref<jext::java_awt_EventQueue> eventQueue;  // (none: AWT's queue is not emulated)
    JArray<Ref<FileOnDisk>> cacheIndexes;
    Ref<FullScreenManager> fullScreenManager;
    Ref<CursorManager> cursorManager;
    Ref<jext::java_lang_Thread> thread;
    jvm::Monitor monitor;  // synchronized (this)

    SignLink(Ref<jext::java_applet_Applet> applet, int cacheId, jvm::String cacheSubDir, int archiveCount);
    SignLink();  // for the oracle tests: no thread, no files
    virtual ~SignLink();

    static Ref<FileOnDisk> openPreferencesInternal(jvm::String cacheSubDir);
    static Ref<jvm::File> getFile(jvm::String cacheSubDir, int storeId, jvm::String name);
    void breakConnection();
    bool isFullScreenSupported();
    Ref<PrivilegedRequest> openPreferences(jvm::String cacheSubDir);
    Ref<PrivilegedRequest> setCursor(JArray<int> pixels, int width, Ref<jext::java_awt_Component> component, Ref<jext::java_awt_Point> hotSpot, int height);
    Ref<PrivilegedRequest> enqueue(int type, int intArg1, Ref<jvm::JObject> objectArg, int intArg2);
    Ref<PrivilegedRequest> enqueue(int type, int intArg1, const jvm::String& stringArg, int intArg2);
    Ref<PrivilegedRequest> exitFullScreen(Ref<jext::java_awt_Frame> frame);
    Ref<PrivilegedRequest> openUrlStream(Ref<jext::java_net_URL> url);
    Ref<PrivilegedRequest> openSocket(jvm::String hostname, int port);
    Ref<PrivilegedRequest> unloadGlNatives(Ref<jext::java_lang_Class> targetClass);
    Ref<PrivilegedRequest> getDeclaredMethod(Ref<jext::java_lang_Class> targetClass, JArray<Ref<jext::java_lang_Class>> parameterTypes, jvm::String name);
    void run();
    Ref<PrivilegedRequest> loadGlNatives(Ref<jext::java_lang_Class> targetClass);
    void stop();
    Ref<AudioSource> getAudioSource();
    Ref<PrivilegedRequest> getDeclaredField(jvm::String name, Ref<jext::java_lang_Class> targetClass);
    Ref<PrivilegedRequest> getReverseDns(int ip);
    Ref<PrivilegedRequest> enterFullScreen(int bitDepth, int height, int width);
    Ref<PrivilegedRequest> startThread(int priority, Ref<jext::java_lang_Runnable> runnable);
    Ref<PrivilegedRequest> openUrl(jvm::String url);
    Ref<PrivilegedRequest> getDisplayModes();

    static void clinit();
};

} // namespace rt4

#endif
