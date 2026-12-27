#include "ui/InterfaceDrawing.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <vector>

#include "cache/Js5CachedResourceProvider.h"
#include "client/Archives.h"
#include "client/GameLoop.h"
#include "client/GameShell.h"
#include "client/Client.h"
#include "config/Animation.h"
#include "config/ObjPicture.h"
#include "config/ObjType.h"
#include "config/ObjTypeList.h"
#include "config/Preferences.h"
#include "config/SeqType.h"
#include "config/SeqTypeList.h"
#include "config/ServerActiveProperties.h"
#include "core/Arithmetic.h"
#include "core/Array.h"
#include "core/IntUtils.h"
#include "core/LocalizedText.h"
#include "core/MathUtils.h"
#include "core/StringUtils.h"
#include "gamepad/PadFocus.h"
#include "graphics/Atmosphere.h"
#include "graphics/Flames.h"
#include "graphics/Font.h"
#include "graphics/Fonts.h"
#include "graphics/GlCleaner.h"
#include "graphics/GlRaster.h"
#include "graphics/GlRenderer.h"
#include "graphics/GlSprite.h"
#include "graphics/IndexedSprite.h"
#include "graphics/Model.h"
#include "graphics/Raster.h"
#include "graphics/Rasteriser.h"
#include "graphics/SoftwareModel.h"
#include "graphics/SoftwareRaster.h"
#include "graphics/Sprite.h"
#include "graphics/Sprites.h"
#include "script/OldScripts.h"
#include "ui/Cheat.h"
#include "ui/Component.h"
#include "ui/OpenInterfaces.h"
#include "ui/Dragging.h"
#include "ui/GameView.h"
#include "ui/HeldItem.h"
#include "ui/InterfaceList.h"
#include "ui/MenuEntries.h"
#include "ui/MiniMap.h"
#include "ui/MiniMenu.h"
#include "ui/Mouse.h"
#include "ui/Selection.h"
#include "ui/WorldMap.h"
#include "ui/InterfaceInput.h"
#include "ui/ScreenAreas.h"
#include "world/Player.h"
#include "world/PlayerAppearance.h"
#include "world/PlayerList.h"
#include "world/User.h"
#include "ui/ComponentAssets.h"

namespace rt4 {

namespace {

typedef Array<Ref<Component>> Components;

const int YELLOW = 0xFFFF00, RED = 0xFF0000;

struct Point { int x, y; };

struct Clip {
    int left, top, right, bottom;

    bool isEmpty() const { return left >= right || top >= bottom; }
    bool hasMouse() const {
        return theClient().interfaceInput.mouseX >= left && theClient().interfaceInput.mouseX < right && theClient().interfaceInput.mouseY >= top && theClient().interfaceInput.mouseY < bottom;
    }
    bool touches(int x, int y, int size) const { return x + size > left && x < right && y + size > top && y < bottom; }
    Clip with(const Clip& other) const {
        return Clip{std::max(left, other.left), std::max(top, other.top), std::min(right, other.right), std::min(bottom, other.bottom)};
    }
};

// A component where it is to be drawn
struct Placed {
    const Ref<Component>& component;
    int x, y;
    Clip clip;     // of what it is in
    Clip visible;  // the part of it inside of that
    int area;      // of the screen, as InterfaceList counts them
    int transparency;
    Component* scrolled;        // what it is in, if that is of the same interface

