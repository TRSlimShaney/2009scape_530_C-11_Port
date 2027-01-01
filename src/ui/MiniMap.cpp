#include "ui/MiniMap.h"

#include <algorithm>
#include <cmath>
#include <cstdint>

#include "client/Client.h"
#include "config/LocType.h"
#include "config/LocTypeList.h"
#include "config/NpcType.h"
#include "config/ServerActiveProperties.h"
#include "core/Arithmetic.h"
#include "core/LocalizedText.h"
#include "core/MathUtils.h"
#include "core/Object.h"
#include "core/Random.h"
#include "graphics/Font.h"
#include "graphics/Fonts.h"
#include "graphics/GlFont.h"
#include "graphics/GlRaster.h"
#include "graphics/GlRenderer.h"
#include "graphics/GlSprite.h"
#include "graphics/Raster.h"
#include "graphics/SoftwareRaster.h"
#include "graphics/SoftwareSprite.h"
#include "graphics/Sprites.h"
#include "ui/ClanChat.h"
#include "ui/Component.h"
#include "ui/FriendsList.h"
#include "ui/InterfaceList.h"
#include "ui/MenuActions.h"
#include "ui/MiniMapPicture.h"
#include "ui/MiniMenu.h"
#include "ui/Selection.h"
#include "world/Camera.h"
#include "world/GroundItems.h"
#include "world/MapLoader.h"
#include "world/Npc.h"
#include "world/NpcList.h"
#include "world/Player.h"
#include "world/PlayerList.h"
#include "world/User.h"

namespace rt4 {


namespace {

bool hidesMap(Client& client) { return client.miniMap.state == 2 || client.miniMap.state == 5; }
bool hidesCompass(Client& client) { return client.miniMap.state >= 3; }
bool canBeClicked(Client& client) { return client.miniMap.state == 0 || client.miniMap.state == 3; }

int mapAngle(Client& client) { return (truncToInt(client.camera.yaw) + client.miniMap.extraAngle) & 0x7FF; }

// On the map from the user, in quarters of a tile
struct Offset { int east, north; };

Offset offsetTo(Client& client, const PathingEntity& one) {
    const Player& self = *client.players.self;
    return Offset{one.xFine / 32 - self.xFine / 32, one.yFine / 32 - self.yFine / 32};
}

Offset offsetToTile(Client& client, int x, int y) {  // of the loaded map
    const Player& self = *client.players.self;
    return Offset{x * 4 + 2 - self.xFine / 32, y * 4 + 2 - self.yFine / 32};
}

// The minimap as it is turned now, on the screen
class Dial {
    Client& client_;

public:
    Dial(Client& client, const Component& component, int x, int y)
        : client_(client), component_(component), middleX_(x + component.width / 2), middleY_(y + component.height / 2), sin_(divide(MathUtils::sin.at(mapAngle(client_)) * 256, client_.miniMap.extraZoom + 256)),
          cos_(divide(MathUtils::cos.at(mapAngle(client_)) * 256, client_.miniMap.extraZoom + 256)) {}

    void drawIcon(const Ref<Sprite>& icon, const Offset& at) const {
        if (icon == nullptr) return;
        const int radius = std::max(component_.width / 2, component_.height / 2) + 10;
        if (Wrapping(at.east) * at.east + Wrapping(at.north) * at.north > radius * radius) return;
        const Offset turned = turn(at);
        const int x = middleX_ + turned.east - icon->innerWidth / 2, y = middleY_ - turned.north - icon->innerHeight / 2;
        if (client_.gl.enabled) castRef<GlSprite>(icon)->renderClipped(client_, x, y, castRef<GlSprite>(component_.getSprite(client_, false)));
        else castRef<SoftwareSprite>(icon)->drawClipped(client_, x, y, component_.clickMask->starts, component_.clickMask->widths);
    }

