// rt4/DisplayMode.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/DisplayMode.h"

#include "rt4/ArrayUtils.h"
#include "rt4/ClientProt.h"
#include "rt4/Fonts.h"
#include "rt4/FrameBuffer.h"
#include "rt4/GameShell.h"
#include "rt4/GlRenderer.h"
#include "rt4/GlTile.h"
#include "rt4/InterfaceList.h"
#include "rt4/Js5GlTextureProvider.h"
#include "rt4/Keyboard.h"
#include "rt4/LoadingBar.h"
#include "rt4/LocalizedText.h"
#include "rt4/LoginManager.h"
#include "rt4/Mouse.h"
#include "rt4/ParticleSystem.h"
#include "rt4/Preferences.h"
#include "rt4/PrivilegedRequest.h"
#include "rt4/Protocol.h"
#include "rt4/Rasteriser.h"
#include "rt4/SceneGraph.h"
#include "rt4/SignLink.h"
#include "rt4/SoftwareModel.h"
#include "rt4/SoftwareRaster.h"
#include "rt4/ThreadUtils.h"
#include "rt4/client.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- DisplayMode -----------------------------------------------------------

jvm::JArray<jvm::Ref<DisplayMode> > DisplayMode::cachedDisplayModes;
jboolean DisplayMode::start_GLRenderer = false;
jboolean DisplayMode::resizable = false;
jlong DisplayMode::canvasReplaceTime = INT64_C(0);
jboolean DisplayMode::resizableSD = false;

DisplayMode::DisplayMode() {
}

DisplayMode::~DisplayMode() {
}

// client!c.a (Ljava/awt/Frame;ZLsignlink!ll;)V
void DisplayMode::exitFullScreen(jvm::Ref<jext::java_awt_Frame> frame, jvm::Ref<SignLink> signLink) {
    RT4_NOT_PORTED("DisplayMode.exitFullScreen(Frame, SignLink)");
    /* Java:
    {
        while (true) {
            PrivilegedRequest request = signLink.exitFullScreen(frame);
            while (request.status == 0) {
                ThreadUtils.sleep(10L);
            }
            if (request.status == 1) {
                frame.setVisible(false);
                frame.dispose();
                return;
            }
            ThreadUtils.sleep(100L);
        }
    }
    */
}

// client!th.a (ZIIII)V
void DisplayMode::setWindowMode(jboolean replaceCanvas, jint newMode, jint width, jint height) {
    DisplayMode::canvasReplaceTime = INT64_C(0);
    jint currentMode = DisplayMode::getWindowMode();
    if ((newMode == 3) || (currentMode == 3)) {
        replaceCanvas = true;
    }
    jboolean useHD = currentMode > 0 != newMode > 0;
    if (replaceCanvas && newMode > 0 && !DisplayMode::resizableSD) {
        useHD = true;
    }
    DisplayMode::setWindowMode(replaceCanvas, newMode, useHD, currentMode, width, height);
}

// client!le.a (I)I
jint DisplayMode::getWindowMode() {
    if (GameShell::fullScreenFrame != nullptr) {
        return 3;
    } else if ((GlRenderer::enabled && DisplayMode::resizable) || DisplayMode::resizableSD) {
        return 2;
    } else if (GlRenderer::enabled && !DisplayMode::resizable) {
        return 1;
    } else {
        return 0;
    }
}

