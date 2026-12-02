// rt4/FullScreenManager.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/FullScreenManager.h"

#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- FullScreenManager -----------------------------------------------------

// signlink!e.<init> ()V
FullScreenManager::FullScreenManager() {
    RT4_NOT_PORTED("FullScreenManager.<init>()");
    /* Java:
    {
        GraphicsEnvironment env = GraphicsEnvironment.getLocalGraphicsEnvironment();
        this.device = env.getDefaultScreenDevice();
        if (!this.device.isFullScreenSupported()) {
            GraphicsDevice[] devices = env.getScreenDevices();
            for (int i = 0; i < devices.length; i++) {
                GraphicsDevice d = devices[i];
                if (d != null && d.isFullScreenSupported()) {
                    this.device = d;
                    return;
                }
            }
            throw new Exception();
        }
    }
    */
}

FullScreenManager::~FullScreenManager() {
}

// signlink!e.a (Ljava/awt/Frame;B)V
void FullScreenManager::setFullScreenWindow(jvm::Ref<jext::java_awt_Frame> frame) {
    RT4_NOT_PORTED("FullScreenManager.setFullScreenWindow(Frame)");
    /* Java:
    {
        boolean wasValid = false;
        try {
            Field valid = Class.forName("sun.awt.Win32GraphicsDevice").getDeclaredField("valid");
            valid.setAccessible(true);
            boolean v = (Boolean) valid.get(this.device);
            if (v) {
                valid.set(this.device, Boolean.FALSE);
                wasValid = true;
            }
        } catch (Throwable ex) {
        }
        try {
            this.device.setFullScreenWindow(frame);
        } finally {
            if (wasValid) {
                try {
                    Field valid = Class.forName("sun.awt.Win32GraphicsDevice").getDeclaredField("valid");
                    valid.set(this.device, Boolean.TRUE);
                } catch (Throwable ex) {
                }
            }
        }
    }
    */
}

// signlink!e.a (IIIILjava/awt/Frame;I)V
void FullScreenManager::enter(jint refreshRate, jint bitDepth, jint height, jvm::Ref<jext::java_awt_Frame> frame, jint width) {
    RT4_NOT_PORTED("FullScreenManager.enter(int, int, int, Frame, int)");
    /* Java:
    {
        this.previousDisplayMode = this.device.getDisplayMode();
        if (this.previousDisplayMode == null) {
            throw new NullPointerException();
        }
        frame.setUndecorated(true);
        frame.enableInputMethods(false);
        this.setFullScreenWindow(frame);
        if (refreshRate == 0) {
            int previousRefreshRate = this.previousDisplayMode.getRefreshRate();
            DisplayMode[] displayModes = this.device.getDisplayModes();
            boolean foundMode = false;
            for (int i = 0; i < displayModes.length; i++) {
                if (displayModes[i].getWidth() == width && displayModes[i].getHeight() == height && bitDepth == displayModes[i].getBitDepth()) {
                    int r = displayModes[i].getRefreshRate();
                    if (!foundMode || Math.abs(r - previousRefreshRate) < Math.abs(refreshRate - previousRefreshRate)) {
                        foundMode = true;
                        refreshRate = r;
                    }
                }
            }
            if (!foundMode) {
                refreshRate = previousRefreshRate;
            }
        }
        this.device.setDisplayMode(new DisplayMode(width, height, bitDepth, refreshRate));
    }
    */
}

// signlink!e.a (Z)[I
jvm::JArray<jint> FullScreenManager::getDisplayModes() {
    RT4_NOT_PORTED("FullScreenManager.getDisplayModes()");
    /* Java:
    {
        DisplayMode[] displayModes = this.device.getDisplayModes();
        int[] result = new int[displayModes.length << 2];
        for (int i = 0; i < displayModes.length; i++) {
            result[i << 2] = displayModes[i].getWidth();
            result[(i << 2) + 1] = displayModes[i].getHeight();
            result[(i << 2) + 2] = displayModes[i].getBitDepth();
            result[(i << 2) + 3] = displayModes[i].getRefreshRate();
        }
        return result;
    }
    */
}

// signlink!e.a (I)V
void FullScreenManager::exit() {
    RT4_NOT_PORTED("FullScreenManager.exit()");
    /* Java:
    {
        if (this.previousDisplayMode != null) {
            this.device.setDisplayMode(this.previousDisplayMode);
            if (!this.device.getDisplayMode().equals(this.previousDisplayMode)) {
                throw new RuntimeException("Did not return to correct resolution!");
            }
            this.previousDisplayMode = null;
        }
        this.setFullScreenWindow(null);
    }
    */
}


} // namespace rt4
