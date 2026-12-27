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

bool hidesMap() { return theClient().miniMap.state == 2 || theClient().miniMap.state == 5; }
bool hidesCompass() { return theClient().miniMap.state >= 3; }
bool canBeClicked() { return theClient().miniMap.state == 0 || theClient().miniMap.state == 3; }

int mapAngle() { return (truncToInt(theClient().camera.yaw) + theClient().miniMap.extraAngle) & 0x7FF; }

// On the map from the user, in quarters of a tile
struct Offset { int east, north; };

Offset offsetTo(const PathingEntity& one) {
    const Player& self = *theClient().players.self;
    return Offset{one.xFine / 32 - self.xFine / 32, one.yFine / 32 - self.yFine / 32};
}

Offset offsetToTile(int x, int y) {  // of the loaded map
    const Player& self = *theClient().players.self;
    return Offset{x * 4 + 2 - self.xFine / 32, y * 4 + 2 - self.yFine / 32};
}

// The minimap as it is turned now, on the screen
class Dial {
public:
    Dial(const Component& component, int x, int y)
        : component_(component), middleX_(x + component.width / 2), middleY_(y + component.height / 2), sin_(divide(MathUtils::sin.at(mapAngle()) * 256, theClient().miniMap.extraZoom + 256)),
          cos_(divide(MathUtils::cos.at(mapAngle()) * 256, theClient().miniMap.extraZoom + 256)) {}

    void drawIcon(const Ref<Sprite>& icon, const Offset& at) const {
        if (icon == nullptr) return;
        const int radius = std::max(component_.width / 2, component_.height / 2) + 10;
        if (Wrapping(at.east) * at.east + Wrapping(at.north) * at.north > radius * radius) return;
        const Offset turned = turn(at);
        const int x = middleX_ + turned.east - icon->innerWidth / 2, y = middleY_ - turned.north - icon->innerHeight / 2;
        if (theClient().gl.enabled) castRef<GlSprite>(icon)->renderClipped(x, y, castRef<GlSprite>(component_.getSprite(false)));
        else castRef<SoftwareSprite>(icon)->drawClipped(x, y, component_.clickMaskStart, component_.clickMaskWidth);
    }

    void drawLabel(const MapLabel& label) const {
        const Offset at = turn(offsetToTile(label.x - theClient().camera.originX, label.y - theClient().camera.originY));
        Font& font = label.size() == 1 ? *theClient().fonts.p12Full : label.size() == 2 ? *theClient().fonts.b12Full : *theClient().fonts.p11Full;
        const int width = font.getMaxLineWidth(label.name, 100), left = at.east - width / 2;
        if (std::abs(left) > component_.width || std::abs(at.north) > component_.height) return;
        if (theClient().gl.enabled) GlFont::setLineMask(castRef<GlSprite>(component_.getSprite(false)));
        else theClient().raster.setLineMasks(component_.clickMaskStart, component_.clickMaskWidth);
        font.renderParagraph(label.name, middleX_ + left, middleY_ - at.north, width, 50, label.color == -1 ? 0xFFFFFF : label.color, 0, 1, 0, 0);
        if (theClient().gl.enabled) GlFont::clearLineMask();
        else theClient().raster.clearLineMasks();
    }

    // At the edge if the place is further away
    void drawArrow(int sprite, const Offset& at) const {
        const int distance = Wrapping(at.east) * at.east + Wrapping(at.north) * at.north;
        if (distance > 600 * 600) return;
        const int radius = std::min(component_.width / 2, component_.height / 2);
        if (distance <= radius * radius) {
            drawIcon(theClient().sprites.mapmarkhints.at(sprite), at);
            return;
        }
        const Offset turned = turn(at);
        const double angle = std::atan2((double)turned.east, (double)turned.north);
        const int x = middleX_ + truncToInt(std::sin(angle) * (double)(radius - 10)), y = middleY_ - truncToInt(std::cos(angle) * (double)(radius - 10));
        const Ref<Sprite>& edge = theClient().sprites.hintMapEdge.at(sprite);
        if (theClient().gl.enabled) castRef<GlSprite>(edge)->renderRotatedFixed(x * 16, y * 16, truncToInt(angle * 10430.378));
        else castRef<SoftwareSprite>(edge)->drawRotatedFixed(x - 10, y - 10, angle);
    }

private:
    const Component& component_;
    const int middleX_, middleY_;
    const int sin_, cos_;  // * 65536

