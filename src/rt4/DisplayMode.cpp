// rt4/DisplayMode.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/DisplayMode.h"

#include "rt4/ArrayUtils.h"
#include "rt4/BufferedSocket.h"
#include "rt4/ClientProt.h"
#include "rt4/Font.h"
#include "rt4/Fonts.h"
#include "rt4/FrameBuffer.h"
#include "rt4/GameShell.h"
#include "rt4/GlRenderer.h"
#include "rt4/GlTile.h"
#include "rt4/InterfaceList.h"
#include "rt4/JagString.h"
#include "rt4/Js5GlTextureProvider.h"
#include "rt4/Keyboard.h"
#include "rt4/LoadingBar.h"
#include "rt4/LocalizedText.h"
#include "rt4/LoginManager.h"
#include "rt4/Mouse.h"
#include "rt4/MouseWheel.h"
#include "rt4/ParticleSystem.h"
#include "rt4/Preferences.h"
#include "rt4/PrivilegedRequest.h"
#include "rt4/Protocol.h"
#include "rt4/Rasteriser.h"
#include "rt4/SceneGraph.h"
#include "rt4/SignLink.h"
#include "rt4/SoftwareModel.h"
#include "rt4/SoftwareRaster.h"
#include "rt4/TextureProvider.h"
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
    while (true) {
        jvm::Ref<PrivilegedRequest> request = signLink->exitFullScreen(frame);
        while (request->status == 0) {
            ThreadUtils::sleep(INT64_C(10));
        }
        if (request->status == 1) {
            frame->setVisible(false);
            frame->dispose();
            return;
        }
        ThreadUtils::sleep(INT64_C(100));
    }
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
    if (useHD) {
        GlRenderer::quit();
    }
    if (GameShell::fullScreenFrame != nullptr && ((newMode != 3) || (width != Preferences::fullScreenWidth) || (height != Preferences::fullScreenHeight))) {
        DisplayMode::exitFullScreen(GameShell::fullScreenFrame, GameShell::signLink);
        GameShell::fullScreenFrame = nullptr;
    }
    if (newMode == 3 && GameShell::fullScreenFrame == nullptr) {
        GameShell::fullScreenFrame = DisplayMode::createFullScreenFrame(0, height, width, GameShell::signLink);
        if (GameShell::fullScreenFrame != nullptr) {
            Preferences::fullScreenHeight = height;
            Preferences::fullScreenWidth = width;
            Preferences::write(GameShell::signLink);
        }
    }
    if (newMode == 3 && GameShell::fullScreenFrame == nullptr) {
        DisplayMode::setWindowMode(true, Preferences::favoriteWorlds, true, currentMode, -1, -1);
        return;
    }
    jvm::Ref<jext::java_awt_Container> container;
    if (GameShell::fullScreenFrame != nullptr) {
        container = GameShell::fullScreenFrame;
    } else if (GameShell::frame == nullptr) {
        container = GameShell::signLink->applet;
    } else {
        container = GameShell::frame;
    }
    GameShell::frameWidth = container->getSize()->width;
    GameShell::frameHeight = container->getSize()->height;
    jvm::Ref<jext::java_awt_Insets> insets;
    if (static_cast<const jvm::JObject*>(GameShell::frame.get()) == static_cast<const jvm::JObject*>(container.get())) {
        insets = GameShell::frame->getInsets();
        GameShell::frameWidth -= insets->right + insets->left;
        GameShell::frameHeight -= insets->bottom + insets->top;
    }
    if ((newMode >= 2) || DisplayMode::resizableSD) {
        GameShell::canvasWidth = GameShell::frameWidth;
        GameShell::canvasHeight = GameShell::frameHeight;
        GameShell::leftMargin = 0;
        GameShell::topMargin = 0;
    } else {
        GameShell::topMargin = 0;
        GameShell::leftMargin = (GameShell::frameWidth - 765) / 2;
        GameShell::canvasWidth = 765;
        GameShell::canvasHeight = 503;
    }
    GameShell::fitCanvas(newMode);
    if (replaceCanvas) {
        Keyboard::stop(GameShell::canvas);
        Mouse::stop(GameShell::canvas);
        if (client::mouseWheel != nullptr) {
            client::mouseWheel->stop(GameShell::canvas);
        }
        client::instance->addCanvas();
        Keyboard::start(GameShell::canvas);
        Mouse::start(GameShell::canvas);
        if (client::mouseWheel != nullptr) {
            client::mouseWheel->start(GameShell::canvas);
        }
    } else {
        if (GlRenderer::enabled) {
            GlRenderer::setCanvasSize(GameShell::canvasWidth, GameShell::canvasHeight);
        }
        GameShell::canvas->setSize(GameShell::canvasWidth, GameShell::canvasHeight);
        if (static_cast<const jvm::JObject*>(GameShell::frame.get()) == static_cast<const jvm::JObject*>(container.get())) {
            insets = GameShell::frame->getInsets();
            GameShell::canvas->setLocation(insets->left + GameShell::leftMargin, insets->top + GameShell::topMargin);
        } else {
            GameShell::canvas->setLocation(GameShell::leftMargin, GameShell::topMargin);
        }
    }
    if (newMode == 0 && currentMode > 0) {
        GlRenderer::createAndDestroyContext(GameShell::canvas);
    }
    if (useHD && newMode > 0) {
        GameShell::canvas->setIgnoreRepaint(true);
        if (!DisplayMode::start_GLRenderer) {
            SceneGraph::clear();
            SoftwareRaster::frameBuffer = nullptr;
            SoftwareRaster::frameBuffer = FrameBuffer::create(GameShell::canvasHeight, GameShell::canvasWidth, GameShell::canvas);
            SoftwareRaster::clear();
            if (client::gameState == 5) {
                LoadingBar::render(true, Fonts::b12Full);
            } else {
                Fonts::drawTextOnScreen(false, LocalizedText::LOADING);
            }
            try {
                jvm::Ref<jext::java_awt_Graphics> graphics = GameShell::canvas->getGraphics();
                SoftwareRaster::frameBuffer->draw(graphics);
            } catch (const jvm::Exception&) {
            }
            GameShell::paintFrameLetterbox();
            if (currentMode == 0) {
                if (DisplayMode::resizableSD) {
                    SoftwareRaster::frameBuffer = FrameBuffer::create(GameShell::frameHeight, GameShell::frameWidth, GameShell::canvas);
                } else {
                    SoftwareRaster::frameBuffer = FrameBuffer::create(503, 765, GameShell::canvas);
                }
            } else {
                SoftwareRaster::frameBuffer = nullptr;
            }
            DisplayMode::start_GLRenderer = true;
        }
        if (DisplayMode::start_GLRenderer) {
            GlRenderer::init(GameShell::canvas, Preferences::antiAliasingMode * 2);
        }
    }
    if (!GlRenderer::enabled && newMode > 0) {
        DisplayMode::setWindowMode(true, 0, true, currentMode, -1, -1);
        return;
    }
    if (newMode > 0 && currentMode == 0) {
        GameShell::thread->setPriority(5);
        SoftwareRaster::frameBuffer = nullptr;
        SoftwareModel::enableDepthSortMode();
        (jvm::jcast<Js5GlTextureProvider>(Rasteriser::textureProvider))->setCapacity(200);
        if (Preferences::highDetailLighting) {
            Rasteriser::setBrightness(0.7f);
        }
        LoginManager::clearLoginScreenSprites();
    } else if (newMode == 0 && currentMode > 0) {
        GameShell::thread->setPriority(1);
        if (DisplayMode::resizableSD) {
            SoftwareRaster::frameBuffer = FrameBuffer::create(GameShell::frameHeight, GameShell::frameWidth, GameShell::canvas);
        } else {
            SoftwareRaster::frameBuffer = FrameBuffer::create(503, 765, GameShell::canvas);
        }
        SoftwareModel::enableBucketSortMode();
        ParticleSystem::quit();
        (jvm::jcast<Js5GlTextureProvider>(Rasteriser::textureProvider))->setCapacity(20);
        if (Preferences::highDetailLighting) {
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
        }
        GlTile::resetStaticBuffers();
        LoginManager::clearLoginScreenSprites();
    }
    SceneGraph::levelsHidden = !SceneGraph::allLevelsAreVisible();
    if (useHD) {
        client::reloadResourcesOnDisplayModeChange();
    }
    DisplayMode::resizable = newMode == 2;
    if (InterfaceList::topLevelInterface != -1) {
        InterfaceList::layoutTopLevel(true);
    }
    if (Protocol::socket != nullptr && ((client::gameState == 30) || (client::gameState == 25))) {
        ClientProt::sendWindowDetails();
    }
    for (jint i = 0; i < 100; i++) {
        InterfaceList::rectangleDirty[i] = true;
    }
    GameShell::fullRedraw = true;
    (void)0;
}

