// rt4/SignLink.java -> C++11. Hand-ported.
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

// signlink!ll
// The privileged-request thread of the applet's signed jar. Requests are queued by the game and run
// here: sockets, threads, cache files, full screen, cursor. Java's reflective requests
// (getDeclaredMethod/Field, used by ReflectionCheck) cannot be answered by native code and fail
// with status 2, as Java's do for the JDK's classes (see ReflectionCheck.classForName).
class SignLink : public jext::java_lang_Runnable {  // Java class
public:
    static jvm::String javaVersion;  // signlink!ll.o Ljava/lang/String;
    static jvm::String osName;  // signlink!ll.n Ljava/lang/String;
    static jvm::String osNameRaw;  // signlink!ll.l Ljava/lang/String;
    static jvm::String homeDir;  // signlink!ll.v Ljava/lang/String;
    static jvm::String osVersion;  // signlink!ll.j Ljava/lang/String;
    static jvm::String javaVendor;  // signlink!ll.a Ljava/lang/String;
    static jvm::String osArch;  // signlink!ll.b Ljava/lang/String;
    // Java: the reflective Method objects of Container.setFocusCycleRoot and
    // Component.setFocusTraversalKeysEnabled (null when missing). Java 1.4+ has both, so they are set
    // to placeholder objects; their callers (GameShell.run, Keyboard.start) call the method directly.
    static jvm::Ref<jext::java_lang_reflect_Method> setFocusCycleRoot;  // signlink!ll.u Ljava/lang/reflect/Method;
    static jvm::Ref<jext::java_lang_reflect_Method> setFocusTraversalKeysEnabled;  // signlink!ll.r Ljava/lang/reflect/Method;
    static constexpr jint clientMode = 1;  // signlink!ll.e I
    static std::map<jvm::String, jvm::Ref<jvm::File> >* fileCache;  // signlink!ll.w Ljava/util/Hashtable;
    static std::mutex* fileCacheLock;
    static std::atomic<jlong> breakConnectionsUntil;  // signlink!ll.q J
    jvm::Ref<AudioSource> audioSource;  // signlink!ll.A Lsignlink!ai;
    jvm::Ref<FileOnDisk> cacheData;  // signlink!ll.g Lsignlink!qm;
    jvm::Ref<PrivilegedRequest> requestQueueTail;  // signlink!ll.p Lsignlink!im;
    jboolean stop_{};  // signlink!ll.f Z
    jvm::Ref<FileOnDisk> cacheMasterIndex;  // signlink!ll.h Lsignlink!qm;
    jvm::Ref<FileOnDisk> uid;  // signlink!ll.d Lsignlink!qm;
    jvm::Ref<PrivilegedRequest> requestQueueHead;  // signlink!ll.y Lsignlink!im;
    jvm::Ref<jext::java_applet_Applet> applet;  // signlink!ll.i Ljava/applet/Applet;
    jvm::String cacheSubDir;  // signlink!ll.x Ljava/lang/String; (empty: null)
    jint cacheId{};  // signlink!ll.z I
    jvm::Ref<jext::java_awt_EventQueue> eventQueue;  // signlink!ll.k Ljava/awt/EventQueue; (none: AWT's queue is not emulated)
    jvm::JArray<jvm::Ref<FileOnDisk> > cacheIndexes;  // signlink!ll.c [Lsignlink!qm;
    jvm::Ref<FullScreenManager> fullScreenManager;  // signlink!ll.t Lsignlink!e;
    jvm::Ref<CursorManager> cursorManager;  // signlink!ll.s Lsignlink!g;
    jvm::Ref<jext::java_lang_Thread> thread;  // signlink!ll.m Ljava/lang/Thread;
    jvm::Monitor monitor;  // synchronized (this)

    SignLink(jvm::Ref<jext::java_applet_Applet> applet, jint cacheId, jvm::String cacheSubDir, jint archiveCount);  // signlink!ll.<init> (Ljava/applet/Applet;ILjava/lang/String;I)V
    SignLink();  // for the oracle tests: no thread, no files
    virtual ~SignLink();

