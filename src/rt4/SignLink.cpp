// rt4/SignLink.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/SignLink.h"

#include "rt4/AudioSource.h"
#include "rt4/CursorManager.h"
#include "rt4/FileOnDisk.h"
#include "rt4/FullScreenManager.h"
#include "rt4/MonotonicClock.h"
#include "rt4/PrivilegedRequest.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- SignLink --------------------------------------------------------------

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
jvm::Ref<jext::java_util_Hashtable> SignLink::fileCache;
std::atomic<jlong> SignLink::breakConnectionsUntil(INT64_C(0));

// signlink!ll.<init> (Ljava/applet/Applet;ILjava/lang/String;I)V
SignLink::SignLink(jvm::Ref<jext::java_applet_Applet> applet, jint cacheId, jvm::String cacheSubDir, jint archiveCount) {
    RT4_NOT_PORTED("SignLink.<init>(Applet, int, String, int)");
    /* Java:
    {
        javaVersion = "1.1";
        this.cacheSubDir = cacheSubDir;
        this.cacheId = cacheId;
        this.applet = applet;
        javaVendor = "Unknown";
        try {
            javaVendor = System.getProperty("java.vendor");
            javaVersion = System.getProperty("java.version");
        } catch (Exception local43) {
        }
        try {
            osNameRaw = System.getProperty("os.name");
        } catch (Exception local48) {
            osNameRaw = "Unknown";
        }
        osName = osNameRaw.toLowerCase();
        try {
            osArch = System.getProperty("os.arch").toLowerCase();
        } catch (Exception local59) {
            osArch = "";
        }
        try {
            osVersion = System.getProperty("os.version").toLowerCase();
        } catch (Exception local67) {
            osVersion = "";
        }

        String homeDirOverride = System.getProperty("clientHomeOverride");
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

        try {
            this.eventQueue = Toolkit.getDefaultToolkit().getSystemEventQueue();
        } catch (Throwable ex) {
        }
        try {
            if (applet == null) {
                setFocusTraversalKeysEnabled = Class.forName("java.awt.Component").getDeclaredMethod("setFocusTraversalKeysEnabled", Boolean.TYPE);
            } else {
                setFocusTraversalKeysEnabled = applet.getClass().getMethod("setFocusTraversalKeysEnabled", Boolean.TYPE);
            }
        } catch (Exception ex) {
        }
        try {
            if (applet == null) {
                setFocusCycleRoot = Class.forName("java.awt.Container").getDeclaredMethod("setFocusCycleRoot", Boolean.TYPE);
            } else {
                setFocusCycleRoot = applet.getClass().getMethod("setFocusCycleRoot", Boolean.TYPE);
            }
        } catch (Exception ex) {
        }
        this.uid = new FileOnDisk(getFile(null, this.cacheId, "random.dat"), "rw", 25L);
        this.cacheData = new FileOnDisk(getFile(this.cacheSubDir, this.cacheId, "main_file_cache.dat2"), "rw", 104857600L);
        this.cacheMasterIndex = new FileOnDisk(getFile(this.cacheSubDir, this.cacheId, "main_file_cache.idx255"), "rw", 1048576L);
        this.cacheIndexes = new FileOnDisk[archiveCount];
        for (int i = 0; i < archiveCount; i++) {
            this.cacheIndexes[i] = new FileOnDisk(getFile(this.cacheSubDir, this.cacheId, "main_file_cache.idx" + i), "rw", 1048576L);
        }
        try {
            this.fullScreenManager = new FullScreenManager();
        } catch (Throwable ex) {
        }
        try {
            this.cursorManager = new CursorManager();
        } catch (Throwable ex) {
        }
        ThreadGroup rootGroup = Thread.currentThread().getThreadGroup();
        for (ThreadGroup group = rootGroup.getParent(); group != null; group = group.getParent()) {
            rootGroup = group;
        }
        Thread[] threads = new Thread[1000];
        rootGroup.enumerate(threads);
        for (int i = 0; i < threads.length; i++) {
            if (threads[i] != null && threads[i].getName().startsWith("AWT")) {
                threads[i].setPriority(1);
            }
        }
        this.stop = false;
        this.thread = new Thread(this);
        this.thread.setPriority(10);
        this.thread.setDaemon(true);
        this.thread.start();
    }
    */
}

