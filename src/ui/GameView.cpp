#include "ui/GameView.h"

#include <cmath>
#include <algorithm>

#include "cache/Js5NetQueue.h"
#include "client/Archives.h"
#include "client/GameLoop.h"
#include "client/Client.h"
#include "config/Preferences.h"
#include "core/Arithmetic.h"
#include "core/LocalizedText.h"
#include "core/MathUtils.h"
#include "gamepad/PadControls.h"
#include "gamepad/PadTargets.h"
#include "graphics/Atmosphere.h"
#include "graphics/Fonts.h"
#include "graphics/GlRaster.h"
#include "graphics/GlRenderer.h"
#include "graphics/Materials.h"
#include "graphics/Model.h"
#include "graphics/Raster.h"
#include "graphics/Rasteriser.h"
#include "graphics/SoftwareRaster.h"
#include "graphics/Textures.h"
#include "platform/OpenGL.h"
#include "ui/Cross.h"
#include "ui/InterfaceList.h"
#include "ui/MiniMap.h"
#include "ui/MenuEntries.h"
#include "ui/MiniMenu.h"
#include "ui/Overheads.h"
#include "ui/InterfaceInput.h"
#include "world/Camera.h"
#include "world/Crowd.h"
#include "world/Effects.h"
#include "world/Lights.h"
#include "world/Player.h"
#include "world/PlayerList.h"
#include "world/Roofs.h"
#include "world/SceneGraph.h"
#include "world/SmoothMotion.h"
#include "world/SceneRenderer.h"
#include "world/User.h"
#include "graphics/ModelPicks.h"