    Offset turn(const Offset& at) const { return Offset{(Wrapping(at.north) * sin_ + Wrapping(at.east) * cos_) >> 16, (Wrapping(at.north) * cos_ - Wrapping(at.east) * sin_) >> 16}; }
};

void drawPicture(const Component& component, int x, int y) {
    const int middleX = MiniMapPicture::BORDER + theClient().players.self->xFine / 32, middleY = MiniMapPicture::SIZE - MiniMapPicture::BORDER - theClient().players.self->yFine / 32;
    const Ref<Sprite>& picture = theClient().miniMapPicture.sprite;
    if (theClient().gl.enabled) {
        castRef<GlSprite>(picture)->renderRotated(x, y, component.width, component.height, middleX, middleY, mapAngle(), theClient().miniMap.extraZoom + 256, castRef<GlSprite>(component.getSprite(false)));
    } else {
        castRef<SoftwareSprite>(picture)->renderRotated(x, y, component.width, component.height, middleX, middleY, mapAngle(), theClient().miniMap.extraZoom + 256, component.clickMaskStart,
                                                        component.clickMaskWidth);
    }
}

void drawEmpty(const Component& component, int x, int y) {
    if (!theClient().gl.enabled) {
        theClient().raster.clearMasked(x, y, component.clickMaskStart, component.clickMaskWidth);
        return;
    }
    const Ref<Sprite> background = component.getSprite(false);
    if (background != nullptr) background->render(x, y);
}

void drawPlaces(const Dial& dial) {
    for (const MiniMapPicture::Icon& icon : theClient().miniMapPicture.icons) {
        Ref<LocType> type = theClient().locTypes.get(icon.loc);
        if (type->variants) {
            type = type->getVariant();
            if (type == nullptr || type->mapfunction == -1) continue;
        }
        dial.drawIcon(theClient().sprites.mapfuncs.at(type->mapfunction), offsetToTile(icon.x, icon.y));
    }
}

enum Dot { ITEM_DOT, NPC_DOT, PLAYER_DOT, FRIEND_DOT, TEAM_DOT, CLAN_DOT };

Dot dotOf(const Player& player) {
    const int64_t name = player.username.toBase37();
    const FriendsList::Friend* const asFriend = theClient().friendsList.find(name);
    if (asFriend != nullptr && asFriend->world != 0) return FRIEND_DOT;
    if (theClient().clanChat.find(name) != nullptr) return CLAN_DOT;
    return player.team != 0 && player.team == theClient().players.self->team ? TEAM_DOT : PLAYER_DOT;
}

void drawDots(const Dial& dial) {
    for (int x = 0; x < 104; x++) {
        for (int y = 0; y < 104; y++) if (!GroundItems::at(theClient().user.plane, x, y).empty()) dial.drawIcon(theClient().sprites.mapdots.at(ITEM_DOT), offsetToTile(x, y));
    }
    for (int i = 0; i < theClient().npcs.size; i++) {
        const Ref<Npc>& npc = theClient().npcs.npcs.at(theClient().npcs.ids[i]);
        if (npc == nullptr || !npc->isVisible()) continue;
        Ref<NpcType> type = npc->type;
        if (type != nullptr && type->variants) type = type->getVariant();
        if (type == nullptr || !type->minimapdisplay || !type->interactive) continue;
        const int icon = type->minimapmarkerobjectentry;
        dial.drawIcon(icon == -1 ? theClient().sprites.mapdots.at(NPC_DOT) : theClient().sprites.mapfuncs.at(icon), offsetTo(*npc));
    }
    for (int i = 0; i < theClient().players.size; i++) {
        const Ref<Player>& player = theClient().players.players.at(theClient().players.ids[i]);
        if (player != nullptr && player->isVisible()) dial.drawIcon(theClient().sprites.mapdots.at(dotOf(*player)), offsetTo(*player));
    }
}

void drawArrows(const Dial& dial) {
    if (theClient().cycle % 20 >= 10) return;
    for (const HintArrow& arrow : theClient().miniMap.arrows) {
        const PathingEntity* target = nullptr;
        if (arrow.kind == HintArrow::NPC && arrow.target >= 0 && arrow.target < theClient().npcs.npcs.length()) target = theClient().npcs.npcs.at(arrow.target).get();
        if (arrow.kind == HintArrow::PLAYER && arrow.target >= 0 && arrow.target < theClient().players.players.length()) target = theClient().players.players.at(arrow.target).get();
        if (target != nullptr) dial.drawArrow(arrow.sprite, offsetTo(*target));
        else if (arrow.kind == HintArrow::TILE) dial.drawArrow(arrow.sprite, offsetToTile(arrow.x - theClient().camera.originX, arrow.y - theClient().camera.originY));
    }
}

} // namespace