SignLink::~SignLink() {
}

// signlink!ll.a (ZLjava/lang/String;)Lsignlink!qm;
jvm::Ref<FileOnDisk> SignLink::openPreferencesInternal(jvm::String cacheSubDir) {
    RT4_NOT_PORTED("SignLink.openPreferencesInternal(String)");
    /* Java:
    {
        String[] cacheLocations = new String[]{"c:/rscache/", "/rscache/", homeDir, "c:/windows/", "c:/winnt/", "c:/", "/tmp/", ""};
        for (int i = 0; i < cacheLocations.length; i++) {
            String cacheLocation = cacheLocations[i];
            if (cacheLocation.length() <= 0 || (new File(cacheLocation)).exists()) {
                try {
                    return new FileOnDisk(new File(cacheLocation, "jagex_" + cacheSubDir + "_preferences.dat"), "rw", 10000L);
                } catch (Exception ex) {
                }
            }
        }
        return null;
    }
    */
}

// signlink!ll.a (Ljava/lang/String;IZLjava/lang/String;)Ljava/io/File;
jvm::Ref<jvm::File> SignLink::getFile(jvm::String cacheSubDir, jint storeId, jvm::String name) {
    RT4_NOT_PORTED("SignLink.getFile(String, int, String)");
    /* Java:
    {
        File cachedFile = (File) fileCache.get(name);
        if (cachedFile != null) {
            return cachedFile;
        }
        String[] cacheLocations = new String[]{homeDir, "c:/rscache/", "/rscache/", "c:/windows/", "c:/winnt/", "c:/", "/tmp/", ""};
        String[] cacheDirs = new String[]{"cache", ".runite_rs", ".530file_store_" + storeId, ".jagex_cache_" + storeId, ".file_store_" + storeId};
        for (int attempt = 0; attempt < 2; attempt++) {
            for (int i = 0; i < cacheDirs.length; i++) {
                for (int j = 0; j < cacheLocations.length; j++) {
                    String path = cacheLocations[j] + cacheDirs[i] + "/" + (cacheSubDir == null ? "" : cacheSubDir + "/") + name;
                    RandomAccessFile randomAccessFile = null;
                    try {
                        File file = new File(path);
                        if (attempt != 0 || file.exists()) {
                            String cacheLocation = cacheLocations[j];
                            if (attempt != 1 || cacheLocation.length() <= 0 || (new File(cacheLocation)).exists()) {
                                (new File(cacheLocations[j] + cacheDirs[i])).mkdir();
                                if (cacheSubDir != null) {
                                    (new File(cacheLocations[j] + cacheDirs[i] + "/" + cacheSubDir)).mkdir();
                                }
                                randomAccessFile = new RandomAccessFile(file, "rw");
                                int firstByte = randomAccessFile.read();
                                randomAccessFile.seek(0L);
                                randomAccessFile.write(firstByte);
                                randomAccessFile.seek(0L);
                                randomAccessFile.close();
                                fileCache.put(name, file);
                                return file;
                            }
                        }
                    } catch (Exception ex) {
                        try {
                            if (randomAccessFile != null) {
                                randomAccessFile.close();
                            }
                        } catch (Exception ex2) {
                        }
                    }
                }
            }
        }
        throw new RuntimeException();
    }
    */
}

// signlink!ll.a (I)V
void SignLink::breakConnection() {
    SignLink::breakConnectionsUntil = MonotonicClock::currentTimeMillis() + INT64_C(5000);
}

// signlink!ll.a (Z)Z
jboolean SignLink::isFullScreenSupported() {
    return this->fullScreenManager != nullptr;
}

