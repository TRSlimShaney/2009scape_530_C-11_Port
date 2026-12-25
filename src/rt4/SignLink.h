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
    static jvm::Ref<jext::java_lang_reflect_Method> setFocusCycleRoot;
    static jvm::Ref<jext::java_lang_reflect_Method> setFocusTraversalKeysEnabled;
    static constexpr int clientMode = 1;
    static std::map<jvm::String, jvm::Ref<jvm::File> >* fileCache;
    static std::mutex* fileCacheLock;
    static std::atomic<int64_t> breakConnectionsUntil;
    jvm::Ref<AudioSource> audioSource;
    jvm::Ref<FileOnDisk> cacheData;
    jvm::Ref<PrivilegedRequest> requestQueueTail;
    bool stop_{};
    jvm::Ref<FileOnDisk> cacheMasterIndex;
    jvm::Ref<FileOnDisk> uid;
    jvm::Ref<PrivilegedRequest> requestQueueHead;
    jvm::Ref<jext::java_applet_Applet> applet;
    jvm::String cacheSubDir;  // (empty: null)
    int cacheId{};
    jvm::Ref<jext::java_awt_EventQueue> eventQueue;  // (none: AWT's queue is not emulated)
    jvm::JArray<jvm::Ref<FileOnDisk> > cacheIndexes;
    jvm::Ref<FullScreenManager> fullScreenManager;
    jvm::Ref<CursorManager> cursorManager;
    jvm::Ref<jext::java_lang_Thread> thread;
    jvm::Monitor monitor;  // synchronized (this)

    SignLink(jvm::Ref<jext::java_applet_Applet> applet, int cacheId, jvm::String cacheSubDir, int archiveCount);
    SignLink();  // for the oracle tests: no thread, no files
    virtual ~SignLink();

    static jvm::Ref<FileOnDisk> openPreferencesInternal(jvm::String cacheSubDir);
    static jvm::Ref<jvm::File> getFile(jvm::String cacheSubDir, int storeId, jvm::String name);
    void breakConnection();
    bool isFullScreenSupported();
    jvm::Ref<PrivilegedRequest> openPreferences(jvm::String cacheSubDir);
    jvm::Ref<PrivilegedRequest> setCursor(jvm::JArray<int> pixels, int width, jvm::Ref<jext::java_awt_Component> component, jvm::Ref<jext::java_awt_Point> hotSpot, int height);
    jvm::Ref<PrivilegedRequest> enqueue(int type, int intArg1, jvm::Ref<jvm::JObject> objectArg, int intArg2);
    jvm::Ref<PrivilegedRequest> enqueue(int type, int intArg1, const jvm::String& stringArg, int intArg2);
    jvm::Ref<PrivilegedRequest> exitFullScreen(jvm::Ref<jext::java_awt_Frame> frame);
    jvm::Ref<PrivilegedRequest> openUrlStream(jvm::Ref<jext::java_net_URL> url);
    jvm::Ref<PrivilegedRequest> openSocket(jvm::String hostname, int port);
    jvm::Ref<PrivilegedRequest> unloadGlNatives(jvm::Ref<jext::java_lang_Class> targetClass);
    jvm::Ref<PrivilegedRequest> getDeclaredMethod(jvm::Ref<jext::java_lang_Class> targetClass, jvm::JArray<jvm::Ref<jext::java_lang_Class> > parameterTypes, jvm::String name);
    void run();
    jvm::Ref<PrivilegedRequest> loadGlNatives(jvm::Ref<jext::java_lang_Class> targetClass);
    void stop();
    jvm::Ref<AudioSource> getAudioSource();
    jvm::Ref<PrivilegedRequest> getDeclaredField(jvm::String name, jvm::Ref<jext::java_lang_Class> targetClass);
    jvm::Ref<PrivilegedRequest> getReverseDns(int ip);
    jvm::Ref<PrivilegedRequest> enterFullScreen(int bitDepth, int height, int width);
    jvm::Ref<PrivilegedRequest> startThread(int priority, jvm::Ref<jext::java_lang_Runnable> runnable);
    jvm::Ref<PrivilegedRequest> openUrl(jvm::String url);
    jvm::Ref<PrivilegedRequest> getDisplayModes();

    static void clinit();
};

} // namespace rt4

#endif
