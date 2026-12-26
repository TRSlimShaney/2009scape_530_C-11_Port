#include "ui/GameView.h"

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
#include "world/SceneRenderer.h"

namespace rt4 {

GameView::Limits GameView::limits = {256, 205, 1, 32767, 1, 32767, 256, 320};
int GameView::x = 0, GameView::y = 0, GameView::width = 0, GameView::height = 0;
int GameView::zoom = 0;
int GameView::frame = 0;
bool GameView::isLoading = true;
bool GameView::isDepthUsed = false;

namespace {

bool isMouseIn(int left, int top, int width, int height) {
    const int mouseX = InterfaceInput::mouseX, mouseY = InterfaceInput::mouseY;
    return mouseX >= left && mouseX < left + width && mouseY >= top && mouseY < top + height;
}

// The models under the mouse are to be found while they're drawn.
void preparePicking() {
    Model::pickEnabled = !MiniMenu::isOpen && isMouseIn(GameView::x, GameView::y, GameView::width, GameView::height);
    Model::picked.clear();
    if (!Model::pickEnabled) return;
    const int minX = Rasteriser::screenLowerX, maxX = Rasteriser::screenUpperX, minY = Rasteriser::screenLowerY, maxY = Rasteriser::screenUpperY;
    Model::pickX = minX + divide((maxX - minX) * (InterfaceInput::mouseX - GameView::x), GameView::width);
    Model::pickY = minY + divide((maxY - minY) * (InterfaceInput::mouseY - GameView::y), GameView::height);
}

void prepareHd() {
    const int x = GameView::x, y = GameView::y, width = GameView::width, height = GameView::height;
    GlRaster::setClip(x, y, x + width, y + height);
    float pitchDegrees, yawDegrees;
    Camera::getDegrees(pitchDegrees, yawDegrees);
    GlRenderer::setupPerspectiveView(x, y, width, height, width / 2 + x, height / 2 + y, pitchDegrees, yawDegrees, GameView::zoom, GameView::zoom);
}

void drawHd(const SceneRenderer::Camera& camera) {
    GlRenderer::restoreLighting();
    GlRenderer::setDepthTestEnabled(true);
    GlRenderer::setFogEnabled(true);
    const bool isLogin = Client::state == Client::TITLE;
    const Player& self = *PlayerList::self;
    const int zoneX = isLogin ? camera.x >> 10 : self.steps[0].x >> 3, zoneY = isLogin ? camera.y >> 10 : self.steps[0].y >> 3;
    const int fogColor = Atmosphere::update(GameLoop::undrawnCycles, zoneX, zoneY, Preferences::brightness);
    Lights::animate(Client::cycle, !Preferences::flickeringEffectsOn);
    GlRenderer::clearColorAndDepthBuffers(fogColor);
    Materials::setCamera(camera.pitch, camera.yaw, camera.x, camera.y, camera.height);
    GlRenderer::animationClock = Client::cycle;
    SceneRenderer::draw(camera, self.xFine >> 7, self.yFine >> 7);
    GameView::isDepthUsed = true;
    Lights::turnOff();
    Materials::setCamera(0, 0, 0, 0, 0);
    // This port's own (off by default): the scene is done, what follows is drawn over it.
    GlRenderer::antiAliasViewport();
}

} // namespace

void GameView::fit(int left, int top, int boxWidth, int boxHeight, bool paintsBars) {
    x = left;
    y = top;
    width = std::max(boxWidth, 1);
    height = std::max(boxHeight, 1);
    if (!GlRenderer::enabled) {
        zoom = 256;
    } else {
        const auto limitZoom = [](int value) { return value < limits.minZoom ? (int)limits.minZoom : value > limits.maxZoom ? (int)limits.maxZoom : value; };
        const int part = std::min(std::max(height - 334, 0), 100);
        int factor = limitZoom(part * (limits.farZoom - limits.nearZoom) / 100 + limits.nearZoom);
        const int fov = divide(factor * height * 512, width * 334);
        if (fov < limits.minFov) {
            factor = divide(width * 334 * limits.minFov, height * 512);
            if (factor > limits.maxZoom) {
                factor = limits.maxZoom;
                const int bar = (width - divide(height * 512 * factor, limits.minFov * 334)) / 2;
                if (paintsBars) {
                    GlRaster::resetClip();
                    GlRaster::fillRect(x, y, bar, height, 0);
                    GlRaster::fillRect(x + width - bar, y, bar, height, 0);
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
                    GlRaster::resetClip();
                    GlRaster::fillRect(x, y, width, bar, 0);
                    GlRaster::fillRect(x, y + height - bar, width, bar, 0);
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
    Crowd::begin();
    if (!isWithoutPeople) {
        Crowd::addSelf();
        Crowd::addNpcs(true);
        Crowd::addPlayers();
    }
    Crowd::addNpcs(false);
    if (!isWithoutPeople) Effects::addProjectilesToScene(GameLoop::undrawnCycles);
    Effects::addSpotsToScene(GameLoop::undrawnCycles);
    fit(left, top, boxWidth, boxHeight, true);
    Camera::placeBehindPlayer(height);
    const Camera::View steadyView = Camera::view;
    Camera::shake();
    Roofs::update();
    if (GlRenderer::enabled) {
        prepareHd();
    } else {
        SoftwareRaster::setClip(x, y, x + width, y + height);
        Rasteriser::prepare();
    }
    preparePicking();
    const SceneRenderer::Camera camera = {Camera::view.x, Camera::view.y, Camera::view.height, Camera::view.pitch, Camera::view.yaw};
    if (GlRenderer::enabled) {
        drawHd(camera);
    } else {
        SoftwareRaster::fillRect(x, y, width, height, 0);
        SceneRenderer::draw(camera, PlayerList::self->xFine >> 7, PlayerList::self->yFine >> 7);
    }
    SceneGraph::removeMoving();
    Overheads::draw();
    Rasteriser::textures->scroll(GameLoop::undrawnCycles);
    Cross::draw();
    Player::setTutorialIsland();
    Camera::view = steadyView;
    if (isLoading && Archives::netQueue->getUrgentRequestCount() == 0) isLoading = false;
    if (isLoading) {
        Raster::fillRect(x, y, width, height, 0);
        Fonts::drawTextOnScreen(false, LocalizedText::LOADING);
    } else if (isWithoutPeople) {
        return;
    } else if (PadControls::playing()) {  // not in the original
        PadTargets::scene(x, y, width, height);
    } else if (!MiniMenu::isOpen && isMouseIn(x, y, width, height)) {
        MenuEntries::addScene(x, y, width, height, InterfaceInput::mouseX, InterfaceInput::mouseY);
    }
}

GameView::Spot GameView::project(int xFine, int yFine, int above) {
    const Spot nowhere = {-1, -1, false};
    if (xFine < 128 || yFine < 128 || xFine > 13056 || yFine > 13056) return nowhere;
    const int dx = xFine - Camera::view.x, dy = yFine - Camera::view.y;
    const int dz = SceneGraph::getTileHeight(Player::plane, xFine, yFine) - above - Camera::view.height;
    const int sinPitch = MathUtils::sin[Camera::view.pitch], cosPitch = MathUtils::cos[Camera::view.pitch];
    const int sinYaw = MathUtils::sin[Camera::view.yaw], cosYaw = MathUtils::cos[Camera::view.yaw];
    const int right = (dx * cosYaw + dy * sinYaw) >> 16, ahead = (dy * cosYaw - dx * sinYaw) >> 16;
    const int down = (dz * cosPitch - ahead * sinPitch) >> 16, depth = (ahead * cosPitch + dz * sinPitch) >> 16;
    if (depth < 50) return nowhere;
    const int scale = (zoom * 512) >> 8;
    return {divide(scale * right, depth) + (width >> 1), divide(scale * down, depth) + (height >> 1), true};
}

} // namespace rt4
