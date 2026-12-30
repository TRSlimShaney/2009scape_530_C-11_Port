#include "ui/GraphicsSettings.h"

#include "client/Client.h"
#include "config/LocTypeList.h"
#include "config/ObjTypeList.h"
#include "config/Preferences.h"
#include "graphics/Atmosphere.h"
#include "graphics/GlRenderer.h"
#include "graphics/Materials.h"
#include "graphics/Model.h"
#include "graphics/Rasteriser.h"
#include "graphics/Sprite.h"
#include "graphics/Textures.h"
#include "ui/DisplayMode.h"
#include "world/Roofs.h"

namespace rt4 {

namespace {

// The map is made anew, for what it's made with has changed.
void remakeScene(Client& client) {
    if (client.state == Client::TITLE && client.gl.enabled) client.setState(Client::LOADING_TITLE_MAP);
    if (client.state == Client::PLAYING) client.setState(Client::LOADING_MAP);
}

} // namespace

void GraphicsSettings::save(Client& client) {
    client.preferences.write();
    client.preferences.sentToServer = false;
}

void GraphicsSettings::setBrightness(Client& client, int brightness) {
    client.preferences.brightness = brightness;
    if (!client.gl.enabled || !client.preferences.highDetailLighting) client.displayMode.useBrightness();
    if (client.gl.enabled) {
        client.atmosphere.finishFade();
        if (!client.preferences.highDetailLighting) remakeScene(client);
    }
    client.objTypes.objectSpriteCache.clear();
    save(client);
}

void GraphicsSettings::setAllLevelsVisible(Client& client, bool visible) {
    client.preferences.setAllVisibleLevels(visible);
    client.locTypes.clear();
    remakeScene(client);
    client.roofs.reset();
    save(client);
}

void GraphicsSettings::setRemoveRoofsSelectively(Client& client, bool selectively) {
    client.preferences.removeRoofsSelectively = selectively;
    client.roofs.reset();
    save(client);
}

void GraphicsSettings::setGroundDecorations(Client& client, bool shown) {
    client.preferences.showGroundDecorations = shown;
    remakeScene(client);
    save(client);
}

void GraphicsSettings::setHighDetailTextures(Client& client, bool high) {
    client.preferences.highDetailTextures = high;
    client.rasteriser.textures->setLowDetail(!high);
    save(client);
}

void GraphicsSettings::setSceneryShadows(Client& client, int type) {
    client.preferences.sceneryShadowsType = type;
    save(client);
}

void GraphicsSettings::setHighDetailLighting(Client& client, bool high) {
    if (client.gl.enabled) client.materials.clear();
    client.preferences.highDetailLighting = high;
    client.displayMode.useBrightness();
    remakeScene(client);
    save(client);
}

void GraphicsSettings::setHighWaterDetail(Client& client, bool high) {
    client.preferences.highWaterDetail = high;
    if (client.gl.enabled) remakeScene(client);
    save(client);
}

void GraphicsSettings::setFog(Client& client, bool on) {
    client.preferences.fogEnabled = on;
    if (client.gl.enabled) client.atmosphere.finishFade();
    save(client);
}

} // namespace rt4