// client!ab.c (B)[Lclient!od;
jvm::JArray<jvm::Ref<DisplayMode> > DisplayMode::getDisplayModes() {
    if (DisplayMode::cachedDisplayModes == nullptr) {
        jvm::JArray<jvm::Ref<DisplayMode> > available = DisplayMode::getAvailableDisplayModes(GameShell::signLink);
        jvm::JArray<jvm::Ref<DisplayMode> > filtered = jvm::JArray<jvm::Ref<DisplayMode> >(available.length());
        jint count = 0;
        for (jint i = 0; i < available.length(); i++) {
            {
                jvm::Ref<DisplayMode> mode = available[i];
                if (((mode->bitDepth <= 0) || (mode->bitDepth >= 24)) && mode->width >= 800 && mode->height >= 600) {
                    for (jint j = 0; j < count; j++) {
                        jvm::Ref<DisplayMode> existing = filtered[j];
                        if (mode->width == existing->width && existing->height == mode->height) {
                            if (mode->bitDepth > existing->bitDepth) {
                                filtered[j] = mode;
                            }
                            goto nextMode_continue1;
                        }
                    }
                    filtered[count] = mode;
                    count++;
                }
            }
            nextMode_continue1:;
        }
        DisplayMode::cachedDisplayModes = jvm::JArray<jvm::Ref<DisplayMode> >(count);
        ArrayUtils::copy(jvm::CovariantArray<DisplayMode>(filtered), 0, jvm::CovariantArray<DisplayMode>(DisplayMode::cachedDisplayModes), 0, count);
        jvm::JArray<jint> sortKeys = jvm::JArray<jint>(DisplayMode::cachedDisplayModes.length());
        for (jint i = 0; i < DisplayMode::cachedDisplayModes.length(); i++) {
            jvm::Ref<DisplayMode> mode = DisplayMode::cachedDisplayModes[i];
            sortKeys[i] = mode->height * mode->width;
        }
        ArrayUtils::sort(sortKeys, jvm::CovariantArray<DisplayMode>(DisplayMode::cachedDisplayModes));
    }
    return DisplayMode::cachedDisplayModes;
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
    if (!signLink->isFullScreenSupported()) {
        return nullptr;
    }
    jvm::JArray<jvm::Ref<DisplayMode> > displayModes = DisplayMode::getAvailableDisplayModes(signLink);
    if (displayModes == nullptr) {
        return nullptr;
    }
    jboolean found = false;
    for (jint i = 0; i < displayModes.length(); i++) {
        if (width == displayModes[i]->width && height == displayModes[i]->height && (!found || (displayModes[i]->bitDepth > bitDepth))) {
            bitDepth = displayModes[i]->bitDepth;
            found = true;
        }
    }
    if (!found) {
        return nullptr;
    }
    jvm::Ref<PrivilegedRequest> request = signLink->enterFullScreen(bitDepth, height, width);
    while (request->status == 0) {
        ThreadUtils::sleep(INT64_C(10));
    }
    jvm::Ref<jext::java_awt_Frame> frame = jvm::jcast<jext::java_awt_Frame>(request->result);
    if (frame == nullptr) {
        return nullptr;
    } else if (request->status == 2) {
        DisplayMode::exitFullScreen(frame, signLink);
        return nullptr;
    } else {
        return frame;
    }
}


} // namespace rt4