    void drawLabel(const MapLabel& label) const {
        const Offset at = turn(offsetToTile(client_, label.x - client_.camera.originX, label.y - client_.camera.originY));
        Font& font = label.size() == 1 ? *client_.fonts.p12Full : label.size() == 2 ? *client_.fonts.b12Full : *client_.fonts.p11Full;
        const int width = font.getMaxLineWidth(label.name, 100), left = at.east - width / 2;
        if (std::abs(left) > component_.width || std::abs(at.north) > component_.height) return;
        if (client_.gl.enabled) GlFont::setLineMask(client_, castRef<GlSprite>(component_.getSprite(client_, false)));
        else client_.raster.setLineMasks(component_.clickMask->starts, component_.clickMask->widths);
        font.renderParagraph(client_, label.name, middleX_ + left, middleY_ - at.north, width, 50, label.color == -1 ? 0xFFFFFF : label.color, 0, 1, 0, 0);
        if (client_.gl.enabled) GlFont::clearLineMask(client_);
        else client_.raster.clearLineMasks();
    }

    // At the edge if the place is further away
    void drawArrow(int sprite, const Offset& at) const {
        const int distance = Wrapping(at.east) * at.east + Wrapping(at.north) * at.north;
        if (distance > 600 * 600) return;
        const int radius = std::min(component_.width / 2, component_.height / 2);
        if (distance <= radius * radius) {
            drawIcon(client_.sprites.mapmarkhints.at(sprite), at);
            return;
        }
        const Offset turned = turn(at);
        const double angle = std::atan2((double)turned.east, (double)turned.north);
        const int x = middleX_ + truncToInt(std::sin(angle) * (double)(radius - 10)), y = middleY_ - truncToInt(std::cos(angle) * (double)(radius - 10));
        const Ref<Sprite>& edge = client_.sprites.hintMapEdge.at(sprite);
        if (client_.gl.enabled) castRef<GlSprite>(edge)->renderRotatedFixed(client_, x * 16, y * 16, truncToInt(angle * 10430.378));
        else castRef<SoftwareSprite>(edge)->drawRotatedFixed(client_, x - 10, y - 10, angle);
    }

private:
    const Component& component_;
    const int middleX_, middleY_;
    const int sin_, cos_;  // * 65536