    int opacity() const { return 256 - (transparency & 0xFF); }
    bool isHovered() const { return theClient().interfaceInput.hovered == component; }
};

// The one that is dragged is drawn over all others, unless it should not be.
const int NO_LAYER = -1412584499;
struct DraggedComponent {
    Components components;
    int x, y;
};

} // namespace

struct InterfaceDrawing::Hidden {
    DraggedComponent dragged;
    bool hasSceneTooltip = false;
    Ref<Component> tooltip;  // that shows what a click does
    Point tooltipAt{0, 0}, sceneTooltipAt{0, 0};
};

namespace {

typedef InterfaceDrawing::Hidden Hidden;

void drawInterface(Hidden& my, int id, const Clip& clip, int x, int y, int area);

void setClip(const Clip& clip) { Raster::setClip(clip.left, clip.top, clip.right, clip.bottom); }

void startClip(const Clip& clip) {
    setClip(clip);
    if (!theClient().gl.enabled) theClient().rasteriser.prepare();
}

void keepRedrawing(int area) { theClient().screenAreas.all[area].isStale = theClient().screenAreas.all[area].isChanged = true; }

void redrawIfFailed(const Ref<Component>& component) {
    if (theClient().componentAssets.loadFailed) theClient().interfaces.redraw(*component);
}

// ---- What the client itself puts in some components ----

void updateDesignButton(Component& c, bool isForMen) {
    InterfaceDrawing& drawing = theClient().interfaceDrawing;
    if (drawing.designSprite == -1) {
        drawing.designSprite = c.spriteId;
        drawing.activeDesignSprite = c.activeSpriteId;
    }
    c.spriteId = theClient().user.defaultAppearance->gender == isForMen ? drawing.designSprite : drawing.activeDesignSprite;
}

void turnPlayer(Component& c, int player) {
    c.modelXAngle = 150;
    c.modelYAngle = truncToInt(std::sin((double)theClient().cycle / 40.0) * 256.0) & 0x7FF;
    c.modelType = Component::OWN_BODY;
    c.modelId = player;
}

void updateContents(Component& c) {
    switch (c.clientCode) {
    case 324: updateDesignButton(c, true); break;
    case 325: updateDesignButton(c, false); break;
    case 327: turnPlayer(c, -1); break;
    case 328: {
        const Player& self = *theClient().players.self;
        if (self.username == nullptr) {
            c.modelId = 0;
            break;
        }
        turnPlayer(c, ((int)self.username.toBase37() << 11) + 2047);
        c.modelSeqId = self.movement.id;
        c.seqFrame = self.movement.frame;
        c.seqNextFrame = self.movement.nextFrame;
        c.seqCycle = 0;
        break;
    }
    }
}

void drawStatistics(int right, int y) {
    const auto line = [&](const Text& text, int color) {
        y += 15;
        theClient().fonts.p12Full->renderRight(text, right, y, color, 0);
    };
    line("FPS: " + Text::number(truncToInt(theClient().framesPerSecond)), YELLOW);
    const int memory = GameShell::USED_MEMORY / 1024 / 1024;
    line("RAM: " + Text::number(memory) + " MB", memory > 128 ? RED : YELLOW);
    if (theClient().gl.enabled) {
        const int onCard = (theClient().glCleaner.onCardTexture + theClient().glCleaner.onCardGeometry + theClient().glCleaner.onCard2d) / 1024 / 1024;
        line("GPU: " + Text::number(onCard) + " MB", onCard > 64 ? RED : YELLOW);
    }

    int size = 0, verified = 0, complete = 0;
    for (const auto& provider : theClient().archives.providers) {
        size += provider->getIndexSize();
        verified += provider->getVerifiedGroups();
        complete += provider->getTotalVerifiedGroups();
    }
    const Text percent = formatNumber(0, true, 2, divide(verified * 10000, size));
    theClient().fonts.p11Full->renderRight("Cache: " + percent + "% (" + Text::number(divide(complete * 100, size)) + "%)", right, y + 15, YELLOW, 0);
}

// Is it a component that is all the client's?
bool drawContents(Hidden& my, const Placed& p) {
    const Ref<Component>& component = p.component;
    switch (component->clientCode) {
    case Component::LOGIN_SCENE:
        if (!theClient().gl.enabled) return false;
    case Component::GAME:
        theClient().interfaces.gameViewportComponent = component;
        my.hasSceneTooltip = true;
        my.sceneTooltipAt = Point{p.x, p.y};
        theClient().gameView.draw(p.x, p.y, component->width, component->height, component->clientCode == Component::LOGIN_SCENE);
        setClip(p.clip);
        return true;
    case Component::MINI_MAP:
        if (!component->buildClickMask()) return true;
        theClient().miniMap.draw(*component, p.x, p.y);
        theClient().screenAreas.all[p.area].isChanged = true;
        setClip(p.clip);
        if (!theClient().miniMenu.isOpen && p.visible.hasMouse()) theClient().miniMap.addMenuEntries(*component, theClient().interfaceInput.mouseX - p.x, theClient().interfaceInput.mouseY - p.y);
        return true;
    case Component::COMPASS:
        if (!component->buildClickMask()) return true;
        theClient().miniMap.drawCompass(*component, p.x, p.y);
        theClient().screenAreas.all[p.area].isChanged = true;
        setClip(p.clip);
        return true;
    case Component::WORLD_MAP:
        theClient().worldMap.draw(p.x, p.y, component->width, component->height);
        keepRedrawing(p.area);
        setClip(p.clip);
        return true;
    case Component::WORLD_MAP_OVERVIEW:
        theClient().worldMap.drawOverview(p.x, p.y, component->width, component->height);
        keepRedrawing(p.area);
        setClip(p.clip);
        return true;
    case Component::FLAMES:
        if (theClient().gl.enabled) return true;
        theClient().flames.render(p.x, p.y);
        keepRedrawing(p.area);
        return true;
    case Component::STATISTICS:
        keepRedrawing(p.area);
        if (theClient().cheats.displayFps) drawStatistics(p.x + component->width, p.y);
        return true;
    case Component::CLICK_HINT:
        my.tooltip = component;
        my.tooltipAt = Point{p.x, p.y};
        return true;
    default:
        return false;
    }
}

// ---- What a script or the cache puts in them ----

int colorOf(const Placed& p, bool isActive) {
    const Component& c = *p.component;
    const int hovered = isActive ? c.activeOverColor : c.overColor;
    if (p.isHovered() && hovered != 0) return hovered;
    return isActive ? c.activeColor : c.color;
}

void drawRectangle(const Placed& p) {
    const Component& c = *p.component;
    const int color = colorOf(p, OldScripts::isActive(c));
    if (p.transparency == 0) {
        if (c.filled) Raster::fillRect(p.x, p.y, c.width, c.height, color);
        else Raster::drawRect(p.x, p.y, c.width, c.height, color);
    } else {
        if (c.filled) Raster::fillRectAlpha(p.x, p.y, c.width, c.height, color, p.opacity());
        else Raster::drawRectAlpha(p.x, p.y, c.width, c.height, color, p.opacity());
    }
}

void drawLine(const Placed& p) {
    const Component& c = *p.component;
    int from = p.y, to = p.y + c.height;
    if (c.lineFlipped) std::swap(from, to);
    if (c.lineWidth == 1) Raster::drawLine(p.x, from, p.x + c.width, to, c.color);
    else Raster::drawThickLine(p.x, from, p.x + c.width, to, c.color, c.lineWidth);
}

// Millions are green, thousands white.
Text itemCount(int count) {
    Text all = Text::number(count);
    for (int i = all.length() - 3; i > 0; i -= 3) all = all.substring(0, i) + "," + all.substring(i);
    if (all.length() > 9) return " <col=00ff80>" + all.substring(0, all.length() - 8) + LocalizedText::of(Phrase::MILLION_SHORT) + " (" + all + ")</col>";
    if (all.length() > 6) return " <col=ffffff>" + all.substring(0, all.length() - 4) + LocalizedText::of(Phrase::THOUSAND_SHORT) + " (" + all + ")</col>";
    return " <col=ffff00>" + all + "</col>";
}

void drawText(const Placed& p) {
    const Component& c = *p.component;
    const Ref<Font> font = p.component->getFont(theClient().sprites.nameIcons);
    if (font == nullptr) {
        redrawIfFailed(p.component);
        return;
    }
    const bool isActive = OldScripts::isActive(c);
    Text text = isActive && c.activeText.length() > 0 ? c.activeText : c.text;
    int color = colorOf(p, isActive);
    if (c.isNewer && c.objId != -1) {
        const Ref<ObjType> item = theClient().objTypes.get(c.objId);
        text = item->name == nullptr ? Text("null") : item->name;
        if ((item->stackable == 1 || c.objCount != 1) && c.objCount != -1) text = MiniMenu::ITEM_COLOR + text + "</col> x" + itemCount(c.objCount);
    }
    if (theClient().interfaces.waitingComponent == p.component) {
        text = LocalizedText::of(Phrase::PLEASEWAIT);
        color = c.color;
    }
    if (!c.isNewer) text = OldScripts::fillIn(c, text);
    font->renderParagraph(text, p.x, p.y, c.width, c.height, color, c.shadowed ? 0 : -1, c.halign, c.valign, c.vpadding);
}

void drawTiles(const Placed& p, const Ref<Sprite>& sprite) {
    const Component& c = *p.component;
    const int width = sprite->innerWidth, height = sprite->innerHeight;
    const int across = divide(c.width + width - 1, width), down = divide(c.height + height - 1, height);
    Raster::shrinkClip(p.x, p.y, p.x + c.width, p.y + c.height);

    // The card repeats a texture by itself if its size is a power of 2.
    int acrossAtOnce = 1, downAtOnce = 1;
    Ref<GlSprite> repeated;
    if (theClient().gl.enabled) {
        const bool repeatsAcross = ints::isPowerOf2(sprite->width), repeatsDown = ints::isPowerOf2(sprite->height);
        if (repeatsAcross) acrossAtOnce = across;
        if (repeatsDown) downAtOnce = down;
        if (repeatsAcross || repeatsDown) repeated = castRef<GlSprite>(sprite);
    }
    for (int i = 0; i < across; i += acrossAtOnce) {
        for (int j = 0; j < down; j += downAtOnce) {
            const int x = p.x + i * width, y = p.y + j * height;
            if (repeated != nullptr) {
                if (p.transparency == 0) repeated->renderTiled(x, y, acrossAtOnce, downAtOnce);
                else repeated->renderTiledAlpha(x, y, p.opacity(), acrossAtOnce, downAtOnce);
            } else if (c.angle2d != 0 && !theClient().gl.enabled) {
                sprite->renderAngled(x + width / 2, y + height / 2, c.angle2d, 4096);
            } else if (p.transparency == 0) {
                sprite->render(x, y);
            } else {
                sprite->renderAlpha(x, y, p.opacity());
            }
        }
    }
    setClip(p.clip);
}

void drawSprite(const Placed& p) {
    Component& c = *p.component;
    Ref<Sprite> sprite;
    if (!c.isNewer) sprite = c.getSprite(OldScripts::isActive(c));
    else if (c.objId == -1) sprite = c.getSprite(false);
    else sprite = ObjPicture::get(c.outlineThickness, c.objId, c.objDrawText, c.objCount, c.shadowColor);

    if (sprite == nullptr) redrawIfFailed(p.component);
    else if (!c.isNewer) sprite->render(p.x, p.y);
    else if (c.isTiled) drawTiles(p, sprite);
    else if (c.angle2d != 0) sprite->renderAngled(p.x + c.width / 2, p.y + c.height / 2, c.angle2d, divide(c.width * 4096, sprite->innerWidth));
    else if (p.transparency != 0) sprite->renderAlpha(p.x, p.y, c.width, c.height, p.opacity());
    else if (sprite->innerWidth == c.width && sprite->innerHeight == c.height) sprite->render(p.x, p.y);
    else sprite->renderResized(p.x, p.y, c.width, c.height);
}

Ref<Model> playerModel(const Component& c, const Ref<SeqType>& seq) {
    if (c.modelId == -1) return theClient().user.defaultAppearance->getBodyModel(BodyPose());
    // Its lowest bits are who it is, the others are of the name.
    const int id = c.modelId & 0x7FF;
    const Ref<Player> player = theClient().players.players.at(id == theClient().players.selfId ? 2047 : id);
    if (player == nullptr || (int)player->username.toBase37() << 11 != (c.modelId & ~0x7FF)) return nullptr;
    BodyPose pose;
    pose.action = AnimationFrame(seq, c.seqFrame, -1, 0);
    return player->appearance->getBodyModel(pose);
}

// yOffset: how far to move it down
Ref<Model> modelOf(const Placed& p, int& yOffset) {
    Component& c = *p.component;
    const bool isActive = OldScripts::isActive(c);
    const int seqId = isActive ? c.activeModelSeqId : c.modelSeqId;
    const Ref<SeqType> seq = seqId == -1 ? Ref<SeqType>() : theClient().seqTypes.get(seqId);
    if (c.objId != -1) {
        const Ref<ObjType> item = theClient().objTypes.get(c.objId)->getCountVariant(c.objCount);
        const Ref<Model> model = item->getModel(c.seqNextFrame, c.seqCycle, seq, 1, c.seqFrame);
        if (model == nullptr) theClient().interfaces.redraw(*p.component);
        else yOffset = -model->getMinY() / 2;
        return model;
    }
    if (c.modelType == Component::OWN_BODY) return playerModel(c, seq);
    const AnimationFrame frame = seqId == -1 ? AnimationFrame() : AnimationFrame(seq, c.seqFrame, c.seqNextFrame, c.seqCycle);
    const Ref<Model> model = c.getModel(frame, isActive, theClient().players.self->appearance);
    if (model == nullptr) redrawIfFailed(p.component);
    return model;
}

void drawModel(const Placed& p) {
    int yOffset = 0;
    const Ref<Model> model = modelOf(p, yOffset);
    if (model == nullptr) return;

    const Component& c = *p.component;
    const int scaleX = c.modelViewportWidth > 0 ? divide(c.width << 8, c.modelViewportWidth) : 256;
    const int scaleY = c.modelViewportHeight > 0 ? divide(c.height << 8, c.modelViewportHeight) : 256;
    const int centerX = p.x + c.width / 2 + ((scaleX * c.modelOriginX) >> 8);
    const int centerY = p.y + c.height / 2 + ((scaleY * c.modelOriginY) >> 8);
    int roll = 0, x = 0;
    int y = (Wrapping(MathUtils::sin.at(c.modelXAngle)) * c.modelZoom) >> 16;
    int z = (Wrapping(MathUtils::cos.at(c.modelXAngle)) * c.modelZoom) >> 16;
    if (c.isNewer) {
        roll = c.modelYOffset;
        x = c.modelXOffset;
        y += c.modelZOffset + yOffset;
        z += c.modelZOffset;
    }

    if (!theClient().gl.enabled) {
        theClient().rasteriser.setCenter(centerX, centerY);
        if (c.isNewer && c.modelOrtho) castRef<SoftwareModel>(model)->drawWithoutPerspective(c.modelYAngle, roll, c.modelXAngle, x, y, z, c.modelZoom);
        else model->draw(c.modelYAngle, roll, c.modelXAngle, x, y, z, -1);
        theClient().rasteriser.resetCenter();
        return;
    }
    if (c.modelOrtho) {
        theClient().gl.setupModelPreview(centerX, centerY, c.modelZoom, c.modelViewAngle, scaleX, scaleY);
    } else {
        theClient().gl.setFullscreenCamera(centerX, centerY, scaleX, scaleY);
        theClient().gl.setDepthBias(c.modelNearClip, (float)c.modelViewAngle * 1.5f);
    }
    theClient().gl.restoreLighting();
    theClient().gl.setDepthTestEnabled(true);
    theClient().gl.setFogEnabled(false);
    theClient().atmosphere.useDefault(theClient().preferences.brightness);
    if (theClient().gameView.isDepthUsed) {
        theClient().glRaster.resetClip();
        theClient().gl.clearDepthBuffer();
        setClip(p.clip);
        theClient().gameView.isDepthUsed = false;
    }
    if (c.modelTransparent) theClient().gl.disableDepthMask();
    model->draw(c.modelYAngle, roll, c.modelXAngle, x, y, z, -1);
    if (c.modelTransparent) theClient().gl.enableDepthMask();
}

// ---- Older interfaces only: inventories, tooltips and scrollbars ----

// Items held at the edge of a list scroll it.
void scrollWithItem(Component& list, int itemY) {
    const int top = theClient().gl.enabled ? theClient().glRaster.clipTop : theClient().raster.clipTop;
    const int bottom = theClient().gl.enabled ? theClient().glRaster.clipBottom : theClient().raster.clipBottom;
    const int cycles = theClient().gameLoop.undrawnCycles;
    const auto scroll = [&](int amount) {
        list.scrollY += amount;
        theClient().heldItem.grabY -= amount;
        theClient().interfaces.redraw(list);
    };
    const int above = top - itemY, below = itemY + 32 - bottom;
    if (above > 0 && list.scrollY > 0) scroll(-std::min(std::min(cycles * above / 3, cycles * 10), list.scrollY));
    const int rest = list.contentHeight - list.height - list.scrollY;
    if (below > 0 && rest > 0) scroll(std::min(std::min(cycles * below / 3, cycles * 10), rest));
}

void drawHeldItem(const Placed& p, Sprite& sprite, int x, int y) {
    int movedX = theClient().mouse.lastMouseX - theClient().heldItem.grabX;
    int movedY = theClient().mouse.lastMouseY - theClient().heldItem.grabY;
    if (std::abs(movedX) < 5 || theClient().heldItem.cycles < 5) movedX = 0;
    if (std::abs(movedY) < 5 || theClient().heldItem.cycles < 5) movedY = 0;
    sprite.renderAlpha(x + movedX, y + movedY, 128);
    if (p.scrolled != nullptr) scrollWithItem(*p.scrolled, y + movedY);
}

void drawItem(const Placed& p, int slot, int x, int y) {
    const Component& c = *p.component;
    const bool isHeld = theClient().heldItem.isHeld(c, slot);
    if (!p.clip.touches(x, y, 32) && !isHeld) return;
    const bool isSelected = theClient().selection.kind == Selection::ITEM && theClient().selection.itemSlot == slot && theClient().selection.inventoryId == c.id;
    const Ref<Sprite> sprite = ObjPicture::get(isSelected ? ObjPicture::WHITE : ObjPicture::BLACK, c.objTypes.at(slot) - 1, c.objDrawText, c.objCounts.at(slot), isSelected ? 0 : 0x302020);
    if (theClient().rasteriser.replacedTexture) theClient().screenAreas.all[p.area].isStale = true;
    if (sprite == nullptr) theClient().interfaces.redraw(*p.component);
    else if (isHeld) drawHeldItem(p, *sprite, x, y);
    else if (theClient().heldItem.isPressed(c, slot)) sprite->renderAlpha(x, y, 128);
    else sprite->render(x, y);
}

void drawInventory(const Placed& p) {
    const int WITH_BACKGROUND = 20;
    Component& c = *p.component;
    for (int slot = 0; slot < c.baseWidth * c.baseHeight; slot++) {
        const Component::Point corner = c.slotPosition(slot);
        const int x = p.x + corner.x, y = p.y + corner.y;
        if (c.objTypes.at(slot) > 0) {
            drawItem(p, slot, x, y);
        } else if (!c.invSprite.empty() && slot < WITH_BACKGROUND) {
            const Ref<Sprite> background = c.getInvSprite(slot);
            if (background != nullptr) background->render(x, y);
            else redrawIfFailed(p.component);
        }
    }
}

void drawInventoryAsText(const Placed& p) {
    Component& c = *p.component;
    const Ref<Font> font = c.getFont(theClient().sprites.nameIcons);
    if (font == nullptr) {
        redrawIfFailed(p.component);
        return;
    }
    const int shadow = c.shadowed ? 0 : -1;
    for (int slot = 0; slot < c.baseWidth * c.baseHeight; slot++) {
        if (c.objTypes.at(slot) <= 0) continue;
        const Ref<ObjType> item = theClient().objTypes.get(c.objTypes.at(slot) - 1);
        Text text = MiniMenu::ITEM_COLOR + item->name + "</col>";
        if (item->stackable == 1 || c.objCounts.at(slot) != 1) text = text + " x" + itemCount(c.objCounts.at(slot));
        const int x = p.x + slot % c.baseWidth * (c.invMarginX + 115), y = p.y + slot / c.baseWidth * (c.invMarginY + 12);
        if (c.halign == 0) font->renderLeft(text, x, y, c.color, shadow);
        else if (c.halign == 1) font->renderCenter(text, x + 57, y, c.color, shadow);
        else font->renderRight(text, x + 114, y, c.color, shadow);
    }
}

std::vector<Text> linesOf(Text text) {
    std::vector<Text> lines;
    while (text.length() > 0) {
        const int end = text.indexOf("<br>");
        lines.push_back(end == -1 ? text : text.substring(0, end));
        text = end == -1 ? Text("") : text.substring(end + 4);
    }
    return lines;
}

// Under the component, at its right end
void drawTooltipOf(const Placed& p) {
    const Component& c = *p.component;
    Font& font = *theClient().fonts.p12Full;
    const std::vector<Text> lines = linesOf(OldScripts::fillIn(c, c.text));
    int width = 0;
    for (const Text& line : lines) width = std::max(width, font.getStringWidth(line));
    width += 6;
    const int height = (int)lines.size() * (font.lineHeight + 1) + 7;

    const int x = std::min(std::max(p.x + c.width - width - 5, p.x + 5), p.clip.right - width);
    int y = std::min(p.y + c.height + 5, p.clip.bottom - height);
    Raster::fillRect(x, y, width, height, 0xFFFFA0);
    Raster::drawRect(x, y, width, height, 0);
    y += font.lineHeight + 2;
    for (const Text& line : lines) {
        font.renderLeft(line, x + 3, y, 0, -1);
        y += font.lineHeight + 1;
    }
}

void drawScrollbar(const Component& c, int x, int y) {
    const int TRACK = 0x23201B, THUMB = 0x4D4233, LIGHT = 0x766654, DARK = 0x332D25;
    theClient().sprites.scrollbars[0]->renderTransparent(x, y);
    theClient().sprites.scrollbars[1]->renderTransparent(x, y + c.height - 16);
    const int size = std::max(divide(c.height * (c.height - 32), c.contentHeight), 8);
    const int top = y + 16 + divide(c.scrollY * (c.height - size - 32), c.contentHeight - c.height);
    Raster::fillRect(x, y + 16, 16, c.height - 32, TRACK);
    Raster::fillRect(x, top, 16, size, THUMB);
    Raster::drawVerticalLine(x, top, size, LIGHT);
    Raster::drawVerticalLine(x + 1, top, size, LIGHT);
    Raster::drawHorizontalLine(x, top, 16, LIGHT);
    Raster::drawHorizontalLine(x, top + 1, 16, LIGHT);
    Raster::drawVerticalLine(x + 15, top, size, DARK);
    Raster::drawVerticalLine(x + 14, top + 1, size - 1, DARK);
    Raster::drawHorizontalLine(x, top + size - 1, 16, DARK);
    Raster::drawHorizontalLine(x + 1, top + size - 2, 15, DARK);
}

// ---- All of them ----

void drawLayer(Hidden& my, const Components& components, int layer, const Clip& clip, int x, int y, int area);

void drawChildren(Hidden& my, const Placed& p, const Components& siblings) {
    Component& c = *p.component;
    const Clip& visible = p.visible;
    const int x = p.x - c.scrollX, y = p.y - c.scrollY;
    drawLayer(my, siblings, c.id, visible, x, y, p.area);
    if (c.children != nullptr) drawLayer(my, c.children, c.id, visible, x, y, p.area);

    const OpenInterface* const opened = theClient().interfaces.openInterfaces.get(c.id);
    if (opened != nullptr) {
        const bool isWindow = opened->type == 0;
        if (isWindow) {
            if (!theClient().miniMenu.isOpen && visible.hasMouse() && !theClient().cheats.qaOpTest) theClient().miniMenu.clear();
            theClient().padFocus.cover(visible.left, visible.top, visible.right, visible.bottom);
            theClient().padFocus.window(true);
        }
        drawInterface(my, opened->interfaceId, visible, p.x, p.y, p.area);
        if (isWindow) theClient().padFocus.window(false);
    }
    startClip(p.clip);
}

void addToMenu(const Placed& p) {
    const Component& c = *p.component;
    const Clip& visible = p.visible;
    const bool isCover = c.type == Component::LAYER && c.blocksMouse;
    if (isCover) theClient().padFocus.cover(visible.left, visible.top, visible.right, visible.bottom);
    theClient().padFocus.found(p.component, p.x, p.y, visible.left, visible.top, visible.right, visible.bottom);
    if (theClient().miniMenu.isOpen || !visible.hasMouse()) return;
    if (isCover && !theClient().cheats.qaOpTest) theClient().miniMenu.clear();
    MenuEntries::addComponent(c, theClient().interfaceInput.mouseX - p.x, theClient().interfaceInput.mouseY - p.y);
}

void drawPlaced(Hidden& my, const Placed& p, const Components& siblings) {
    Component& c = *p.component;
    if (c.clientCode != 0 && drawContents(my, p)) return;
    addToMenu(p);
    if (c.type == Component::LAYER) {
        if (!c.isNewer) {
            if (theClient().interfaces.isHidden(*p.component) && !p.isHovered()) return;
            c.scrollY = std::max(std::min(c.scrollY, c.contentHeight - c.height), 0);
        }
        drawChildren(my, p, siblings);
    }

    if (!theClient().screenAreas.all[p.area].isDrawn && theClient().cheats.rectDebug <= 1) return;
    switch (c.type) {
    case Component::LAYER:
        if (!c.isNewer && c.contentHeight > c.height) drawScrollbar(c, p.x + c.width, p.y);
        break;
    case Component::INVENTORY: drawInventory(p); break;
    case Component::RECTANGLE: drawRectangle(p); break;
    case Component::TEXT: drawText(p); break;
    case Component::SPRITE: drawSprite(p); break;
    case Component::MODEL: drawModel(p); break;
    case Component::INVENTORY_AS_TEXT: drawInventoryAsText(p); break;
    case Component::TOOLTIP:
        if (theClient().interfaceInput.tooltipOf == p.component && theClient().interfaceInput.isTooltipShown()) drawTooltipOf(p);
        break;
    case Component::LINE: drawLine(p); break;
    }
}

// The components that are in another, or -1 for those that are in none. area: of the screen, -1 if each is one.
void drawLayer(Hidden& my, const Components& components, int layer, const Clip& clip, int x, int y, int area) {
    startClip(clip);
    for (const Ref<Component>& component : components) {
        const bool isDragged = component != nullptr && component == theClient().dragging.component;
        if (component == nullptr || (component->layer != layer && !(layer == NO_LAYER && isDragged))) continue;
        Component& c = *component;
        c.areaCycle = theClient().cycle;
        c.area = area != -1 ? area : theClient().screenAreas.add(x + c.x, y + c.y, c.width, c.height);
        if (c.isNewer && theClient().interfaces.isHidden(*component)) continue;
        if (c.clientCode > 0) updateContents(c);

        const int parent = layer & 0xFFFF;
        Component* const scrolled = layer != -1 && parent < components.length() ? components.at(parent).get() : nullptr;
        Placed placed{component, x + c.x, y + c.y, clip, clip, c.area, c.alpha, scrolled};
        if (theClient().cheats.qaOpTest && placed.transparency > 127 && (c.type == Component::LAYER || theClient().interfaces.getServerActiveProperties(*component).events != 0)) placed.transparency = 127;
        if (isDragged) {
            if (layer != NO_LAYER && !c.dragRenderBehavior) {
                my.dragged.components = components;
                my.dragged.x = x;
                my.dragged.y = y;
                continue;
            }
            if (theClient().dragging.hasMoved && theClient().dragging.isAreaFound()) {
                const Dragging::Point at = theClient().dragging.position();
                placed.x = at.x;
                placed.y = at.y;
            }
            if (!c.dragRenderBehavior) placed.transparency = 128;
        }
        if (c.type != Component::INVENTORY) {
            const int edge = c.type == Component::LINE ? 1 : 0;
            placed.visible = clip.with(Clip{placed.x, placed.y, placed.x + c.width + edge, placed.y + c.height + edge});
        }
        if (!c.isNewer || !placed.visible.isEmpty()) drawPlaced(my, placed, components);
    }
}

void drawInterface(Hidden& my, int id, const Clip& clip, int x, int y, int area) {
    if (theClient().interfaces.load(id)) {
        drawLayer(my, theClient().interfaces.components.at(id), -1, clip, x, y, area);
    } else if (area == -1) {
        theClient().screenAreas.redrawAll();
    } else {
        theClient().screenAreas.all[area].isStale = true;
    }
}

} // namespace

InterfaceDrawing::InterfaceDrawing() : hidden(new Hidden()) {}
InterfaceDrawing::~InterfaceDrawing() = default;

void InterfaceDrawing::draw() {
    Hidden& my = *hidden;
    theClient().screenAreas.beginFrame();
    my.tooltip = nullptr;
    my.hasSceneTooltip = false;
    theClient().heldItem.hovered = nullptr;
    if (theClient().gl.enabled) theClient().gameView.isDepthUsed = true;
    if (theClient().interfaces.topLevelInterface == -1) return;

    theClient().screenAreas.clear();
    const Clip screen{0, 0, theClient().canvasWidth, theClient().canvasHeight};
    my.dragged.components = nullptr;
    theClient().padFocus.begin();
    drawInterface(my, theClient().interfaces.topLevelInterface, screen, 0, 0, -1);
    if (my.dragged.components != nullptr) {
        drawLayer(my, my.dragged.components, NO_LAYER, screen, my.dragged.x, my.dragged.y, theClient().dragging.area->area);
        my.dragged.components = nullptr;
    }
    theClient().padFocus.end();
    Raster::resetClip();
}

void InterfaceDrawing::drawTooltip() {
    Hidden& my = *hidden;
    if (my.tooltip != nullptr) theClient().miniMenu.drawTooltip(my.tooltip.get(), my.tooltipAt.x, my.tooltipAt.y);
    else if (my.hasSceneTooltip) theClient().miniMenu.drawTooltip(nullptr, my.sceneTooltipAt.x, my.sceneTooltipAt.y);
}

} // namespace rt4
