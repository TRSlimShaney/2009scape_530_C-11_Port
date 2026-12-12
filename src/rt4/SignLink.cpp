// rt4/SignLink.java -> C++11. Hand-ported.
#include "rt4/SignLink.h"

#include "platform/Net.h"
#include "platform/Platform.h"
#include "rt4/AudioSource.h"
#include "rt4/CursorManager.h"
#include "rt4/FileOnDisk.h"
#include "rt4/FullScreenManager.h"
#include "rt4/MonotonicClock.h"
#include "rt4/PrivilegedRequest.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

jvm::String SignLink::javaVersion;
jvm::String SignLink::osName;
jvm::String SignLink::osNameRaw;
jvm::String SignLink::homeDir;
jvm::String SignLink::osVersion;
jvm::String SignLink::javaVendor;
jvm::String SignLink::osArch;
jvm::Ref<jext::java_lang_reflect_Method> SignLink::setFocusCycleRoot;
jvm::Ref<jext::java_lang_reflect_Method> SignLink::setFocusTraversalKeysEnabled;
constexpr jint SignLink::clientMode;
std::map<jvm::String, jvm::Ref<jvm::File> >* SignLink::fileCache;
std::mutex* SignLink::fileCacheLock;
std::atomic<jlong> SignLink::breakConnectionsUntil(INT64_C(0));

// signlink!ll.<init> (Ljava/applet/Applet;ILjava/lang/String;I)V
SignLink::SignLink(jvm::Ref<jext::java_applet_Applet> applet, jint cacheId, jvm::String cacheSubDir, jint archiveCount) {
    jvm::CtorGuard guard(this);  // the request thread below holds `this`
    javaVersion = "1.1";
    this->cacheSubDir = cacheSubDir;
    this->cacheId = cacheId;
    this->applet = applet;
    javaVendor = "Unknown";
    jvm::getProperty("java.vendor", javaVendor);
    jvm::getProperty("java.version", javaVersion);
    if (!jvm::getProperty("os.name", osNameRaw)) osNameRaw = "Unknown";
    osName = jvm::toLowerCase(osNameRaw);
    osArch = jvm::toLowerCase(jvm::getPropertyOrEmpty("os.arch"));
    osVersion = jvm::toLowerCase(jvm::getPropertyOrEmpty("os.version"));
    jvm::String homeDirOverride;
    if (jvm::getProperty("clientHomeOverride", homeDirOverride)) {
        homeDir = homeDirOverride;
    } else {
        if (homeDir.empty()) homeDir = jvm::getPropertyOrEmpty("user.home") + jvm::getPropertyOrEmpty("file.separator");
        if (jvm::startsWith(osName, "linux")) {
            jvm::String xdgHome;
            if (jvm::getEnv("XDG_DATA_HOME", xdgHome)) homeDir = xdgHome + "/2009scape/";
            else homeDir += ".local/share/2009scape/";
        } else if (jvm::startsWith(osName, "mac")) {
            homeDir += "Library/Application Support/2009scape/";
        } else if (jvm::startsWith(osName, "windows")) {
            homeDir += "2009scape\\";
        }
    }
    // Java: Toolkit.getSystemEventQueue() (eventQueue stays null: GameShell.flush then does nothing)
    // Java: reflective lookups of setFocusTraversalKeysEnabled / setFocusCycleRoot (both present)
    setFocusTraversalKeysEnabled = jnew<jext::java_lang_reflect_Method>();
    setFocusCycleRoot = jnew<jext::java_lang_reflect_Method>();
    this->uid = jnew<FileOnDisk>(getFile(jvm::String(), this->cacheId, "random.dat"), "rw", INT64_C(25));
    this->cacheData = jnew<FileOnDisk>(getFile(this->cacheSubDir, this->cacheId, "main_file_cache.dat2"), "rw", INT64_C(104857600));
    this->cacheMasterIndex = jnew<FileOnDisk>(getFile(this->cacheSubDir, this->cacheId, "main_file_cache.idx255"), "rw", INT64_C(1048576));
    this->cacheIndexes = JArray<Ref<FileOnDisk> >(archiveCount);
    for (jint i = 0; i < archiveCount; i++) {
        this->cacheIndexes[i] = jnew<FileOnDisk>(getFile(this->cacheSubDir, this->cacheId, "main_file_cache.idx" + jvm::str(i)), "rw", INT64_C(1048576));
    }
    try {
        this->fullScreenManager = jnew<FullScreenManager>();
    } catch (const jvm::Throwable& ex) {
    }
    try {
        this->cursorManager = jnew<CursorManager>();
    } catch (const jvm::Throwable& ex) {
    }
    // Java: lowers the priority of the AWT threads (no equivalent)
    this->stop_ = false;
    this->thread = jnew<jext::java_lang_Thread>(Ref<jext::java_lang_Runnable>(this));
    this->thread->setPriority(10);
    this->thread->setDaemon(true);
    this->thread->start();
}

