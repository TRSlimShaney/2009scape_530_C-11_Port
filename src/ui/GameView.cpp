#include "ui/GameView.h"

#include "graphics/ChipPainter.h"

#include "ui/DisplayMode.h"

#include <cmath>
#include <algorithm>

#include "cache/Js5NetQueue.h"
#include "client/Archives.h"
#include "client/GameLoop.h"
#include "client/Client.h"
#include "config/ConsoleProfile.h"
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
#include "ui/NativeLayout.h"
#include "ui/Overheads.h"
#include "ui/InterfaceInput.h"
#include "world/Camera.h"
#include "world/Crowd.h"
#include "world/Effects.h"
#include "world/Lights.h"
#include "world/Player.h"
#include "world/PlayerList.h"
#include "world/PlayerSight.h"
#include "world/Roofs.h"
#include "world/SceneGraph.h"
#include "world/SmoothMotion.h"
#include "world/SceneRenderer.h"
#include "world/User.h"
#include "graphics/ModelPicks.h"

namespace rt4 {


namespace {

bool isMouseIn(Client& client, int left, int top, int width, int height) {
    const int mouseX = client.interfaceInput.mouseX, mouseY = client.interfaceInput.mouseY;
    return mouseX >= left && mouseX < left + width && mouseY >= top && mouseY < top + height;
}

// The models under the mouse are to be found while they're drawn.
void preparePicking(Client& client) {
    client.picks.isEnabled = !client.miniMenu.isOpen && isMouseIn(client, client.gameView.x, client.gameView.y, client.gameView.width, client.gameView.height);
    client.picks.keys.clear();
    if (!client.picks.isEnabled) return;
    const int minX = client.rasteriser.screenLowerX, maxX = client.rasteriser.screenUpperX, minY = client.rasteriser.screenLowerY, maxY = client.rasteriser.screenUpperY;
    client.picks.x = minX + divide((maxX - minX) * (client.interfaceInput.mouseX - client.gameView.x), client.gameView.width);
    client.picks.y = minY + divide((maxY - minY) * (client.interfaceInput.mouseY - client.gameView.y), client.gameView.height);
}

void prepareHd(Client& client) {
    const int x = client.gameView.x, y = client.gameView.y, width = client.gameView.width, height = client.gameView.height;
    client.glRaster.setClip(x, y, x + width, y + height);
    float pitchDegrees, yawDegrees;
    client.camera.getDegrees(pitchDegrees, yawDegrees);
    client.gl.setupPerspectiveView(x, y, width, height, width / 2 + x, height / 2 + y, pitchDegrees, yawDegrees, client.gameView.zoom, client.gameView.zoom, client.preferences.viewDistance());
    const Camera::Exact& more = client.camera.more;
    if (more.x != 0 || more.y != 0 || more.height != 0) glTranslatef((float)-more.x, (float)-more.height, (float)-more.y);
    client.rasteriser.screenMargin = client.smoothMotion.isOn() ? 6 : 0;
}

void drawHd(Client& client, const SceneRenderer::Camera& camera) {
    client.gl.restoreLighting();
    client.gl.setDepthTestEnabled(true);
    client.gl.setFogEnabled(client.preferences.distanceFog);
    const bool isLogin = client.state == Client::TITLE;
    const Player& self = *client.players.self;
    const int zoneX = isLogin ? camera.x >> 10 : self.steps[0].x >> 3, zoneY = isLogin ? camera.y >> 10 : self.steps[0].y >> 3;
    const int fogColor = client.atmosphere.update(client.gameLoop.undrawnCycles, zoneX, zoneY, client.preferences.brightness);
    client.lights.animate(client.cycle, !client.preferences.flickeringEffectsOn);
    client.gl.clearColorAndDepthBuffers(fogColor);
    const Camera::Exact& more = client.camera.more;
    client.materials.setCamera(camera.pitch + more.pitch, camera.yaw + more.yaw, camera.x + more.x, camera.y + more.y, camera.height + more.height);
    client.gl.animationClock = client.cycle;
    client.sceneRenderer.draw(camera, self.xFine >> 7, self.yFine >> 7);
    client.playerSight.finish();
    client.gameView.isDepthUsed = true;
    client.lights.turnOff();
    client.materials.setCamera(0, 0, 0, 0, 0);
    // This port's own (off by default): the scene is done, what follows is drawn over it.
    client.gl.antiAliasViewport();
}

// Not in the original: how much of the picture the tabs and buttons cover, below the scene
int coveredBelow(Client& client) { return ConsoleProfile::isNative() && client.state != Client::TITLE ? +NativeLayout::COVERED : 0; }

// Not in the original: on a television the picture's pixels may be wider than they are high.
int across(int length) { return !ConsoleProfile::isNative() ? length : ConsoleProfile::isWide() ? length * 9 * ConsoleProfile::SD_OUTPUT_WIDTH / (16 * ConsoleProfile::SD_OUTPUT_HEIGHT) : length * 3 * ConsoleProfile::SD_OUTPUT_WIDTH / (4 * ConsoleProfile::SD_OUTPUT_HEIGHT); }

} // namespace

void GameView::fit(int left, int top, int boxWidth, int boxHeight, bool paintsBars) {
    x = left;
    y = top;
    width = std::max(boxWidth, 1);
    height = std::max(boxHeight, 1);
    if (!client_.displayMode.hasHdView()) {
        zoom = 256;
    } else {
        const int height = this->height + coveredBelow(client_);  // not in the original: things are as large as without what covers it
        const int seen = width * 256 / across(256);  // how wide it looks
        const auto limitZoom = [this](int value) { return value < limits.minZoom ? (int)limits.minZoom : value > limits.maxZoom ? (int)limits.maxZoom : value; };
        const int part = std::min(std::max(height - 334, 0), 100);
        int factor = limitZoom(part * (limits.farZoom - limits.nearZoom) / 100 + limits.nearZoom);
        const int fov = divide(factor * height * 512, seen * 334);
        if (fov < limits.minFov) {
            factor = divide(seen * 334 * limits.minFov, height * 512);
            if (factor > limits.maxZoom) {
                factor = limits.maxZoom;
                const int bar = (width - across(divide(height * 512 * factor, limits.minFov * 334))) / 2;
                if (paintsBars && client_.gl.enabled) {
                    client_.glRaster.resetClip();
                    client_.glRaster.fillRect(x, y, bar, height, 0);
                    client_.glRaster.fillRect(x + width - bar, y, bar, height, 0);
                }
                x += bar;
                width -= bar * 2;
            }
        } else if (fov > limits.maxFov) {
            factor = divide(seen * 334 * limits.maxFov, height * 512);
            if (factor < limits.minZoom) {
                factor = limits.minZoom;
                const int bar = (height - divide(seen * 334 * limits.maxFov, factor * 512)) / 2;
                if (paintsBars && client_.gl.enabled) {
                    client_.glRaster.resetClip();
                    client_.glRaster.fillRect(x, y, width, bar, 0);
                    client_.glRaster.fillRect(x, y + height - bar, width, bar, 0);
                }
                y += bar;
                this->height -= bar * 2;
            }
        }
        zoom = factor * height / 334;
    }
    if (ConsoleProfile::isNative()) {  // not in the original: a television doesn't show its picture's edges
        x += NativeLayout::SCENE_EDGE;
        width = std::max(width - 2 * NativeLayout::SCENE_EDGE, 1);
        y += NativeLayout::SCENE_EDGE;
        height = std::max(height - (coveredBelow(client_) != 0 ? 1 : 2) * NativeLayout::SCENE_EDGE, 1);
    }
    width = (int16_t)width;
    height = (int16_t)height;
}

void GameView::draw(int left, int top, int boxWidth, int boxHeight, bool isWithoutPeople) {
    frame++;
    fit(left, top, boxWidth, boxHeight, true);
    const Camera::View trueView = client_.camera.view;
    client_.camera.placeSmoothly(height);
    const Camera::View steadyView = client_.camera.view;
    const SmoothMotion::Scope smoothly(client_);
    client_.crowd.begin();
    if (!isWithoutPeople) {
        client_.crowd.addSelf();
        client_.crowd.addNpcs(true);
        client_.crowd.addPlayers();
    }
    client_.crowd.addNpcs(false);
    if (!isWithoutPeople) client_.effects.addProjectilesToScene(client_.gameLoop.undrawnCycles);
    client_.effects.addSpotsToScene(client_.gameLoop.undrawnCycles);
    client_.camera.shake();
    client_.roofs.update();
    if (client_.gl.enabled) {
        prepareHd(client_);
    } else {
        client_.raster.setClip(x, y, x + width, y + height);
        client_.rasteriser.prepare();
        client_.rasteriser.screenMargin = 0;
        client_.rasteriser.zoom = zoom;
        client_.rasteriser.zoomAcross = across(zoom);
    }
    preparePicking(client_);
    const SceneRenderer::Camera camera = {client_.camera.view.x, client_.camera.view.y, client_.camera.view.height, client_.camera.view.pitch, client_.camera.view.yaw};
    if (client_.gl.enabled) {
        drawHd(client_, camera);
    } else {
        ChipPainter* const chip = client_.raster.chip();
        client_.raster.paintWith(nullptr);
        if (chip == nullptr || !client_.rasteriser.leavesOut) client_.raster.fillRect(x, y, width, height, 0);
        client_.sceneRenderer.draw(camera, client_.players.self->xFine >> 7, client_.players.self->yFine >> 7);
        client_.playerSight.finish();
        client_.raster.paintWith(chip);
        if (chip != nullptr) chip->drawScene(x, y, width, height);  // not in the original
        if (ConsoleProfile::isNative()) {  // what shows between the buttons and beside them
            const int covered = coveredBelow(client_), right = left + boxWidth, lower = y + height + (covered != 0 ? covered - NativeLayout::SCENE_EDGE : 0), end = lower + NativeLayout::SCENE_EDGE;
            client_.raster.setClip(left, top, right, end);
            client_.raster.fillRect(left, top, boxWidth, y - top, 0);
            client_.raster.fillRect(left, y, x - left, lower - y, 0);
            client_.raster.fillRect(x + width, y, right - x - width, lower - y, 0);
            client_.raster.fillRect(left, lower, boxWidth, end - lower, 0);
            client_.raster.setClip(x, y + height, x + width, lower);
            if (covered != 0) NativeLayout::drawBackground(client_, x, y + height, width);
            client_.raster.setClip(x, y, x + width, y + height);
        }
        client_.rasteriser.zoom = client_.rasteriser.zoomAcross = 256;  // of the models in interfaces
    }
    client_.scene.removeMoving();
    Overheads::draw(client_);
    client_.rasteriser.textures->scroll(client_.gameLoop.undrawnCycles);
    client_.cross.draw();
    client_.user.setTutorialIsland();
    client_.camera.view = steadyView;
    const struct Restore {
        Camera& camera;
        const Camera::View& to;
        ~Restore() {
            if (camera.mode != Camera::FOLLOW) camera.view = to;
        }
    } restore = {client_.camera, trueView};
    // Not in the original: what no server sends isn't waited for
    if (isLoading && (client_.archives.netQueue->getUrgentRequestCount() == 0 || client_.archives.isWithoutServer())) isLoading = false;
    if (isLoading) {
        Raster::fillRect(client_, x, y, width, height, 0);
        client_.fonts.drawTextOnScreen(false, LocalizedText::of(Phrase::LOADING));
    } else if (isWithoutPeople) {
        return;
    } else if (client_.padControls.playing()) {  // not in the original
        client_.padTargets.scene(x, y, width, height);
    } else if (!client_.miniMenu.isOpen && isMouseIn(client_, x, y, width, height)) {
        MenuEntries::addScene(client_, x, y, width, height, client_.interfaceInput.mouseX, client_.interfaceInput.mouseY);
    }
}

GameView::Spot GameView::project(int xFine, int yFine, int above) {
    const Spot nowhere = {-1, -1, false};
    if (xFine < 128 || yFine < 128 || xFine > 13056 || yFine > 13056) return nowhere;
    const int dx = xFine - client_.camera.view.x, dy = yFine - client_.camera.view.y;
    const int dz = client_.scene.getTileHeight(client_.user.plane, xFine, yFine) - above - client_.camera.view.height;
    if (client_.smoothMotion.isOn() && client_.gl.enabled) {
        // As exact as what is under it, or it would shake against that
        const Camera::Exact& more = client_.camera.more;
        const double toRadians = 3.141592653589793 / 1024, pitch = (client_.camera.view.pitch + more.pitch) * toRadians, yaw = (client_.camera.view.yaw + more.yaw) * toRadians;
        const double x = dx - more.x, y = dy - more.y, z = dz - more.height;
        const double right = x * std::cos(yaw) + y * std::sin(yaw), ahead = y * std::cos(yaw) - x * std::sin(yaw);
        const double down = z * std::cos(pitch) - ahead * std::sin(pitch), depth = ahead * std::cos(pitch) + z * std::sin(pitch);
        if (depth < 50) return nowhere;
        return {(int)std::floor(zoom * 2 * right / depth + 0.5) + (width >> 1), (int)std::floor(zoom * 2 * down / depth + 0.5) + (height >> 1), true};
    }
    const int sinPitch = MathUtils::sin.at(client_.camera.view.pitch), cosPitch = MathUtils::cos.at(client_.camera.view.pitch);
    const int sinYaw = MathUtils::sin.at(client_.camera.view.yaw), cosYaw = MathUtils::cos.at(client_.camera.view.yaw);
    const int right = (dx * cosYaw + dy * sinYaw) >> 16, ahead = (dy * cosYaw - dx * sinYaw) >> 16;
    const int down = (dz * cosPitch - ahead * sinPitch) >> 16, depth = (ahead * cosPitch + dz * sinPitch) >> 16;
    if (depth < 50) return nowhere;
    const int scale = (zoom * 512) >> 8;
    return {divide(((across(zoom) * 512) >> 8) * right, depth) + (width >> 1), divide(scale * down, depth) + (height >> 1), true};
}

} // namespace rt4