// client!pm.a (ZIZIZII)V
void DisplayMode::setWindowMode(jboolean replaceCanvas, jint newMode, jboolean useHD, jint currentMode, jint width, jint height) {
    RT4_NOT_PORTED("DisplayMode.setWindowMode(boolean, int, boolean, int, int, int)");
    /* Java:
    {
        if (useHD) {
            GlRenderer.quit();
        }
        if (GameShell.fullScreenFrame != null && (newMode != 3 || width != Preferences.fullScreenWidth || height != Preferences.fullScreenHeight)) {
            exitFullScreen(GameShell.fullScreenFrame, GameShell.signLink);
            GameShell.fullScreenFrame = null;
        }
        if (newMode == 3 && GameShell.fullScreenFrame == null) {
            GameShell.fullScreenFrame = createFullScreenFrame(0, height, width, GameShell.signLink);
            if (GameShell.fullScreenFrame != null) {
                Preferences.fullScreenHeight = height;
                Preferences.fullScreenWidth = width;
                Preferences.write(GameShell.signLink);
            }
        }
        /\**
         * If somehow the above code block fails to produce a frame for Fullscreen then this block is a safeguard
         * to fall back to Standard Mode.
          *\/
        if (newMode == 3 && GameShell.fullScreenFrame == null) {
            setWindowMode(true, Preferences.favoriteWorlds, true, currentMode, -1, -1);
            return;
        }
        Container container;
        if (GameShell.fullScreenFrame != null) {
            container = GameShell.fullScreenFrame;
        } else if (GameShell.frame == null) {
            container = GameShell.signLink.applet;
        } else {
            container = GameShell.frame;
        }
        GameShell.frameWidth = container.getSize().width;
        GameShell.frameHeight = container.getSize().height;
        Insets insets;
        if (GameShell.frame == container) {
            insets = GameShell.frame.getInsets();
            GameShell.frameWidth -= insets.right + insets.left;
            GameShell.frameHeight -= insets.bottom + insets.top;
        }
        if (newMode >= 2 || resizableSD) {
            GameShell.canvasWidth = GameShell.frameWidth;
            GameShell.canvasHeight = GameShell.frameHeight;
            GameShell.leftMargin = 0;
            GameShell.topMargin = 0;
        } else {
            GameShell.topMargin = 0;
            GameShell.leftMargin = (GameShell.frameWidth - 765) / 2;
            GameShell.canvasWidth = 765;
            GameShell.canvasHeight = 503;
        }
        /\**
         * This code bock executes for Fullscreen mode and removes current canvas in main frame window
         * with a new canvas for the fullscreen frame window. Else if no canvas is replaced then just makes
         * size adjustments to current canvas.
         *\/
        if (replaceCanvas) {
            Keyboard.stop(GameShell.canvas);
            Mouse.stop(GameShell.canvas);
            if (client.mouseWheel != null) {
                client.mouseWheel.stop(GameShell.canvas);
            }
            client.instance.addCanvas();
            Keyboard.start(GameShell.canvas);
            Mouse.start(GameShell.canvas);
            if (client.mouseWheel != null) {
                client.mouseWheel.start(GameShell.canvas);
            }
        } else {
            if (GlRenderer.enabled) {
                GlRenderer.setCanvasSize(GameShell.canvasWidth, GameShell.canvasHeight);
            }
            GameShell.canvas.setSize(GameShell.canvasWidth, GameShell.canvasHeight);
            if (GameShell.frame == container) {
                insets = GameShell.frame.getInsets();
                GameShell.canvas.setLocation(insets.left + GameShell.leftMargin, insets.top + GameShell.topMargin);
            } else {
                GameShell.canvas.setLocation(GameShell.leftMargin, GameShell.topMargin);
            }
        }
        /\**
         * newMode 0 is no mode, so this would be a reset of the canvas and glrenderer
         *\/
        if (newMode == 0 && currentMode > 0) {
            GlRenderer.createAndDestroyContext(GameShell.canvas);
        }
        /\**
         *  This Code block starts on mode 1=HD,2=HDResize,3=Fullscreen. It also Starts the GLrenderer.
         *\/
        if (useHD && newMode > 0) {
            GameShell.canvas.setIgnoreRepaint(true);
            if (!start_GLRenderer) {
                SceneGraph.clear();
                SoftwareRaster.frameBuffer = null;
                SoftwareRaster.frameBuffer = FrameBuffer.create(GameShell.canvasHeight, GameShell.canvasWidth, GameShell.canvas);
                SoftwareRaster.clear();
                if (client.gameState == 5) {
                    LoadingBar.render(true, Fonts.b12Full);
                } else {
                    Fonts.drawTextOnScreen(false, LocalizedText.LOADING);
                }
                try {
                    Graphics graphics = GameShell.canvas.getGraphics();
                    SoftwareRaster.frameBuffer.draw(graphics);
                } catch (Exception ignored) {
                }
                GameShell.paintFrameLetterbox(); // Creates a black background for SD Mode window, gameplay frame will render on top of.
                if (currentMode == 0) {
                    if(resizableSD)
                        SoftwareRaster.frameBuffer = FrameBuffer.create(GameShell.frameHeight, GameShell.frameWidth, GameShell.canvas);
                    else
                        SoftwareRaster.frameBuffer = FrameBuffer.create(503, 765, GameShell.canvas);
                } else {
                    SoftwareRaster.frameBuffer = null;
                }

                /\**
                 * Code below tries to trigger GLProfile.initSingleton() through a queue in PrivilegedRequest where it waits
                 * for its turn. This along with the while loop waits long enough to cause a de-sync in the start process which causes
                 * lag and delay when switching to HD Mode and when launching the client in HD Mode.
                 * GLProfile.initSingleton() is automatically run starting with jogl 2.0 and later. So no need to execute it.
                 * After it returns status code 1, it also sets an important variable start_GLRenderer to true.
                 * This triggers the needed GLRenderer.init() function which we can control to be true manually as intended.
                 **\/

                /\**
                 PrivilegedRequest glNativesRequest = GameShell.signLink.loadGlNatives(client.instance.getClass());
                 while (glNativesRequest.status == 0) {
                 ThreadUtils.sleep(100L);
                 }
                 if (glNativesRequest.status == 1) {
                 start_GLRenderer = true;
                 }
                 *\/

                start_GLRenderer = true; // Manually set here to allow GLRenderer.init() to execute.
            }
            if (start_GLRenderer) {
                GlRenderer.init(GameShell.canvas, Preferences.antiAliasingMode * 2);
            }
        }
        // If HD Mode fails, this restarts the whole process to enter into SD Mode
        if (!GlRenderer.enabled && newMode > 0) {
            setWindowMode(true, 0, true, currentMode, -1, -1);
            return;
        }
        /\**
         * Executes once when the client is launched. Doesn't need to be executed more than that.
         *\/
        if (newMode > 0 && currentMode == 0) {
            GameShell.thread.setPriority(5);
            SoftwareRaster.frameBuffer = null;
            SoftwareModel.enableDepthSortMode();
            ((Js5GlTextureProvider) Rasteriser.textureProvider).setCapacity(200);
            if (Preferences.highDetailLighting) {
                Rasteriser.setBrightness(0.7F);
            }
            LoginManager.clearLoginScreenSprites();
        } else if (newMode == 0 && currentMode > 0) { // This is when client switches from any other mode to SD Mode
            GameShell.thread.setPriority(1);
            if(resizableSD)
                SoftwareRaster.frameBuffer = FrameBuffer.create(GameShell.frameHeight, GameShell.frameWidth, GameShell.canvas);
            else
                SoftwareRaster.frameBuffer = FrameBuffer.create(503, 765, GameShell.canvas);
            SoftwareModel.enableBucketSortMode();
            ParticleSystem.quit();
            ((Js5GlTextureProvider) Rasteriser.textureProvider).setCapacity(20);
            if (Preferences.highDetailLighting) {
                if (Preferences.brightness == 1) {
                    Rasteriser.setBrightness(0.9F);
                }
                if (Preferences.brightness == 2) {
                    Rasteriser.setBrightness(0.8F);
                }
                if (Preferences.brightness == 3) {
                    Rasteriser.setBrightness(0.7F);
                }
                if (Preferences.brightness == 4) {
                    Rasteriser.setBrightness(0.6F);
                }
            }
            GlTile.resetStaticBuffers();
            LoginManager.clearLoginScreenSprites();
        }
        SceneGraph.levelsHidden = !SceneGraph.allLevelsAreVisible();
        if (useHD) {
            client.reloadResourcesOnDisplayModeChange();
        }
        resizable = newMode == 2; // resizeable should only be done in HD-Resizeable mode and not full screen mode.
        if (InterfaceList.topLevelInterface != -1) {
            InterfaceList.layoutTopLevel(true);
        }
        if (Protocol.socket != null && (client.gameState == 30 || client.gameState == 25)) {
            ClientProt.sendWindowDetails();
        }
        for (int i = 0; i < 100; i++) {
            InterfaceList.rectangleDirty[i] = true;
        }
        GameShell.fullRedraw = true;
        PluginRepository.reloadPlugins();
    }
    */
}