// The oracle tests' SignLink: no request thread, no files, no managers. Requests queue up and
// the test answers them (the Java oracle makes its own with Unsafe.allocateInstance).
SignLink::SignLink() {
}

SignLink::~SignLink() {
}

// signlink!ll.a (ZLjava/lang/String;)Lsignlink!qm;
jvm::Ref<FileOnDisk> SignLink::openPreferencesInternal(jvm::String cacheSubDir) {
    const char* fixed[] = {"c:/rscache/", "/rscache/", nullptr, "c:/windows/", "c:/winnt/", "c:/", "/tmp/", ""};
    for (int i = 0; i < 8; i++) {
        jvm::String cacheLocation = fixed[i] ? jvm::String(fixed[i]) : homeDir;
        if (cacheLocation.length() <= 0 || jvm::File(cacheLocation).exists()) {
            try {
                return jnew<FileOnDisk>(jnew<jvm::File>(cacheLocation, "jagex_" + cacheSubDir + "_preferences.dat"), "rw", INT64_C(10000));
            } catch (const jvm::Exception& ex) {
            }
        }
    }
    return nullptr;
}

// signlink!ll.a (Ljava/lang/String;IZLjava/lang/String;)Ljava/io/File;
// cacheSubDir: empty where Java passed null.
jvm::Ref<jvm::File> SignLink::getFile(jvm::String cacheSubDir, jint storeId, jvm::String name) {
    {
        std::lock_guard<std::mutex> l(*fileCacheLock);
        std::map<jvm::String, Ref<jvm::File> >::const_iterator it = fileCache->find(name);
        if (it != fileCache->end()) return it->second;
    }
    jvm::String cacheLocations[] = {homeDir, "c:/rscache/", "/rscache/", "c:/windows/", "c:/winnt/", "c:/", "/tmp/", ""};
    jvm::String cacheDirs[] = {"cache", ".runite_rs", ".530file_store_" + jvm::str(storeId), ".jagex_cache_" + jvm::str(storeId), ".file_store_" + jvm::str(storeId)};
    for (int attempt = 0; attempt < 2; attempt++) {
        for (int i = 0; i < 5; i++) {
            for (int j = 0; j < 8; j++) {
                jvm::String path = cacheLocations[j] + cacheDirs[i] + "/" + (cacheSubDir.empty() ? jvm::String() : cacheSubDir + "/") + name;
                Ref<jvm::RandomAccessFile> randomAccessFile;
                try {
                    Ref<jvm::File> file = jnew<jvm::File>(path);
                    if (attempt != 0 || file->exists()) {
                        jvm::String cacheLocation = cacheLocations[j];
                        if (attempt != 1 || cacheLocation.length() <= 0 || jvm::File(cacheLocation).exists()) {
                            jvm::File(cacheLocations[j] + cacheDirs[i]).mkdir();
                            if (!cacheSubDir.empty()) {
                                jvm::File(cacheLocations[j] + cacheDirs[i] + "/" + cacheSubDir).mkdir();
                            }
                            randomAccessFile = jnew<jvm::RandomAccessFile>(file, "rw");
                            jint firstByte = randomAccessFile->read();
                            randomAccessFile->seek(0);
                            randomAccessFile->write(firstByte);
                            randomAccessFile->seek(0);
                            randomAccessFile->close();
                            std::lock_guard<std::mutex> l(*fileCacheLock);
                            (*fileCache)[name] = file;
                            return file;
                        }
                    }
                } catch (const jvm::Exception& ex) {
                    try {
                        if (randomAccessFile) randomAccessFile->close();
                    } catch (const jvm::Exception& ex2) {
                    }
                }
            }
        }
    }
    throw jvm::RuntimeException();
}