void MiniMap::reset() {
    theClient().miniMapPicture.forget();
    state = 0;
    flagX = flagY = 0;
    extraZoom = truncToInt(randomDouble() * 30.0) - 20;
    extraAngle = truncToInt(randomDouble() * 120.0) - 60;
}

void MiniMap::drift() {
    static int s_cycles = 0, s_turn = 2, s_grow = 1;
    if (++s_cycles > 500) {
        s_cycles = 0;
        const int which = (int)(randomDouble() * 8.0);
        if (which & 1) extraAngle += s_turn;
        if (which & 2) extraZoom += s_grow;
    }
    if (extraAngle < -60) s_turn = 2;
    if (extraAngle > 60) s_turn = -2;
    if (extraZoom < -20) s_grow = 1;
    if (extraZoom > 10) s_grow = -1;
}

void MiniMap::draw(const Component& component, int x, int y) {
    Raster::setClip(x, y, x + component.width, y + component.height);
    if (hidesMap() || theClient().miniMapPicture.sprite == nullptr) {
        drawEmpty(component, x, y);
        return;
    }
    drawPicture(component, x, y);
    const Dial dial(component, x, y);
    for (const MapLabel& label : theClient().mapLoader.labels) if (label.isOnMinimap()) dial.drawLabel(label);
    drawPlaces(dial);
    drawDots(dial);
    drawArrows(dial);
    if (flagX != 0) dial.drawIcon(theClient().sprites.mapflags, offsetToTile(flagX, flagY));
    Raster::fillRect(x + component.width / 2 - 1, y + component.height / 2 - 1, 3, 3, 0xFFFFFF);  // the user
}

void MiniMap::drawCompass(const Component& component, int x, int y) {
    const int width = component.width, height = component.height;
    if (theClient().gl.enabled) theClient().glRaster.setClip(x, y, x + width, y + height);
    if (hidesCompass()) {
        drawEmpty(component, x, y);
        return;
    }
    const int middleX = theClient().sprites.compass->width / 2, middleY = theClient().sprites.compass->height / 2, angle = truncToInt(theClient().camera.yaw);
    if (theClient().gl.enabled) {
        castRef<GlSprite>(theClient().sprites.compass)->renderRotated(x, y, width, height, middleX, middleY, angle, 256, castRef<GlSprite>(component.getSprite(false)));
    } else {
        castRef<SoftwareSprite>(theClient().sprites.compass)->renderRotated(x, y, width, height, middleX, middleY, angle, component.clickMaskStart, component.clickMaskWidth);
    }
}

void MiniMap::addMenuEntries(const Component& component, int mouseX, int mouseY) {
    if (!canBeClicked()) return;
    const int start = component.clickMaskStart.at(mouseY);
    if (mouseX < start || mouseX > start + component.clickMaskWidth.at(mouseY)) return;

    const int sin = ((extraZoom + 256) * MathUtils::sin.at(mapAngle())) >> 8, cos = ((extraZoom + 256) * MathUtils::cos.at(mapAngle())) >> 8;
    const int dx = mouseX - component.width / 2, dy = mouseY - component.height / 2;
    const int x = (theClient().players.self->xFine + ((dy * sin + dx * cos) >> 11)) >> 7;
    const int y = (theClient().players.self->yFine - ((dy * cos - dx * sin) >> 11)) >> 7;

    if (theClient().selection.kind == Selection::COMPONENT && theClient().selection.isUsableOn(Selection::TILES)) {
        if (theClient().interfaces.getComponent(theClient().selection.componentId, theClient().selection.childId) == nullptr) theClient().selection.cancel();
        else theClient().miniMenu.add(MiniMenu::Entry(theClient().selection.verb, " ->", MenuActions::COMPONENT_ON_TILE, 1, x, y, theClient().selection.cursor));
        return;
    }
    if (theClient().game == 1) theClient().miniMenu.add(MiniMenu::Entry(LocalizedText::of(Phrase::FACEHERE), "", MenuActions::FACE_TILE, 1, x, y));
    theClient().miniMenu.add(MiniMenu::Entry(theClient().miniMenu.walkText, "", MenuActions::WALK, 1, x, y));
}

} // namespace rt4