// signlink!ll.a (Ljava/lang/String;I)Lsignlink!im;
jvm::Ref<PrivilegedRequest> SignLink::openPreferences(jvm::String cacheSubDir) {
    RT4_NOT_PORTED("SignLink.openPreferences(String)");
    /* Java:
    {
        return this.enqueue(12, 0, cacheSubDir, 0);
    }
    */
}

// signlink!ll.a ([IIILjava/awt/Component;Ljava/awt/Point;I)Lsignlink!im;
jvm::Ref<PrivilegedRequest> SignLink::setCursor(jvm::JArray<jint> pixels, jint width, jvm::Ref<jext::java_awt_Component> component, jvm::Ref<jext::java_awt_Point> hotSpot, jint height) {
    return this->enqueue(17, height, jvm::JArray<jvm::Ref<jvm::JObject> >{component, pixels.toObject(), hotSpot}.toObject(), width);
}

// signlink!ll.a (IILjava/lang/Object;II)Lsignlink!im;
jvm::Ref<PrivilegedRequest> SignLink::enqueue(jint type, jint intArg1, jvm::Ref<jvm::JObject> objectArg, jint intArg2) {
    RT4_NOT_PORTED("SignLink.enqueue(int, int, Object, int)");
    /* Java:
    {
        PrivilegedRequest request = new PrivilegedRequest();
        request.intArg1 = intArg1;
        request.intArg2 = intArg2;
        request.type = type;
        request.objectArg = objectArg;
        synchronized (this) {
            if (this.requestQueueTail == null) {
                this.requestQueueTail = this.requestQueueHead = request;
            } else {
                this.requestQueueTail.next = request;
                this.requestQueueTail = request;
            }
            this.notify();
            return request;
        }
    }
    */
}

// signlink!ll.a (Ljava/awt/Frame;I)Lsignlink!im;
jvm::Ref<PrivilegedRequest> SignLink::exitFullScreen(jvm::Ref<jext::java_awt_Frame> frame) {
    return this->enqueue(7, 0, frame, 0);
}

// signlink!ll.a (ZLjava/net/URL;)Lsignlink!im;
jvm::Ref<PrivilegedRequest> SignLink::openUrlStream(jvm::Ref<jext::java_net_URL> url) {
    return this->enqueue(4, 0, url, 0);
}

// signlink!ll.a (BLjava/lang/String;I)Lsignlink!im;
jvm::Ref<PrivilegedRequest> SignLink::openSocket(jvm::String hostname, jint port) {
    RT4_NOT_PORTED("SignLink.openSocket(String, int)");
    /* Java:
    {
        System.out.println("openSocket(" + hostname + ":" + port + ")");
        return this.enqueue(1, 0, hostname, port);
    }
    */
}

// signlink!ll.a (Ljava/lang/Class;I)Lsignlink!im;
jvm::Ref<PrivilegedRequest> SignLink::unloadGlNatives(jvm::Ref<jext::java_lang_Class> targetClass) {
    return this->enqueue(11, 0, targetClass, 0);
}

// signlink!ll.a (Ljava/lang/Class;[Ljava/lang/Class;ILjava/lang/String;)Lsignlink!im;
jvm::Ref<PrivilegedRequest> SignLink::getDeclaredMethod(jvm::Ref<jext::java_lang_Class> targetClass, jvm::JArray<jvm::Ref<jext::java_lang_Class> > parameterTypes, jvm::String name) {
    RT4_NOT_PORTED("SignLink.getDeclaredMethod(Class, Class[], String)");
    /* Java:
    {
        return this.enqueue(8, 0, new Object[]{targetClass, name, parameterTypes}, 0);
    }
    */
}