// signlink!ll.a (I)V
void SignLink::breakConnection() {
    breakConnectionsUntil = MonotonicClock::currentTimeMillis() + INT64_C(5000);
}

// signlink!ll.a (Z)Z
jboolean SignLink::isFullScreenSupported() {
    return this->fullScreenManager != nullptr;
}

// signlink!ll.a (Ljava/lang/String;I)Lsignlink!im;
jvm::Ref<PrivilegedRequest> SignLink::openPreferences(jvm::String cacheSubDir) {
    return this->enqueue(12, 0, cacheSubDir, 0);
}

namespace {
// Object[]{component, pixels, hotSpot} of the setCursor request
class CursorArgs : public jvm::JObject {
public:
    Ref<jext::java_awt_Component> component;
    JArray<jint> pixels;
    Ref<jext::java_awt_Point> hotSpot;
};
}

// signlink!ll.a ([IIILjava/awt/Component;Ljava/awt/Point;I)Lsignlink!im;
jvm::Ref<PrivilegedRequest> SignLink::setCursor(jvm::JArray<jint> pixels, jint width, jvm::Ref<jext::java_awt_Component> component, jvm::Ref<jext::java_awt_Point> hotSpot, jint height) {
    Ref<CursorArgs> args = jnew<CursorArgs>();
    args->component = component;
    args->pixels = pixels;
    args->hotSpot = hotSpot;
    return this->enqueue(17, height, Ref<jvm::JObject>(args), width);
}

// signlink!ll.a (IILjava/lang/Object;II)Lsignlink!im;
jvm::Ref<PrivilegedRequest> SignLink::enqueue(jint type, jint intArg1, jvm::Ref<jvm::JObject> objectArg, jint intArg2) {
    Ref<PrivilegedRequest> request = jnew<PrivilegedRequest>();
    request->intArg1 = intArg1;
    request->intArg2 = intArg2;
    request->type = type;
    request->objectArg = objectArg;
    JSYNCHRONIZED(this->monitor);
    if (this->requestQueueTail == nullptr) {
        this->requestQueueTail = this->requestQueueHead = request;
    } else {
        this->requestQueueTail->next = request;
        this->requestQueueTail = request;
    }
    this->monitor.notify();
    return request;
}

jvm::Ref<PrivilegedRequest> SignLink::enqueue(jint type, jint intArg1, const jvm::String& stringArg, jint intArg2) {
    Ref<PrivilegedRequest> request = jnew<PrivilegedRequest>();
    request->intArg1 = intArg1;
    request->intArg2 = intArg2;
    request->type = type;
    request->stringArg = stringArg;
    JSYNCHRONIZED(this->monitor);
    if (this->requestQueueTail == nullptr) {
        this->requestQueueTail = this->requestQueueHead = request;
    } else {
        this->requestQueueTail->next = request;
        this->requestQueueTail = request;
    }
    this->monitor.notify();
    return request;
}

// signlink!ll.a (Ljava/awt/Frame;I)Lsignlink!im;
jvm::Ref<PrivilegedRequest> SignLink::exitFullScreen(jvm::Ref<jext::java_awt_Frame> frame) {
    return this->enqueue(7, 0, Ref<jvm::JObject>(frame), 0);
}

// signlink!ll.a (ZLjava/net/URL;)Lsignlink!im;
jvm::Ref<PrivilegedRequest> SignLink::openUrlStream(jvm::Ref<jext::java_net_URL> url) {
    return this->enqueue(4, 0, Ref<jvm::JObject>(url), 0);
}

// signlink!ll.a (BLjava/lang/String;I)Lsignlink!im;
jvm::Ref<PrivilegedRequest> SignLink::openSocket(jvm::String hostname, jint port) {
    jvm::println("openSocket(" + hostname + ":" + jvm::str(port) + ")");
    return this->enqueue(1, 0, hostname, port);
}

// signlink!ll.a (Ljava/lang/Class;I)Lsignlink!im;
jvm::Ref<PrivilegedRequest> SignLink::unloadGlNatives(jvm::Ref<jext::java_lang_Class> targetClass) {
    return this->enqueue(11, 0, Ref<jvm::JObject>(targetClass), 0);
}