namespace rt4 {


namespace {

bool isMouseIn(int left, int top, int width, int height) {
    const int mouseX = theClient().interfaceInput.mouseX, mouseY = theClient().interfaceInput.mouseY;
    return mouseX >= left && mouseX < left + width && mouseY >= top && mouseY < top + height;
}

// The models under the mouse are to be found while they're drawn.
void preparePicking() {
    theClient().picks.isEnabled = !theClient().miniMenu.isOpen && isMouseIn(theClient().gameView.x, theClient().gameView.y, theClient().gameView.width, theClient().gameView.height);
    theClient().picks.keys.clear();
    if (!theClient().picks.isEnabled) return;
    const int minX = theClient().rasteriser.screenLowerX, maxX = theClient().rasteriser.screenUpperX, minY = theClient().rasteriser.screenLowerY, maxY = theClient().rasteriser.screenUpperY;
    theClient().picks.x = minX + divide((maxX - minX) * (theClient().interfaceInput.mouseX - theClient().gameView.x), theClient().gameView.width);
    theClient().picks.y = minY + divide((maxY - minY) * (theClient().interfaceInput.mouseY - theClient().gameView.y), theClient().gameView.height);
}

void prepareHd() {
    const int x = theClient().gameView.x, y = theClient().gameView.y, width = theClient().gameView.width, height = theClient().gameView.height;
    theClient().glRaster.setClip(x, y, x + width, y + height);
    float pitchDegrees, yawDegrees;
    theClient().camera.getDegrees(pitchDegrees, yawDegrees);
    theClient().gl.setupPerspectiveView(x, y, width, height, width / 2 + x, height / 2 + y, pitchDegrees, yawDegrees, theClient().gameView.zoom, theClient().gameView.zoom);
    const Camera::Exact& more = theClient().camera.more;
    if (more.x != 0 || more.y != 0 || more.height != 0) glTranslatef((float)-more.x, (float)-more.height, (float)-more.y);
    theClient().rasteriser.screenMargin = theClient().smoothMotion.isOn() ? 6 : 0;
}

void drawHd(const SceneRenderer::Camera& camera) {
    theClient().gl.restoreLighting();
    theClient().gl.setDepthTestEnabled(true);
    theClient().gl.setFogEnabled(true);
    const bool isLogin = theClient().state == Client::TITLE;
    const Player& self = *theClient().players.self;
    const int zoneX = isLogin ? camera.x >> 10 : self.steps[0].x >> 3, zoneY = isLogin ? camera.y >> 10 : self.steps[0].y >> 3;
    const int fogColor = theClient().atmosphere.update(theClient().gameLoop.undrawnCycles, zoneX, zoneY, theClient().preferences.brightness);
    theClient().lights.animate(theClient().cycle, !theClient().preferences.flickeringEffectsOn);
    theClient().gl.clearColorAndDepthBuffers(fogColor);
    const Camera::Exact& more = theClient().camera.more;
    theClient().materials.setCamera(camera.pitch + more.pitch, camera.yaw + more.yaw, camera.x + more.x, camera.y + more.y, camera.height + more.height);
    theClient().gl.animationClock = theClient().cycle;
    theClient().sceneRenderer.draw(camera, self.xFine >> 7, self.yFine >> 7);
    theClient().gameView.isDepthUsed = true;
    theClient().lights.turnOff();
    theClient().materials.setCamera(0, 0, 0, 0, 0);
    // This port's own (off by default): the scene is done, what follows is drawn over it.
    theClient().gl.antiAliasViewport();
}

} // namespace

void GameView::fit(int left, int top, int boxWidth, int boxHeight, bool paintsBars) {
    x = left;
    y = top;
    width = std::max(boxWidth, 1);
    height = std::max(boxHeight, 1);
    if (!theClient().gl.enabled) {
        zoom = 256;
    } else {
        const auto limitZoom = [this](int value) { return value < limits.minZoom ? (int)limits.minZoom : value > limits.maxZoom ? (int)limits.maxZoom : value; };
        const int part = std::min(std::max(height - 334, 0), 100);
        int factor = limitZoom(part * (limits.farZoom - limits.nearZoom) / 100 + limits.nearZoom);
        const int fov = divide(factor * height * 512, width * 334);
        if (fov < limits.minFov) {
            factor = divide(width * 334 * limits.minFov, height * 512);
            if (factor > limits.maxZoom) {
                factor = limits.maxZoom;
                const int bar = (width - divide(height * 512 * factor, limits.minFov * 334)) / 2;
                if (paintsBars) {
                    theClient().glRaster.resetClip();
                    theClient().glRaster.fillRect(x, y, bar, height, 0);
                    theClient().glRaster.fillRect(x + width - bar, y, bar, height, 0);
                }
                x += bar;
                width -= bar * 2;
            }
        } else if (fov > limits.maxFov) {
            factor = divide(width * 334 * limits.maxFov, height * 512);
            if (factor < limits.minZoom) {
                factor = limits.minZoom;
                const int bar = (height - divide(width * 334 * limits.maxFov, factor * 512)) / 2;
                if (paintsBars) {
                    theClient().glRaster.resetClip();
                    theClient().glRaster.fillRect(x, y, width, bar, 0);
                    theClient().glRaster.fillRect(x, y + height - bar, width, bar, 0);
                }
                y += bar;
                height -= bar * 2;
            }
        }
        zoom = factor * height / 334;
    }
    width = (int16_t)width;
    height = (int16_t)height;
}

void GameView::draw(int left, int top, int boxWidth, int boxHeight, bool isWithoutPeople) {
    frame++;
    fit(left, top, boxWidth, boxHeight, true);
    const Camera::View trueView = theClient().camera.view;
    theClient().camera.placeSmoothly(height);
    const Camera::View steadyView = theClient().camera.view;
    const SmoothMotion::Scope smoothly;
    theClient().crowd.begin();
    if (!isWithoutPeople) {
        theClient().crowd.addSelf();
        theClient().crowd.addNpcs(true);
        theClient().crowd.addPlayers();
    }
    theClient().crowd.addNpcs(false);
    if (!isWithoutPeople) theClient().effects.addProjectilesToScene(theClient().gameLoop.undrawnCycles);
    theClient().effects.addSpotsToScene(theClient().gameLoop.undrawnCycles);
    theClient().camera.shake();
    theClient().roofs.update();
    if (theClient().gl.enabled) {
        prepareHd();
    } else {
        theClient().raster.setClip(x, y, x + width, y + height);
        theClient().rasteriser.prepare();
        theClient().rasteriser.screenMargin = 0;
    }
    preparePicking();
    const SceneRenderer::Camera camera = {theClient().camera.view.x, theClient().camera.view.y, theClient().camera.view.height, theClient().camera.view.pitch, theClient().camera.view.yaw};
    if (theClient().gl.enabled) {
        drawHd(camera);
    } else {
        theClient().raster.fillRect(x, y, width, height, 0);
        theClient().sceneRenderer.draw(camera, theClient().players.self->xFine >> 7, theClient().players.self->yFine >> 7);
    }
    theClient().scene.removeMoving();
    Overheads::draw();
    theClient().rasteriser.textures->scroll(theClient().gameLoop.undrawnCycles);
    theClient().cross.draw();
    theClient().user.setTutorialIsland();
    theClient().camera.view = steadyView;
    const struct Restore {
        const Camera::View& to;
        ~Restore() {
            if (theClient().camera.mode != Camera::FOLLOW) theClient().camera.view = to;
        }
    } restore = {trueView};
    if (isLoading && theClient().archives.netQueue->getUrgentRequestCount() == 0) isLoading = false;
    if (isLoading) {
        Raster::fillRect(x, y, width, height, 0);
        theClient().fonts.drawTextOnScreen(false, LocalizedText::of(Phrase::LOADING));
    } else if (isWithoutPeople) {
        return;
    } else if (theClient().padControls.playing()) {  // not in the original
        theClient().padTargets.scene(x, y, width, height);
    } else if (!theClient().miniMenu.isOpen && isMouseIn(x, y, width, height)) {
        MenuEntries::addScene(x, y, width, height, theClient().interfaceInput.mouseX, theClient().interfaceInput.mouseY);
    }
}

GameView::Spot GameView::project(int xFine, int yFine, int above) {
    const Spot nowhere = {-1, -1, false};
    if (xFine < 128 || yFine < 128 || xFine > 13056 || yFine > 13056) return nowhere;
    const int dx = xFine - theClient().camera.view.x, dy = yFine - theClient().camera.view.y;
    const int dz = theClient().scene.getTileHeight(theClient().user.plane, xFine, yFine) - above - theClient().camera.view.height;
    if (theClient().smoothMotion.isOn() && theClient().gl.enabled) {
        // As exact as what is under it, or it would shake against that
        const Camera::Exact& more = theClient().camera.more;
        const double toRadians = 3.141592653589793 / 1024, pitch = (theClient().camera.view.pitch + more.pitch) * toRadians, yaw = (theClient().camera.view.yaw + more.yaw) * toRadians;
        const double x = dx - more.x, y = dy - more.y, z = dz - more.height;
        const double right = x * std::cos(yaw) + y * std::sin(yaw), ahead = y * std::cos(yaw) - x * std::sin(yaw);
        const double down = z * std::cos(pitch) - ahead * std::sin(pitch), depth = ahead * std::cos(pitch) + z * std::sin(pitch);
        if (depth < 50) return nowhere;
        return {(int)std::floor(zoom * 2 * right / depth + 0.5) + (width >> 1), (int)std::floor(zoom * 2 * down / depth + 0.5) + (height >> 1), true};
    }
    const int sinPitch = MathUtils::sin.at(theClient().camera.view.pitch), cosPitch = MathUtils::cos.at(theClient().camera.view.pitch);
    const int sinYaw = MathUtils::sin.at(theClient().camera.view.yaw), cosYaw = MathUtils::cos.at(theClient().camera.view.yaw);
    const int right = (dx * cosYaw + dy * sinYaw) >> 16, ahead = (dy * cosYaw - dx * sinYaw) >> 16;
    const int down = (dz * cosPitch - ahead * sinPitch) >> 16, depth = (ahead * cosPitch + dz * sinPitch) >> 16;
    if (depth < 50) return nowhere;
    const int scale = (zoom * 512) >> 8;
    return {divide(scale * right, depth) + (width >> 1), divide(scale * down, depth) + (height >> 1), true};
}

} // namespace rt4