// client!ab.c (B)[Lclient!od;
jvm::JArray<jvm::Ref<DisplayMode> > DisplayMode::getDisplayModes() {
    RT4_NOT_PORTED("DisplayMode.getDisplayModes()");
    /* Java:
    {
        if (cachedDisplayModes == null) {
            DisplayMode[] available = getAvailableDisplayModes(GameShell.signLink);
            DisplayMode[] filtered = new DisplayMode[available.length];
            int count = 0;
            nextMode:
            for (int i = 0; i < available.length; i++) {
                DisplayMode mode = available[i];
                if ((mode.bitDepth <= 0 || mode.bitDepth >= 24) && mode.width >= 800 && mode.height >= 600) {
                    for (int j = 0; j < count; j++) {
                        DisplayMode existing = filtered[j];
                        if (mode.width == existing.width && existing.height == mode.height) {
                            if (mode.bitDepth > existing.bitDepth) {
                                filtered[j] = mode;
                            }
                            continue nextMode;
                        }
                    }
                    filtered[count] = mode;
                    count++;
                }
            }
            cachedDisplayModes = new DisplayMode[count];
            ArrayUtils.copy(filtered, 0, cachedDisplayModes, 0, count);
            int[] sortKeys = new int[cachedDisplayModes.length];
            for (int i = 0; i < cachedDisplayModes.length; i++) {
                DisplayMode mode = cachedDisplayModes[i];
                sortKeys[i] = mode.height * mode.width;
            }
            ArrayUtils.sort(sortKeys, cachedDisplayModes);
        }
        return cachedDisplayModes;
    }
    */
}