// signlink!ll.a (Ljava/lang/Class;[Ljava/lang/Class;ILjava/lang/String;)Lsignlink!im;
jvm::Ref<PrivilegedRequest> SignLink::getDeclaredMethod(jvm::Ref<jext::java_lang_Class> targetClass, jvm::JArray<jvm::Ref<jext::java_lang_Class> > parameterTypes, jvm::String name) {
    return this->enqueue(8, 0, name, 0);
}

// signlink!ll.run ()V
void SignLink::run() {
    while (true) {
        Ref<PrivilegedRequest> request;
        {
            JSYNCHRONIZED(this->monitor);
            while (true) {
                if (this->stop_) {
                    return;
                }
                if (this->requestQueueHead != nullptr) {
                    request = this->requestQueueHead;
                    this->requestQueueHead = this->requestQueueHead->next;
                    if (this->requestQueueHead == nullptr) {
                        this->requestQueueTail = nullptr;
                    }
                    break;
                }
                this->monitor.wait();
            }
        }
        try {
            jint type = request->type;
            if (type == 1) {
                if (breakConnectionsUntil > MonotonicClock::currentTimeMillis()) {
                    throw jvm::IOException();
                }
                request->result = Ref<jvm::JObject>(jext::java_net_Socket::connect(request->stringArg, request->intArg2));
            } else if (type == 2) {
                Ref<jext::java_lang_Thread> t = jnew<jext::java_lang_Thread>(jvm::jcast<jext::java_lang_Runnable>(request->objectArg));
                t->setDaemon(true);
                t->start();
                t->setPriority(request->intArg2);
                request->result = Ref<jvm::JObject>(t);
            } else if (type == 3) {
                if (MonotonicClock::currentTimeMillis() < breakConnectionsUntil) {
                    throw jvm::IOException();
                }
                jint ip = request->intArg2;
                request->result = Ref<jvm::JObject>(jvm::boxString(platform::reverseDns(ip)));
            } else if (type == 4) {
                // Java: new DataInputStream(url.openStream()). The client only fetches URLs as an
                // applet (error reports, world list from the website); the application never does.
                throw jvm::IOException("URL streams are not supported");
            } else if (type == 5) {
                request->result = this->fullScreenManager->getDisplayModes().toObject();
            } else if (type == 6) {
                Ref<jext::java_awt_Frame> frame = jnew<jext::java_awt_Frame>();
                request->result = Ref<jvm::JObject>(frame);
                frame->setResizable(false);
                this->fullScreenManager->enter(request->intArg1 & 0xFFFF, request->intArg1 >> 16, request->intArg2 & 0xFFFF, frame, jvm::iushr(request->intArg2, 16));
            } else if (type == 7) {
                this->fullScreenManager->exit();
            } else if (type == 8 || type == 9) {
                // Java: Class.getDeclaredMethod/getDeclaredField for ReflectionCheck. Native code has no
                // reflection; fail as Java does for a missing member (PORTING_PLAN.md 4.9).
                throw jvm::Exception("reflection");
            } else if (type == 10) {
                // GLProfile.initSingleton(): nothing to load
            } else if (type == 11) {
                // GLProfile.shutdown(): nothing to unload
            } else if (type == 12) {
                request->result = Ref<jvm::JObject>(openPreferencesInternal(request->stringArg));
            } else if (type == 14) {
                jint x = request->intArg1;
                jint y = request->intArg2;
                this->cursorManager->setPosition(y, x);
            } else if (type == 15) {
                jboolean reset = request->intArg2 != 0;
                Ref<jext::java_awt_Component> component = jvm::jcast<jext::java_awt_Component>(request->objectArg);
                this->cursorManager->setComponent(component, reset);
            } else if (type == 17) {
                Ref<CursorArgs> args = jvm::jcast<CursorArgs>(request->objectArg);
                this->cursorManager->setCursor(args->hotSpot, request->intArg2, args->component, request->intArg1, args->pixels);
            } else if (type == 16) {
                try {
                    if (!jvm::startsWith(osName, "win")) {
                        throw jvm::Exception();
                    }
                    jvm::String url = request->stringArg;
                    if (!jvm::startsWith(url, "http://") && !jvm::startsWith(url, "https://")) {
                        throw jvm::Exception();
                    }
                    jvm::String safeChars = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789?&=,.%+-_#:/*";
                    for (size_t i = 0; i < url.size(); i++) {
                        if (safeChars.find(url[i]) == jvm::String::npos) {
                            throw jvm::Exception();
                        }
                    }
                    platform::openBrowser(url);
                    request->result = nullptr;
                } catch (const jvm::Exception& ex) {
                    // Java: the exception itself; the client only tests it for null (Protocol.loop
                    // then hands the URL to ScriptRunner.openUrl)
                    request->result = Ref<jvm::JObject>(jvm::boxString(ex.what()));
                }
            } else {
                throw jvm::Exception();
            }
            request->status = 1;
        } catch (const jvm::Throwable& ex) {
            request->status = 2;
        }
    }
}

