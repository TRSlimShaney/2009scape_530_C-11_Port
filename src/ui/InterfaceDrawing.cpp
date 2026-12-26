#include "ui/InterfaceDrawing.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <vector>

#include "cache/Js5CachedResourceProvider.h"
#include "client/GameLoop.h"
#include "client/GameShell.h"
#include "client/client.h"
#include "config/Animation.h"
#include "config/Inv.h"
#include "config/ObjType.h"
#include "config/ObjTypeList.h"
#include "config/Preferences.h"
#include "config/SeqType.h"
#include "config/SeqTypeList.h"
#include "config/ServerActiveProperties.h"
#include "core/HashTable.h"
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
#include "jvm/JavaExternals.h"
#include "script/OldScripts.h"
#include "ui/Cheat.h"
#include "ui/Component.h"
#include "ui/ComponentPointer.h"
#include "ui/Dragging.h"
#include "ui/GameView.h"
#include "ui/InterfaceList.h"
#include "ui/MiniMap.h"
#include "ui/MiniMenu.h"
#include "ui/Mouse.h"
#include "ui/WorldMap.h"
#include "world/Player.h"
#include "world/PlayerAppearance.h"
#include "world/PlayerList.h"

namespace rt4 {

namespace {

typedef Array<Ref<Component>> Components;

const int YELLOW = 0xFFFF00, RED = 0xFF0000;

struct Point { int x, y; };

struct Clip {
    int left, top, right, bottom;