// client!pm.a (ILsignlink!ll;)[Lclient!od;
jvm::JArray<jvm::Ref<DisplayMode> > DisplayMode::getAvailableDisplayModes(jvm::Ref<SignLink> signLink) {
    if (!signLink->isFullScreenSupported()) {
        return jvm::JArray<jvm::Ref<DisplayMode> >(0);
    }
    jvm::Ref<PrivilegedRequest> request = signLink->getDisplayModes();
    while (request->status == 0) {
        ThreadUtils::sleep(INT64_C(10));
    }
    if (request->status == 2) {
        return jvm::JArray<jvm::Ref<DisplayMode> >(0);
    }
    jvm::JArray<jint> data = jvm::JArray<jint>::fromObject(request->result);
    jvm::JArray<jvm::Ref<DisplayMode> > modes = jvm::JArray<jvm::Ref<DisplayMode> >(data.length() >> 2);
    for (jint i = 0; i < modes.length(); i++) {
        jvm::Ref<DisplayMode> mode = jvm::jnew<DisplayMode>();
        modes[i] = mode;
        mode->width = data[i << 2];
        mode->height = data[(i << 2) + 1];
        mode->bitDepth = data[(i << 2) + 2];
        mode->refreshRate = data[(i << 2) + 3];
    }
    return modes;
}

// client!nf.a (IIIIILsignlink!ll;)Ljava/awt/Frame;
jvm::Ref<jext::java_awt_Frame> DisplayMode::createFullScreenFrame(jint bitDepth, jint height, jint width, jvm::Ref<SignLink> signLink) {
    RT4_NOT_PORTED("DisplayMode.createFullScreenFrame(int, int, int, SignLink)");
    /* Java:
    {
        if (!signLink.isFullScreenSupported()) {
            return null;
        }
        DisplayMode[] displayModes = getAvailableDisplayModes(signLink);
        if (displayModes == null) {
            return null;
        }
        boolean found = false;
        for (int i = 0; i < displayModes.length; i++) {
            if (width == displayModes[i].width && height == displayModes[i].height && (!found || displayModes[i].bitDepth > bitDepth)) {
                bitDepth = displayModes[i].bitDepth;
                found = true;
            }
        }
        if (!found) {
            return null;
        }
        PrivilegedRequest request = signLink.enterFullScreen(bitDepth, height, width);
        while (request.status == 0) {
            ThreadUtils.sleep(10L);
        }
        Frame frame = (Frame) request.result;
        if (frame == null) {
            return null;
        } else if (request.status == 2) {
            exitFullScreen(frame, signLink);
            return null;
        } else {
            return frame;
        }
    }
    */
}


} // namespace rt4