// signlink!ll.run ()V
void SignLink::run() {
    RT4_NOT_PORTED("SignLink.run()");
    /* Java:
    {
        while (true) {
            PrivilegedRequest request;
            synchronized (this) {
                while (true) {
                    if (this.stop) {
                        return;
                    }
                    if (this.requestQueueHead != null) {
                        request = this.requestQueueHead;
                        this.requestQueueHead = this.requestQueueHead.next;
                        if (this.requestQueueHead == null) {
                            this.requestQueueTail = null;
                        }
                        break;
                    }
                    try {
                        this.wait();
                    } catch (InterruptedException ex) {
                    }
                }
            }
            try {
                int type = request.type;
                Object[] args;
                if (type == 1) {
                    if (breakConnectionsUntil > MonotonicClock.currentTimeMillis()) {
                        throw new IOException();
                    }
                    request.result = new Socket(InetAddress.getByName((String) request.objectArg), request.intArg2);
                } else if (type == 2) {
                    Thread thread = new Thread((Runnable) request.objectArg);
                    thread.setDaemon(true);
                    thread.start();
                    thread.setPriority(request.intArg2);
                    request.result = thread;
                } else if (type == 3) {
                    if (MonotonicClock.currentTimeMillis() < breakConnectionsUntil) {
                        throw new IOException();
                    }
                    String ip = (request.intArg2 >> 24 & 0xFF) + "." + (request.intArg2 >> 16 & 0xFF) + "." + (request.intArg2 >> 8 & 0xFF) + "." + (request.intArg2 & 0xFF);
                    request.result = InetAddress.getByName(ip).getHostName();
                } else if (type == 4) {
                    if (breakConnectionsUntil > MonotonicClock.currentTimeMillis()) {
                        throw new IOException();
                    }
                    request.result = new DataInputStream(((URL) request.objectArg).openStream());
                } else if (type == 5) {
                    request.result = this.fullScreenManager.getDisplayModes();
                } else if (type == 6) {
                    Frame frame = new Frame("Jagex Full Screen");
                    request.result = frame;
                    frame.setResizable(false);
                    frame.setBackground(Color.black);
                    this.fullScreenManager.enter(request.intArg1 & 0xFFFF, request.intArg1 >> 16, request.intArg2 & 0xFFFF, frame, request.intArg2 >>> 16);
                } else if (type == 7) {
                    this.fullScreenManager.exit();
                } else if (type == 8) {
                    args = (Object[]) request.objectArg;
                    if (((Class) args[0]).getClassLoader() == null) {
                        throw new SecurityException();
                    }
                    request.result = ((Class) args[0]).getDeclaredMethod((String) args[1], (Class[]) args[2]);
                } else if (type == 9) {
                    args = (Object[]) request.objectArg;
                    if (((Class) args[0]).getClassLoader() == null) {
                        throw new SecurityException();
                    }
                    request.result = ((Class) args[0]).getDeclaredField((String) args[1]);
                } else if (type == 10) {
                    //GLProfile.initSingleton(); //this is no longer necessary with jogl versions 2.0+.
                } else if (type == 11) {
                    GLProfile.shutdown();
                } else if (type == 12) {
                    String cacheSubDir = (String) request.objectArg;
                    FileOnDisk preferences = openPreferencesInternal(cacheSubDir);
                    request.result = preferences;
                } else if (type == 14) {
                    int x = request.intArg1;
                    int y = request.intArg2;
                    this.cursorManager.setPosition(y, x);
                } else if (type == 15) {
                    boolean reset = request.intArg2 != 0;
                    Component component = (Component) request.objectArg;
                    this.cursorManager.setComponent(component, reset);
                } else if (type == 17) {
                    args = (Object[]) request.objectArg;
                    this.cursorManager.setCursor((Point) args[2], request.intArg2, (Component) args[0], request.intArg1, (int[]) args[1]);
                } else if (type == 16) {
                    try {
                        if (!osName.startsWith("win")) {
                            throw new Exception();
                        }
                        String url = (String) request.objectArg;
                        if (!url.startsWith("http://") && !url.startsWith("https://")) {
                            throw new Exception();
                        }
                        String safeChars = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789?&=,.%+-_#:/\*";
                        for (int i = 0; i < url.length(); i++) {
                            if (safeChars.indexOf(url.charAt(i)) == -1) {
                                throw new Exception();
                            }
                        }
                        Runtime.getRuntime().exec("cmd /c start \"j\" \"" + url + "\"");
                        request.result = null;
                    } catch (Exception ex) {
                        request.result = ex;
                    }
                } else {
                    throw new Exception();
                }
                request.status = 1;
            } catch (ThreadDeath ex) {
                throw ex;
            } catch (Throwable ex) {
                request.status = 2;
            }
        }
    }
    */
}