    Offset turn(const Offset& at) const { return Offset{(Wrapping(at.north) * sin_ + Wrapping(at.east) * cos_) >> 16, (Wrapping(at.north) * cos_ - Wrapping(at.east) * sin_) >> 16}; }
};

void drawEmpty(Client& client, const Component& component, int x, int y) {
    if (!client.gl.enabled) {
        client.raster.clearMasked(x, y, component.clickMask->starts, component.clickMask->widths);
        return;
    }
    const Ref<Sprite> background = component.getSprite(client, false);
    if (background != nullptr) background->render(client, x, y);
}

void drawPlaces(Client& client, const Dial& dial) {
    for (const MiniMapPicture::Icon& icon : client.miniMapPicture.icons) {
        Ref<LocType> type = client.locTypes.get(icon.loc);
        if (type->variants) {
            type = type->getVariant(client);
            if (type == nullptr || type->mapfunction == -1) continue;
        }
        dial.drawIcon(client.sprites.mapfuncs.at(type->mapfunction), offsetToTile(client, icon.x, icon.y));
    }
}

enum Dot { ITEM_DOT, NPC_DOT, PLAYER_DOT, FRIEND_DOT, TEAM_DOT, CLAN_DOT };

Dot dotOf(Client& client, const Player& player) {
    const int64_t name = player.username.toBase37();
    const FriendsList::Friend* const asFriend = client.friendsList.find(name);
    if (asFriend != nullptr && asFriend->world != 0) return FRIEND_DOT;
    if (client.clanChat.find(name) != nullptr) return CLAN_DOT;
    return player.team != 0 && player.team == client.players.self->team ? TEAM_DOT : PLAYER_DOT;
}

void drawDots(Client& client, const Dial& dial) {
    for (int x = 0; x < 104; x++) {
        for (int y = 0; y < 104; y++) if (!client.groundItems.at(client.user.plane, x, y).empty()) dial.drawIcon(client.sprites.mapdots.at(ITEM_DOT), offsetToTile(client, x, y));
    }
    for (int i = 0; i < client.npcs.size; i++) {
        const Ref<Npc>& npc = client.npcs.npcs.at(client.npcs.ids[i]);
        if (npc == nullptr || !npc->isVisible()) continue;
        Ref<NpcType> type = npc->type;
        if (type != nullptr && type->variants) type = type->getVariant(client);
        if (type == nullptr || !type->minimapdisplay || !type->interactive) continue;
        const int icon = type->minimapmarkerobjectentry;
        dial.drawIcon(icon == -1 ? client.sprites.mapdots.at(NPC_DOT) : client.sprites.mapfuncs.at(icon), offsetTo(client, *npc));
    }
    for (int i = 0; i < client.players.size; i++) {
        const Ref<Player>& player = client.players.players.at(client.players.ids[i]);
        if (player != nullptr && player->isVisible()) dial.drawIcon(client.sprites.mapdots.at(dotOf(client, *player)), offsetTo(client, *player));
    }
}

void drawArrows(Client& client, const Dial& dial) {
    if (client.cycle % 20 >= 10) return;
    for (const HintArrow& arrow : client.miniMap.arrows) {
        const PathingEntity* target = nullptr;
        if (arrow.kind == HintArrow::NPC && arrow.target >= 0 && arrow.target < client.npcs.npcs.length()) target = client.npcs.npcs.at(arrow.target).get();
        if (arrow.kind == HintArrow::PLAYER && arrow.target >= 0 && arrow.target < client.players.players.length()) target = client.players.players.at(arrow.target).get();
        if (target != nullptr) dial.drawArrow(arrow.sprite, offsetTo(client, *target));
        else if (arrow.kind == HintArrow::TILE) dial.drawArrow(arrow.sprite, offsetToTile(client, arrow.x - client.camera.originX, arrow.y - client.camera.originY));
    }
}

} // namespace

void MiniMap::reset() {
    client_.miniMapPicture.forget();
    state = 0;
    flagX = flagY = 0;
    extraZoom = truncToInt(randomDouble() * 30.0) - 20;
    extraAngle = truncToInt(randomDouble() * 120.0) - 60;
}

void MiniMap::drift() {
    if (++driftCycles_ > 500) {
        driftCycles_ = 0;
        const int which = (int)(randomDouble() * 8.0);
        if (which & 1) extraAngle += turn_;
        if (which & 2) extraZoom += grow_;
    }
    if (extraAngle < -60) turn_ = 2;
    if (extraAngle > 60) turn_ = -2;
    if (extraZoom < -20) grow_ = 1;
    if (extraZoom > 10) grow_ = -1;
}

bool MiniMap::turnPicture(const Component& component, int x, int y, int middleX, int middleY) {
    const Component::ClickMask& mask = *component.clickMask;
    const int angle = mapAngle(client_), zoom = extraZoom + 256;
    if (client_.miniMapPicture.small != nullptr) return client_.miniMapPicture.small->renderRotated(client_, x, y, component.width, component.height, middleX, middleY, angle, zoom, mask.starts, mask.widths);
    return castRef<SoftwareSprite>(client_.miniMapPicture.sprite)->renderRotated(client_, x, y, component.width, component.height, middleX, middleY, angle, zoom, mask.starts, mask.widths);
}

void MiniMap::drawPicture(const Component& component, int x, int y) {
    const Player& self = *client_.players.self;
    const int middleX = MiniMapPicture::BORDER + self.xFine / 32, middleY = MiniMapPicture::SIZE - MiniMapPicture::BORDER - self.yFine / 32;
    if (client_.gl.enabled) {
        castRef<GlSprite>(client_.miniMapPicture.sprite)->renderRotated(client_, x, y, component.width, component.height, middleX, middleY, mapAngle(client_), extraZoom + 256, castRef<GlSprite>(component.getSprite(client_, false)));
        return;
    }
    if (client_.raster.chip() != nullptr) {
        turnPicture(component, x, y, middleX, middleY);
        return;
    }
    const Component::ClickMask& mask = *component.clickMask;
    const int rows = std::min(component.height, mask.starts.length());
    const Look look = {{client_.miniMapPicture.timesDrawn(), middleX, middleY, mapAngle(client_), extraZoom, component.id, x, y, component.width, rows, client_.raster.width, client_.raster.height}};
    const bool isSame = look == shown_;
    if (isSame && isKept_) {
        kept_.show(client_.raster, x, y, mask.starts, mask.widths, rows);
        return;
    }
    const bool isComplete = turnPicture(component, x, y, middleX, middleY);
    // The first time that nothing changed: while the player walks, nothing is copied.
    isKept_ = isSame && isComplete;
    if (isKept_) kept_.keep(client_.raster, x, y, mask.starts, mask.widths, rows);
    shown_ = look;
}

void MiniMap::draw(const Component& component, int x, int y) {
    Raster::setClip(client_, x, y, x + component.width, y + component.height);
    if (hidesMap(client_) || !client_.miniMapPicture.isThere()) {
        drawEmpty(client_, component, x, y);
        return;
    }
    drawPicture(component, x, y);
    const Dial dial(client_, component, x, y);
    for (const MapLabel& label : client_.mapLoader.labels) if (label.isOnMinimap()) dial.drawLabel(label);
    drawPlaces(client_, dial);
    drawDots(client_, dial);
    drawArrows(client_, dial);
    if (flagX != 0) dial.drawIcon(client_.sprites.mapflags, offsetToTile(client_, flagX, flagY));
    Raster::fillRect(client_, x + component.width / 2 - 1, y + component.height / 2 - 1, 3, 3, 0xFFFFFF);  // the user
}

void MiniMap::drawCompass(const Component& component, int x, int y) {
    const int width = component.width, height = component.height;
    if (client_.gl.enabled) client_.glRaster.setClip(x, y, x + width, y + height);
    if (hidesCompass(client_)) {
        drawEmpty(client_, component, x, y);
        return;
    }
    const int middleX = client_.sprites.compass->width / 2, middleY = client_.sprites.compass->height / 2, angle = truncToInt(client_.camera.yaw);
    if (client_.gl.enabled) {
        castRef<GlSprite>(client_.sprites.compass)->renderRotated(client_, x, y, width, height, middleX, middleY, angle, 256, castRef<GlSprite>(component.getSprite(client_, false)));
    } else {
        castRef<SoftwareSprite>(client_.sprites.compass)->renderRotated(client_, x, y, width, height, middleX, middleY, angle, component.clickMask->starts, component.clickMask->widths);
    }
}

void MiniMap::addMenuEntries(const Component& component, int mouseX, int mouseY) {
    if (!canBeClicked(client_)) return;
    const int start = component.clickMask->starts.at(mouseY);
    if (mouseX < start || mouseX > start + component.clickMask->widths.at(mouseY)) return;

    const int sin = ((extraZoom + 256) * MathUtils::sin.at(mapAngle(client_))) >> 8, cos = ((extraZoom + 256) * MathUtils::cos.at(mapAngle(client_))) >> 8;
    const int dx = mouseX - component.width / 2, dy = mouseY - component.height / 2;
    const int x = (client_.players.self->xFine + ((dy * sin + dx * cos) >> 11)) >> 7;
    const int y = (client_.players.self->yFine - ((dy * cos - dx * sin) >> 11)) >> 7;

    if (client_.selection.kind == Selection::COMPONENT && client_.selection.isUsableOn(Selection::TILES)) {
        if (client_.interfaces.getComponent(client_.selection.componentId, client_.selection.childId) == nullptr) client_.selection.cancel();
        else client_.miniMenu.add(MiniMenu::Entry(client_.selection.verb, " ->", MenuActions::COMPONENT_ON_TILE, 1, x, y, client_.selection.cursor));
        return;
    }
    if (client_.game == 1) client_.miniMenu.add(MiniMenu::Entry(LocalizedText::of(Phrase::FACEHERE), "", MenuActions::FACE_TILE, 1, x, y));
    client_.miniMenu.add(MiniMenu::Entry(client_.miniMenu.walkText, "", MenuActions::WALK, 1, x, y));
}

} // namespace rt4