    bool isEmpty() const { return left >= right || top >= bottom; }
    bool hasMouse() const {
        return InterfaceList::mouseX >= left && InterfaceList::mouseX < right && InterfaceList::mouseY >= top && InterfaceList::mouseY < bottom;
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
    bool isHovered() const { return InterfaceList::hoveredComponent == component; }
};

// The one that is dragged is drawn over all others, unless it should not be.
const int NO_LAYER = -1412584499;
struct {
    Components components;
    int x, y;
} s_dragged;

bool s_hasTooltip = false, s_hasSceneTooltip = false;
Ref<Component> s_tooltip;  // that shows what a click does
Point s_tooltipAt{0, 0}, s_sceneTooltipAt{0, 0};

void drawInterface(int id, const Clip& clip, int x, int y, int area);

void setClip(const Clip& clip) { Raster::setClip(clip.left, clip.top, clip.right, clip.bottom); }

void startClip(const Clip& clip) {
    setClip(clip);
    if (!GlRenderer::enabled) Rasteriser::prepare();
}

void keepRedrawing(int area) { InterfaceList::rectangleDirty[area] = InterfaceList::rectangleRedraw[area] = true; }

void redrawIfFailed(const Ref<Component>& component) {
    if (Component::loadFailed) InterfaceList::redraw(component);
}

// ---- What the client itself puts in some components ----

void updateDesignButton(Component& c, bool isForMen) {
    static int s_sprite = -1, s_activeSprite = -1;
    if (s_sprite == -1) {
        s_sprite = c.spriteId;
        s_activeSprite = c.activeSpriteId;
    }
    c.spriteId = PlayerAppearance::DEFAULT->gender == isForMen ? s_sprite : s_activeSprite;
}

void turnPlayer(Component& c, int player) {
    c.modelXAngle = 150;
    c.modelYAngle = truncToInt(std::sin((double)client::loop / 40.0) * 256.0) & 0x7FF;
    c.modelType = 5;
    c.modelId = player;
}

void updateContents(Component& c) {
    switch (c.clientCode) {
    case 324: updateDesignButton(c, true); break;
    case 325: updateDesignButton(c, false); break;
    case 327: turnPlayer(c, -1); break;
    case 328: {
        const Player& self = *PlayerList::self;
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
        Fonts::p12Full->renderRight(text, right, y, color, 0);
    };
    line("FPS: " + Text::number(truncToInt(GameShell::framesPerSecond)), YELLOW);
    const int memory = (int)((jvm::runtimeTotalMemory() - jvm::runtimeFreeMemory()) / 1024 / 1024);
    line("RAM: " + Text::number(memory) + " MB", memory > 128 ? RED : YELLOW);
    if (GlRenderer::enabled) {
        const int onCard = (GlCleaner::onCardTexture + GlCleaner::onCardGeometry + GlCleaner::onCard2d) / 1024 / 1024;
        line("GPU: " + Text::number(onCard) + " MB", onCard > 64 ? RED : YELLOW);
    }

    int size = 0, verified = 0, complete = 0;
    for (const auto& provider : client::js5Providers) {
        size += provider->getIndexSize();
        verified += provider->getVerifiedGroups();
        complete += provider->getTotalVerifiedGroups();
    }
    const Text percent = formatNumber(0, true, 2, divide(verified * 10000, size));
    Fonts::p11Full->renderRight("Cache: " + percent + "% (" + Text::number(divide(complete * 100, size)) + "%)", right, y + 15, YELLOW, 0);
}

// Is it a component that is all the client's?
bool drawContents(const Placed& p) {
    enum { GAME = 1337, MINI_MAP = 1338, COMPASS = 1339, WORLD_MAP = 1400, WORLD_MAP_OVERVIEW = 1401, FLAMES = 1402, LOGIN_SCENE = 1403, STATISTICS = 1405, TOOLTIP = 1406 };
    const Ref<Component>& component = p.component;
    switch (component->clientCode) {
    case LOGIN_SCENE:
        if (!GlRenderer::enabled) return false;
    case GAME:
        InterfaceList::gameViewportComponent = component;
        s_hasSceneTooltip = true;
        s_sceneTooltipAt = Point{p.x, p.y};
        GameView::draw(p.x, p.y, component->width, component->height, component->clientCode == LOGIN_SCENE);
        setClip(p.clip);
        return true;
    case MINI_MAP:
        if (!component->buildClickMask()) return true;
        MiniMap::render(p.area, p.y, p.x, component);
        setClip(p.clip);
        if (!MiniMenu::isOpen && p.visible.hasMouse()) MiniMap::addMenuEntries(*component, InterfaceList::mouseX - p.x, InterfaceList::mouseY - p.y);
        return true;
    case COMPASS:
        if (!component->buildClickMask()) return true;
        MiniMap::drawCompass(*component, p.x, p.y);
        InterfaceList::rectangleRedraw[p.area] = true;
        setClip(p.clip);
        return true;
    case WORLD_MAP:
        WorldMap::render(p.x, p.y, component->height, component->width);
        keepRedrawing(p.area);
        setClip(p.clip);
        return true;
    case WORLD_MAP_OVERVIEW:
        WorldMap::drawOverview(p.x, p.y, component->width, component->height);
        keepRedrawing(p.area);
        setClip(p.clip);
        return true;
    case FLAMES:
        if (GlRenderer::enabled) return true;
        Flames::render(p.x, p.y);
        keepRedrawing(p.area);
        return true;
    case STATISTICS:
        keepRedrawing(p.area);
        if (Cheat::displayFps) drawStatistics(p.x + component->width, p.y);
        return true;
    case TOOLTIP:
        s_tooltip = component;
        s_tooltipAt = Point{p.x, p.y};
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
    if (all.length() > 9) return " <col=00ff80>" + all.substring(0, all.length() - 8) + LocalizedText::MILLION_SHORT + " (" + all + ")</col>";
    if (all.length() > 6) return " <col=ffffff>" + all.substring(0, all.length() - 4) + LocalizedText::THOUSAND_SHORT + " (" + all + ")</col>";
    return " <col=ffff00>" + all + "</col>";
}

void drawText(const Placed& p) {
    const Component& c = *p.component;
    const Ref<Font> font = p.component->getFont(Sprites::nameIcons);
    if (font == nullptr) {
        redrawIfFailed(p.component);
        return;
    }
    const bool isActive = OldScripts::isActive(c);
    Text text = isActive && c.activeText.length() > 0 ? c.activeText : c.text;
    int color = colorOf(p, isActive);
    if (c.if3 && c.objId != -1) {
        const Ref<ObjType> item = ObjTypeList::get(c.objId);
        text = item->name == nullptr ? Text("null") : item->name;
        if ((item->stackable == 1 || c.objCount != 1) && c.objCount != -1) text = MiniMenu::COLOR_ITEM_ORANGE + text + "</col> x" + itemCount(c.objCount);
    }
    if (InterfaceList::waitingComponent == p.component) {
        text = LocalizedText::PLEASEWAIT;
        color = c.color;
    }
    if (!c.if3) text = OldScripts::fillIn(c, text);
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
    if (GlRenderer::enabled) {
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
            } else if (c.angle2d != 0 && !GlRenderer::enabled) {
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
    if (!c.if3) sprite = c.getSprite(OldScripts::isActive(c));
    else if (c.objId == -1) sprite = c.getSprite(false);
    else sprite = Inv::getObjectSprite(c.outlineThickness, c.objId, c.objDrawText, c.objCount, c.shadowColor);

    if (sprite == nullptr) redrawIfFailed(p.component);
    else if (!c.if3) sprite->render(p.x, p.y);
    else if (c.spriteTiling) drawTiles(p, sprite);
    else if (c.angle2d != 0) sprite->renderAngled(p.x + c.width / 2, p.y + c.height / 2, c.angle2d, divide(c.width * 4096, sprite->innerWidth));
    else if (p.transparency != 0) sprite->renderAlpha(p.x, p.y, c.width, c.height, p.opacity());
    else if (sprite->innerWidth == c.width && sprite->innerHeight == c.height) sprite->render(p.x, p.y);
    else sprite->renderResized(p.x, p.y, c.width, c.height);
}

Ref<Model> playerModel(const Component& c, const Ref<SeqType>& seq) {
    if (c.modelId == -1) return PlayerAppearance::DEFAULT->getBodyModel(BodyPose());
    // Its lowest bits are who it is, the others are of the name.
    const int id = c.modelId & 0x7FF;
    const Ref<Player> player = PlayerList::players[id == PlayerList::selfId ? 2047 : id];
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
    const Ref<SeqType> seq = seqId == -1 ? Ref<SeqType>() : SeqTypeList::get(seqId);
    if (c.objId != -1) {
        const Ref<ObjType> item = ObjTypeList::get(c.objId)->getCountVariant(c.objCount);
        const Ref<Model> model = item->getModel(c.seqNextFrame, c.seqCycle, seq, 1, c.seqFrame);
        if (model == nullptr) InterfaceList::redraw(p.component);
        else yOffset = -model->getMinY() / 2;
        return model;
    }
    if (c.modelType == 5) return playerModel(c, seq);
    const AnimationFrame frame = seqId == -1 ? AnimationFrame() : AnimationFrame(seq, c.seqFrame, c.seqNextFrame, c.seqCycle);
    const Ref<Model> model = c.getModel(frame, isActive, PlayerList::self->appearance);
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
    int y = (MathUtils::sin[c.modelXAngle] * c.modelZoom) >> 16;
    int z = (MathUtils::cos[c.modelXAngle] * c.modelZoom) >> 16;
    if (c.if3) {
        roll = c.modelYOffset;
        x = c.modelXOffset;
        y += c.modelZOffset + yOffset;
        z += c.modelZOffset;
    }

    if (!GlRenderer::enabled) {
        Rasteriser::setCenter(centerX, centerY);
        if (c.if3 && c.modelOrtho) castRef<SoftwareModel>(model)->drawWithoutPerspective(c.modelYAngle, roll, c.modelXAngle, x, y, z, c.modelZoom);
        else model->draw(c.modelYAngle, roll, c.modelXAngle, x, y, z, -1);
        Rasteriser::resetCenter();
        return;
    }
    if (c.modelOrtho) {
        GlRenderer::setupModelPreview(centerX, centerY, c.modelZoom, c.modelViewAngle, scaleX, scaleY);
    } else {
        GlRenderer::setFullscreenCamera(centerX, centerY, scaleX, scaleY);
        GlRenderer::setDepthBias(c.modelNearClip, (float)c.modelViewAngle * 1.5f);
    }
    GlRenderer::restoreLighting();
    GlRenderer::setDepthTestEnabled(true);
    GlRenderer::setFogEnabled(false);
    Atmosphere::useDefault(Preferences::brightness);
    if (GameView::isDepthUsed) {
        GlRaster::resetClip();
        GlRenderer::clearDepthBuffer();
        setClip(p.clip);
        GameView::isDepthUsed = false;
    }
    if (c.modelTransparent) GlRenderer::disableDepthMask();
    model->draw(c.modelYAngle, roll, c.modelXAngle, x, y, z, -1);
    if (c.modelTransparent) GlRenderer::enableDepthMask();
}

// ---- Older interfaces only: inventories, tooltips and scrollbars ----

// Items held at the edge of a list scroll it.
void scrollWithItem(Component& list, int itemY) {
    const int top = GlRenderer::enabled ? GlRaster::clipTop : SoftwareRaster::clipTop;
    const int bottom = GlRenderer::enabled ? GlRaster::clipBottom : SoftwareRaster::clipBottom;
    const int cycles = GameLoop::undrawnCycles;
    const auto scroll = [&](int amount) {
        list.scrollY += amount;
        InterfaceList::clickedInventoryComponentY -= amount;
        InterfaceList::redraw(Ref<Component>(&list));
    };
    const int above = top - itemY, below = itemY + 32 - bottom;
    if (above > 0 && list.scrollY > 0) scroll(-std::min(std::min(cycles * above / 3, cycles * 10), list.scrollY));
    const int rest = list.scrollMaxV - list.height - list.scrollY;
    if (below > 0 && rest > 0) scroll(std::min(std::min(cycles * below / 3, cycles * 10), rest));
}

void drawHeldItem(const Placed& p, Sprite& sprite, int x, int y) {
    int movedX = Mouse::lastMouseX - InterfaceList::clickedInventoryComponentX;
    int movedY = Mouse::lastMouseY - InterfaceList::clickedInventoryComponentY;
    if (std::abs(movedX) < 5 || InterfaceList::clickedInventoryComponentCycle < 5) movedX = 0;
    if (std::abs(movedY) < 5 || InterfaceList::clickedInventoryComponentCycle < 5) movedY = 0;
    sprite.renderAlpha(x + movedX, y + movedY, 128);
    if (p.scrolled != nullptr) scrollWithItem(*p.scrolled, y + movedY);
}

void drawItem(const Placed& p, int slot, int x, int y) {
    const Component& c = *p.component;
    const bool isHeld = InterfaceList::clickedInventoryComponent == p.component && InterfaceList::mouseOverInventoryObjectIndex == slot;
    if (!p.clip.touches(x, y, 32) && !isHeld) return;
    const bool isSelected = MiniMenu::itemTargetMode == 1 && MiniMenu::selectedObjSlot == slot && c.id == MiniMap::selectedComponentId;
    const Ref<Sprite> sprite = Inv::getObjectSprite(isSelected ? 2 : 1, c.objTypes[slot] - 1, c.objDrawText, c.objCounts[slot], isSelected ? 0 : 0x302020);
    if (Rasteriser::replacedTexture) InterfaceList::rectangleDirty[p.area] = true;
    if (sprite == nullptr) InterfaceList::redraw(p.component);
    else if (isHeld) drawHeldItem(p, *sprite, x, y);
    else if (MiniMenu::pressedInventoryComponent == p.component && MiniMenu::pressedSlotIndex == slot) sprite->renderAlpha(x, y, 128);
    else sprite->render(x, y);
}

void drawInventory(const Placed& p) {
    const int PLACED_SLOTS = 20;  // that may have a place and a background of their own
    Component& c = *p.component;
    for (int slot = 0; slot < c.baseWidth * c.baseHeight; slot++) {
        int x = p.x + slot % c.baseWidth * (c.invMarginX + 32), y = p.y + slot / c.baseWidth * (c.invMarginY + 32);
        if (slot < PLACED_SLOTS) {
            x += c.invOffsetX[slot];
            y += c.invOffsetY[slot];
        }
        if (c.objTypes[slot] > 0) {
            drawItem(p, slot, x, y);
        } else if (c.invSprite != nullptr && slot < PLACED_SLOTS) {
            const Ref<Sprite> background = c.getInvSprite(slot);
            if (background != nullptr) background->render(x, y);
            else redrawIfFailed(p.component);
        }
    }
}

void drawInventoryAsText(const Placed& p) {
    Component& c = *p.component;
    const Ref<Font> font = c.getFont(Sprites::nameIcons);
    if (font == nullptr) {
        redrawIfFailed(p.component);
        return;
    }
    const int shadow = c.shadowed ? 0 : -1;
    for (int slot = 0; slot < c.baseWidth * c.baseHeight; slot++) {
        if (c.objTypes[slot] <= 0) continue;
        const Ref<ObjType> item = ObjTypeList::get(c.objTypes[slot] - 1);
        Text text = MiniMenu::COLOR_ITEM_ORANGE + item->name + "</col>";
        if (item->stackable == 1 || c.objCounts[slot] != 1) text = text + " x" + itemCount(c.objCounts[slot]);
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
    Font& font = *Fonts::p12Full;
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
    Sprites::scrollbars[0]->renderTransparent(x, y);
    Sprites::scrollbars[1]->renderTransparent(x, y + c.height - 16);
    const int size = std::max(divide(c.height * (c.height - 32), c.scrollMaxV), 8);
    const int top = y + 16 + divide(c.scrollY * (c.height - size - 32), c.scrollMaxV - c.height);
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

void drawLayer(const Components& components, int layer, const Clip& clip, int x, int y, int area);

void drawChildren(const Placed& p, const Components& siblings) {
    Component& c = *p.component;
    const Clip& visible = p.visible;
    const int x = p.x - c.scrollX, y = p.y - c.scrollY;
    drawLayer(siblings, c.id, visible, x, y, p.area);
    if (c.createdComponents != nullptr) drawLayer(c.createdComponents, c.id, visible, x, y, p.area);

    const Ref<ComponentPointer> opened = InterfaceList::openInterfaces->get(c.id);
    if (opened != nullptr) {
        const bool isWindow = opened->type == 0;
        if (isWindow) {
            if (!MiniMenu::isOpen && visible.hasMouse() && !Cheat::qaOpTest) MiniMenu::clear();
            PadFocus::cover(visible.left, visible.top, visible.right, visible.bottom);
            PadFocus::window(true);
        }
        drawInterface(opened->interfaceId, visible, p.x, p.y, p.area);
        if (isWindow) PadFocus::window(false);
    }
    startClip(p.clip);
}

void addToMenu(const Placed& p) {
    const Component& c = *p.component;
    const Clip& visible = p.visible;
    const bool isCover = c.type == 0 && c.noClickThrough;
    if (isCover) PadFocus::cover(visible.left, visible.top, visible.right, visible.bottom);
    PadFocus::found(p.component, p.x, p.y, visible.left, visible.top, visible.right, visible.bottom);
    if (MiniMenu::isOpen || !visible.hasMouse()) return;
    if (isCover && !Cheat::qaOpTest) MiniMenu::clear();
    MiniMenu::addComponentEntries(InterfaceList::mouseY - p.y, InterfaceList::mouseX - p.x, p.component);
}

void drawPlaced(const Placed& p, const Components& siblings) {
    enum { LAYER, UNUSED, INVENTORY, RECTANGLE, TEXT, SPRITE, MODEL, INVENTORY_AS_TEXT, TOOLTIP, LINE };
    Component& c = *p.component;
    if (c.clientCode != 0 && drawContents(p)) return;
    addToMenu(p);
    if (c.type == LAYER) {
        if (!c.if3) {
            if (InterfaceList::isHidden(p.component) && !p.isHovered()) return;
            c.scrollY = std::max(std::min(c.scrollY, c.scrollMaxV - c.height), 0);
        }
        drawChildren(p, siblings);
    }

    if (!InterfaceList::rectangleDirtySnapshot[p.area] && Cheat::rectDebug <= 1) return;
    switch (c.type) {
    case LAYER:
        if (!c.if3 && c.scrollMaxV > c.height) drawScrollbar(c, p.x + c.width, p.y);
        break;
    case INVENTORY: drawInventory(p); break;
    case RECTANGLE: drawRectangle(p); break;
    case TEXT: drawText(p); break;
    case SPRITE: drawSprite(p); break;
    case MODEL: drawModel(p); break;
    case INVENTORY_AS_TEXT: drawInventoryAsText(p); break;
    case TOOLTIP:
        if (InterfaceList::tooltipComponent == p.component && InterfaceList::tooltipTimer == InterfaceList::TOOLTIP_DELAY) drawTooltipOf(p);
        break;
    case LINE: drawLine(p); break;
    }
}

// The components that are in another, or -1 for those that are in none. area: of the screen, -1 if each is one.
void drawLayer(const Components& components, int layer, const Clip& clip, int x, int y, int area) {
    enum { INVENTORY = 2, LINE = 9 };
    startClip(clip);
    for (const Ref<Component>& component : components) {
        const bool isDragged = component != nullptr && component == Dragging::component;
        if (component == nullptr || (component->overlayer != layer && !(layer == NO_LAYER && isDragged))) continue;
        Component& c = *component;
        c.rectangleLoop = client::loop;
        c.rectangle = area != -1 ? area : InterfaceList::addRectangle(x + c.x, y + c.y, c.width, c.height);
        if (c.if3 && InterfaceList::isHidden(component)) continue;
        if (c.clientCode > 0) updateContents(c);

        const int parent = layer & 0xFFFF;
        Component* const scrolled = layer != -1 && parent < components.length() ? components[parent].get() : nullptr;
        Placed placed{component, x + c.x, y + c.y, clip, clip, c.rectangle, c.alpha, scrolled};
        if (Cheat::qaOpTest && placed.transparency > 127 && (c.type == 0 || InterfaceList::getServerActiveProperties(component)->events != 0)) placed.transparency = 127;
        if (isDragged) {
            if (layer != NO_LAYER && !c.dragRenderBehavior) {
                s_dragged.components = components;
                s_dragged.x = x;
                s_dragged.y = y;
                continue;
            }
            if (Dragging::hasMoved && Dragging::isAreaFound()) {
                const Dragging::Point at = Dragging::position();
                placed.x = at.x;
                placed.y = at.y;
            }
            if (!c.dragRenderBehavior) placed.transparency = 128;
        }
        if (c.type != INVENTORY) {
            const int edge = c.type == LINE ? 1 : 0;
            placed.visible = clip.with(Clip{placed.x, placed.y, placed.x + c.width + edge, placed.y + c.height + edge});
        }
        if (!c.if3 || !placed.visible.isEmpty()) drawPlaced(placed, components);
    }
}

void drawInterface(int id, const Clip& clip, int x, int y, int area) {
    if (InterfaceList::load(id)) {
        drawLayer(InterfaceList::components[id], -1, clip, x, y, area);
    } else if (area == -1) {
        std::fill(InterfaceList::rectangleDirty.begin(), InterfaceList::rectangleDirty.end(), true);
    } else {
        InterfaceList::rectangleDirty[area] = true;
    }
}

} // namespace

void InterfaceDrawing::draw() {
    for (int i = 0; i < InterfaceList::rectangles; i++) {
        if (InterfaceList::rectangleDirty[i]) InterfaceList::rectangleRedraw[i] = true;
        InterfaceList::rectangleDirtySnapshot[i] = InterfaceList::rectangleDirty[i];
        InterfaceList::rectangleDirty[i] = false;
    }
    s_tooltip = nullptr;
    s_hasSceneTooltip = false;
    InterfaceList::mouseOverInventoryInterface = nullptr;
    InterfaceList::currentRenderLoop = client::loop;
    if (GlRenderer::enabled) GameView::isDepthUsed = true;
    if (InterfaceList::topLevelInterface == -1) return;

    InterfaceList::rectangles = 0;
    const Clip screen{0, 0, GameShell::canvasWidth, GameShell::canvasHeight};
    s_dragged.components = nullptr;
    PadFocus::begin();
    drawInterface(InterfaceList::topLevelInterface, screen, 0, 0, -1);
    if (s_dragged.components != nullptr) {
        drawLayer(s_dragged.components, NO_LAYER, screen, s_dragged.x, s_dragged.y, Dragging::area->rectangle);
        s_dragged.components = nullptr;
    }
    PadFocus::end();
    Raster::resetClip();
}

void InterfaceDrawing::drawTooltip() {
    if (s_tooltip != nullptr) MiniMenu::renderTooltip(s_tooltip, s_tooltipAt.y, s_tooltipAt.x);
    else if (s_hasSceneTooltip) MiniMenu::renderTooltip(nullptr, s_sceneTooltipAt.y, s_sceneTooltipAt.x);
}

} // namespace rt4