// signlink!ll.a (ILjava/lang/Class;)Lsignlink!im;
jvm::Ref<PrivilegedRequest> SignLink::loadGlNatives(jvm::Ref<jext::java_lang_Class> targetClass) {
    return this->enqueue(10, 0, targetClass, 0);
}

// signlink!ll.b (I)V
void SignLink::stop() {
    RT4_NOT_PORTED("SignLink.stop()");
    /* Java:
    {
        synchronized (this) {
            this.stop = true;
            this.notifyAll();
        }
        try {
            this.thread.join();
        } catch (InterruptedException ex) {
        }
        if (this.cacheData != null) {
            try {
                this.cacheData.close();
            } catch (IOException ex) {
            }
        }
        if (this.cacheMasterIndex != null) {
            try {
                this.cacheMasterIndex.close();
            } catch (IOException ex) {
            }
        }
        if (this.cacheIndexes != null) {
            for (int i = 0; i < this.cacheIndexes.length; i++) {
                if (this.cacheIndexes[i] != null) {
                    try {
                        this.cacheIndexes[i].close();
                    } catch (IOException ex) {
                    }
                }
            }
        }
        if (this.uid != null) {
            try {
                this.uid.close();
            } catch (IOException ex) {
            }
        }
    }
    */
}

// signlink!ll.b (B)Lsignlink!ai;
jvm::Ref<AudioSource> SignLink::getAudioSource() {
    return this->audioSource;
}

// signlink!ll.a (ILjava/lang/String;Ljava/lang/Class;)Lsignlink!im;
jvm::Ref<PrivilegedRequest> SignLink::getDeclaredField(jvm::String name, jvm::Ref<jext::java_lang_Class> targetClass) {
    RT4_NOT_PORTED("SignLink.getDeclaredField(String, Class)");
    /* Java:
    {
        return this.enqueue(9, 0, new Object[]{targetClass, name}, 0);
    }
    */
}

// signlink!ll.a (II)Lsignlink!im;
jvm::Ref<PrivilegedRequest> SignLink::getReverseDns(jint ip) {
    return this->enqueue(3, 0, nullptr, ip);
}

// signlink!ll.a (IIIII)Lsignlink!im;
jvm::Ref<PrivilegedRequest> SignLink::enterFullScreen(jint bitDepth, jint height, jint width) {
    return this->enqueue(6, bitDepth << 16, nullptr, (width << 16) + height);
}

// signlink!ll.a (IILjava/lang/Runnable;)Lsignlink!im;
jvm::Ref<PrivilegedRequest> SignLink::startThread(jint priority, jvm::Ref<jext::java_lang_Runnable> runnable) {
    return this->enqueue(2, 0, runnable, priority);
}

// signlink!ll.a (Ljava/lang/String;Z)Lsignlink!im;
jvm::Ref<PrivilegedRequest> SignLink::openUrl(jvm::String url) {
    RT4_NOT_PORTED("SignLink.openUrl(String)");
    /* Java:
    {
        return this.enqueue(16, 0, url, 0);
    }
    */
}

// signlink!ll.a (B)Lsignlink!im;
jvm::Ref<PrivilegedRequest> SignLink::getDisplayModes() {
    return this->enqueue(5, 0, nullptr, 0);
}

// static initializers, in Java's textual order
void SignLink::clinit() {
    RT4_NOT_PORTED("SignLink.<clinit>");
    /* Java (remaining static initializers):
    fileCache = new Hashtable(16);
    */
}


} // namespace rt4