    static jvm::Ref<FileOnDisk> openPreferencesInternal(jvm::String cacheSubDir);  // signlink!ll.a (ZLjava/lang/String;)Lsignlink!qm;
    static jvm::Ref<jvm::File> getFile(jvm::String cacheSubDir, jint storeId, jvm::String name);  // signlink!ll.a (Ljava/lang/String;IZLjava/lang/String;)Ljava/io/File;
    void breakConnection();  // signlink!ll.a (I)V
    jboolean isFullScreenSupported();  // signlink!ll.a (Z)Z
    jvm::Ref<PrivilegedRequest> openPreferences(jvm::String cacheSubDir);  // signlink!ll.a (Ljava/lang/String;I)Lsignlink!im;
    jvm::Ref<PrivilegedRequest> setCursor(jvm::JArray<jint> pixels, jint width, jvm::Ref<jext::java_awt_Component> component, jvm::Ref<jext::java_awt_Point> hotSpot, jint height);  // signlink!ll.a ([IIILjava/awt/Component;Ljava/awt/Point;I)Lsignlink!im;
    jvm::Ref<PrivilegedRequest> enqueue(jint type, jint intArg1, jvm::Ref<jvm::JObject> objectArg, jint intArg2);  // signlink!ll.a (IILjava/lang/Object;II)Lsignlink!im;
    jvm::Ref<PrivilegedRequest> enqueue(jint type, jint intArg1, const jvm::String& stringArg, jint intArg2);
    jvm::Ref<PrivilegedRequest> exitFullScreen(jvm::Ref<jext::java_awt_Frame> frame);  // signlink!ll.a (Ljava/awt/Frame;I)Lsignlink!im;
    jvm::Ref<PrivilegedRequest> openUrlStream(jvm::Ref<jext::java_net_URL> url);  // signlink!ll.a (ZLjava/net/URL;)Lsignlink!im;
    jvm::Ref<PrivilegedRequest> openSocket(jvm::String hostname, jint port);  // signlink!ll.a (BLjava/lang/String;I)Lsignlink!im;
    jvm::Ref<PrivilegedRequest> unloadGlNatives(jvm::Ref<jext::java_lang_Class> targetClass);  // signlink!ll.a (Ljava/lang/Class;I)Lsignlink!im;
    jvm::Ref<PrivilegedRequest> getDeclaredMethod(jvm::Ref<jext::java_lang_Class> targetClass, jvm::JArray<jvm::Ref<jext::java_lang_Class> > parameterTypes, jvm::String name);  // signlink!ll.a (Ljava/lang/Class;[Ljava/lang/Class;ILjava/lang/String;)Lsignlink!im;
    void run();  // signlink!ll.run ()V
    jvm::Ref<PrivilegedRequest> loadGlNatives(jvm::Ref<jext::java_lang_Class> targetClass);  // signlink!ll.a (ILjava/lang/Class;)Lsignlink!im;
    void stop();  // signlink!ll.b (I)V
    jvm::Ref<AudioSource> getAudioSource();  // signlink!ll.b (B)Lsignlink!ai;
    jvm::Ref<PrivilegedRequest> getDeclaredField(jvm::String name, jvm::Ref<jext::java_lang_Class> targetClass);  // signlink!ll.a (ILjava/lang/String;Ljava/lang/Class;)Lsignlink!im;
    jvm::Ref<PrivilegedRequest> getReverseDns(jint ip);  // signlink!ll.a (II)Lsignlink!im;
    jvm::Ref<PrivilegedRequest> enterFullScreen(jint bitDepth, jint height, jint width);  // signlink!ll.a (IIIII)Lsignlink!im;
    jvm::Ref<PrivilegedRequest> startThread(jint priority, jvm::Ref<jext::java_lang_Runnable> runnable);  // signlink!ll.a (IILjava/lang/Runnable;)Lsignlink!im;
    jvm::Ref<PrivilegedRequest> openUrl(jvm::String url);  // signlink!ll.a (Ljava/lang/String;Z)Lsignlink!im;
    jvm::Ref<PrivilegedRequest> getDisplayModes();  // signlink!ll.a (B)Lsignlink!im;

    static void clinit();
};

} // namespace rt4

#endif