// signlink!ll.a (ILjava/lang/Class;)Lsignlink!im;
jvm::Ref<PrivilegedRequest> SignLink::loadGlNatives(jvm::Ref<jext::java_lang_Class> targetClass) {
    return this->enqueue(10, 0, Ref<jvm::JObject>(targetClass), 0);
}

// signlink!ll.b (I)V
void SignLink::stop() {
    {
        JSYNCHRONIZED(this->monitor);
        this->stop_ = true;
        this->monitor.notifyAll();
    }
    this->thread->join();
    if (this->cacheData != nullptr) {
        try {
            this->cacheData->close();
        } catch (const jvm::Exception& ex) {
        }
    }
    if (this->cacheMasterIndex != nullptr) {
        try {
            this->cacheMasterIndex->close();
        } catch (const jvm::Exception& ex) {
        }
    }
    if (this->cacheIndexes) {
        for (jint i = 0; i < this->cacheIndexes.length(); i++) {
            if (this->cacheIndexes[i] != nullptr) {
                try {
                    this->cacheIndexes[i]->close();
                } catch (const jvm::Exception& ex) {
                }
            }
        }
    }
    if (this->uid != nullptr) {
        try {
            this->uid->close();
        } catch (const jvm::Exception& ex) {
        }
    }
}

// signlink!ll.b (B)Lsignlink!ai;
jvm::Ref<AudioSource> SignLink::getAudioSource() {
    return this->audioSource;
}

// signlink!ll.a (ILjava/lang/String;Ljava/lang/Class;)Lsignlink!im;
jvm::Ref<PrivilegedRequest> SignLink::getDeclaredField(jvm::String name, jvm::Ref<jext::java_lang_Class> targetClass) {
    return this->enqueue(9, 0, name, 0);
}

// signlink!ll.a (II)Lsignlink!im;
jvm::Ref<PrivilegedRequest> SignLink::getReverseDns(jint ip) {
    return this->enqueue(3, 0, Ref<jvm::JObject>(), ip);
}

// signlink!ll.a (IIIII)Lsignlink!im;
jvm::Ref<PrivilegedRequest> SignLink::enterFullScreen(jint bitDepth, jint height, jint width) {
    return this->enqueue(6, bitDepth << 16, Ref<jvm::JObject>(), (width << 16) + height);
}

// signlink!ll.a (IILjava/lang/Runnable;)Lsignlink!im;
jvm::Ref<PrivilegedRequest> SignLink::startThread(jint priority, jvm::Ref<jext::java_lang_Runnable> runnable) {
    return this->enqueue(2, 0, Ref<jvm::JObject>(runnable), priority);
}

// signlink!ll.a (Ljava/lang/String;Z)Lsignlink!im;
jvm::Ref<PrivilegedRequest> SignLink::openUrl(jvm::String url) {
    return this->enqueue(16, 0, url, 0);
}

// signlink!ll.a (B)Lsignlink!im;
jvm::Ref<PrivilegedRequest> SignLink::getDisplayModes() {
    return this->enqueue(5, 0, Ref<jvm::JObject>(), 0);
}

void SignLink::clinit() {
    fileCache = new std::map<jvm::String, Ref<jvm::File> >();
    fileCacheLock = new std::mutex();
}

} // namespace rt4
