#include "ui/CameraKeys.h"
#include "ui/InterfaceDrawing.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <vector>

#include "cache/Js5CachedResourceProvider.h"
#include "client/Archives.h"
#include "client/GameLoop.h"
#include "client/GameShell.h"
#include "client/MemoryMeter.h"
#include "client/Client.h"
#include "config/ConsoleProfile.h"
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
#include "core/MemoryUse.h"
#include "core/StringUtils.h"
#include "gamepad/PadFocus.h"
#include "graphics/ChipPainter.h"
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
#include "graphics/SoftwareSprite.h"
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
#include "ui/LayerParts.h"
#include "ui/MenuEntries.h"
#include "ui/MiniMap.h"
#include "ui/MiniMenu.h"
#include "ui/NativeLayout.h"
#include "ui/Mouse.h"
#include "ui/Selection.h"
#include "ui/WorldMap.h"
#include "ui/WorldMapMarkers.h"
#include "ui/InterfaceInput.h"
#include "ui/ScreenAreas.h"
#include "ui/TitleScreen.h"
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
    bool hasMouse(Client& client) const {
        return client.interfaceInput.mouseX >= left && client.interfaceInput.mouseX < right && client.interfaceInput.mouseY >= top && client.interfaceInput.mouseY < bottom;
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
    bool isHovered(Client& client) const { return client.interfaceInput.hovered == component; }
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

void drawInterface(Client& client, Hidden& my, int id, const Clip& clip, int x, int y, int area);

void setClip(Client& client, const Clip& clip) { Raster::setClip(client, clip.left, clip.top, clip.right, clip.bottom); }

void startClip(Client& client, const Clip& clip) {
    setClip(client, clip);
    if (!client.gl.enabled) client.rasteriser.prepare();
}

void keepRedrawing(Client& client, int area) { client.screenAreas.all[area].isStale = client.screenAreas.all[area].isChanged = true; }

void redrawIfFailed(Client& client, const Ref<Component>& component) {
    if (client.componentAssets.loadFailed) client.interfaces.redraw(*component);
}

// ---- What the client itself puts in some components ----

void updateDesignButton(Client& client, Component& c, bool isForMen) {
    InterfaceDrawing& drawing = client.interfaceDrawing;
    if (drawing.designSprite == -1) {
        drawing.designSprite = c.spriteId;
        drawing.activeDesignSprite = c.older->activeSpriteId;
    }
    c.spriteId = client.user.defaultAppearance->gender == isForMen ? drawing.designSprite : drawing.activeDesignSprite;
}

void turnPlayer(Client& client, Component& c, int player) {
    c.model.set(&Component::ModelView::xAngle, 150);
    c.model.set(&Component::ModelView::yAngle, truncToInt(std::sin((double)client.cycle / 40.0) * 256.0) & 0x7FF);
    c.model.set(&Component::ModelView::kind, Component::OWN_BODY);
    c.model.set(&Component::ModelView::id, player);
}

void updateContents(Client& client, Component& c) {
    switch (c.clientCode) {
    case 324: updateDesignButton(client, c, true); break;
    case 325: updateDesignButton(client, c, false); break;
    case 327: turnPlayer(client, c, -1); break;
    case 328: {
        const Player& self = *client.players.self;
        if (self.username == nullptr) {
            c.model.set(&Component::ModelView::id, 0);
            break;
        }
        turnPlayer(client, c, ((int)self.username.toBase37() << 11) + 2047);
        c.model.set(&Component::ModelView::seqId, self.movement.id);
        c.model.set(&Component::ModelView::seqFrame, self.movement.frame);
        c.model.set(&Component::ModelView::seqNextFrame, self.movement.nextFrame);
        c.model.set(&Component::ModelView::seqCycle, 0);
        break;
    }
    }
}

void drawStatistics(Client& client, int right, int y) {
    const auto line = [&](const Text& text, int color) {
        y += 15;
        client.fonts.p12Full->renderRight(client, text, right, y, color, 0);
    };
    line("FPS: " + Text::number(truncToInt(client.framesPerSecond)), YELLOW);
    if (MemoryUse::isCounted()) {  // not in the original
        const MemoryMeter::Use use = client.memoryMeter.now();
        const auto show = [&](const char* name, int64_t bytes) { line(name + Text::number((int)(bytes >> 20)) + " MB", bytes > MemoryMeter::room() ? RED : YELLOW); };
        show("Own: ", use.own);
        show("GPU: ", use.total() - use.own);
        show("All: ", use.total());
        show("Peak: ", client.memoryMeter.peak);
        show("Room: ", MemoryMeter::room());
        return;
    }
    const int memory = GameShell::USED_MEMORY / 1024 / 1024;
    line("RAM: " + Text::number(memory) + " MB", memory > 128 ? RED : YELLOW);
    if (client.gl.enabled) {
        const int onCard = (client.glCleaner.onCardTexture + client.glCleaner.onCardGeometry + client.glCleaner.onCard2d) / 1024 / 1024;
        line("GPU: " + Text::number(onCard) + " MB", onCard > 64 ? RED : YELLOW);
    }

    int size = 0, verified = 0, complete = 0;
    for (const auto& provider : client.archives.providers) {
        size += provider->getIndexSize();
        verified += provider->getVerifiedGroups();
        complete += provider->getTotalVerifiedGroups();
    }
    const Text percent = formatNumber(0, true, 2, divide(verified * 10000, size));
    client.fonts.p11Full->renderRight(client, "Cache: " + percent + "% (" + Text::number(divide(complete * 100, size)) + "%)", right, y + 15, YELLOW, 0);
}

// Is it a component that is all the client's?
bool drawContents(Client& client, Hidden& my, const Placed& p) {
    const Ref<Component>& component = p.component;
    switch (component->clientCode) {
    case Component::LOGIN_SCENE:
        if (!TitleScreen::hasScene(client)) return false;
        if (ConsoleProfile::hasLoginScene() && client.titleScreen.hasWideForm()) {
            client.raster.fillRect(p.x, p.y, component->width, component->height, 0);
            return true;
        }
    case Component::GAME:
        client.interfaces.gameViewportComponent = component;
        my.hasSceneTooltip = true;
        my.sceneTooltipAt = Point{p.x, p.y};
        client.gameView.draw(p.x, p.y, component->width, component->height, component->clientCode == Component::LOGIN_SCENE);
        setClip(client, p.clip);
        return true;
    case Component::MINI_MAP:
        if (!component->buildClickMask(client)) return true;
        client.miniMap.draw(*component, p.x, p.y);
        client.screenAreas.all[p.area].isChanged = true;
        setClip(client, p.clip);
        if (!client.miniMenu.isOpen && p.visible.hasMouse(client)) client.miniMap.addMenuEntries(*component, client.interfaceInput.mouseX - p.x, client.interfaceInput.mouseY - p.y);
        return true;
    case Component::COMPASS:
        if (!component->buildClickMask(client)) return true;
        client.miniMap.drawCompass(*component, p.x, p.y);
        client.screenAreas.all[p.area].isChanged = true;
        setClip(client, p.clip);
        return true;
    case Component::WORLD_MAP:
        client.worldMap.draw(p.x, p.y, component->width, component->height);
        keepRedrawing(client, p.area);
        setClip(client, p.clip);
        return true;
    case Component::WORLD_MAP_OVERVIEW:
        client.worldMap.drawOverview(p.x, p.y, component->width, component->height);
        keepRedrawing(client, p.area);
        setClip(client, p.clip);
        return true;
    case Component::FLAMES:
        if (TitleScreen::hasScene(client)) return true;
        client.flames.render(p.x, p.y);
        keepRedrawing(client, p.area);
        return true;
    case Component::STATISTICS:
        keepRedrawing(client, p.area);
        if (client.cheats.displayFps) drawStatistics(client, p.x + component->width, p.y);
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

int colorOf(Client& client, const Placed& p, bool isActive) {
    const Component& c = *p.component;
    const int hovered = isActive ? c.older->activeOverColor : c.older->overColor;
    if (p.isHovered(client) && hovered != 0) return hovered;
    return isActive ? c.older->activeColor : c.color;
}

void drawRectangle(Client& client, const Placed& p) {
    const Component& c = *p.component;
    const int color = colorOf(client, p, OldScripts::isActive(client, c));
    if (p.transparency == 0) {
        if (c.filled) Raster::fillRect(client, p.x, p.y, c.width, c.height, color);
        else Raster::drawRect(client, p.x, p.y, c.width, c.height, color);
    } else {
        if (c.filled) Raster::fillRectAlpha(client, p.x, p.y, c.width, c.height, color, p.opacity());
        else Raster::drawRectAlpha(client, p.x, p.y, c.width, c.height, color, p.opacity());
    }
}

void drawLine(Client& client, const Placed& p) {
    const Component& c = *p.component;
    int from = p.y, to = p.y + c.height;
    if (c.look->lineFlipped) std::swap(from, to);
    if (c.look->lineWidth == 1) Raster::drawLine(client, p.x, from, p.x + c.width, to, c.color);
    else Raster::drawThickLine(client, p.x, from, p.x + c.width, to, c.color, c.look->lineWidth);
}

// Millions are green, thousands white.
Text itemCount(int count) {
    Text all = Text::number(count);
    for (int i = all.length() - 3; i > 0; i -= 3) all = all.substring(0, i) + "," + all.substring(i);
    if (all.length() > 9) return " <col=00ff80>" + all.substring(0, all.length() - 8) + LocalizedText::of(Phrase::MILLION_SHORT) + " (" + all + ")</col>";
    if (all.length() > 6) return " <col=ffffff>" + all.substring(0, all.length() - 4) + LocalizedText::of(Phrase::THOUSAND_SHORT) + " (" + all + ")</col>";
    return " <col=ffff00>" + all + "</col>";
}

void drawText(Client& client, const Placed& p) {
    const Component& c = *p.component;
    const Ref<Font> font = p.component->getFont(client, client.sprites.nameIcons);
    if (font == nullptr) {
        redrawIfFailed(client, p.component);
        return;
    }
    const bool isActive = OldScripts::isActive(client, c);
    Text text = isActive && c.older->activeText.length() > 0 ? c.older->activeText : client.cameraKeys.shown(c, c.text);
    int color = colorOf(client, p, isActive);
    if (c.isNewer && c.objId != -1) {
        const Ref<ObjType> item = client.objTypes.get(c.objId);
        text = item->name == nullptr ? Text("null") : item->name;
        if ((item->stackable == 1 || c.objCount != 1) && c.objCount != -1) text = MiniMenu::ITEM_COLOR + text + "</col> x" + itemCount(c.objCount);
    }
    if (client.interfaces.waitingComponent == p.component) {
        text = LocalizedText::of(Phrase::PLEASEWAIT);
        color = c.color;
    }
    if (!c.isNewer) text = OldScripts::fillIn(client, c, text);
    const bool isTooLong = ConsoleProfile::isNative() && NativeLayout::isChatLine(c) && font->getStringWidth(text) > c.width;  // not in the original
    (isTooLong ? client.fonts.p11Full : font)->renderParagraph(client, text, p.x, p.y + (isTooLong ? 2 : 0), c.width, c.height, color, c.shadowed ? 0 : -1, c.halign, c.valign, c.vpadding);
}

void drawTiles(Client& client, const Placed& p, const Ref<Sprite>& sprite) {
    const Component& c = *p.component;
    const int width = sprite->innerWidth, height = sprite->innerHeight;
    const int across = divide(c.width + width - 1, width), down = divide(c.height + height - 1, height);
    Raster::shrinkClip(client, p.x, p.y, p.x + c.width, p.y + c.height);

    // The card repeats a texture by itself if its size is a power of 2.
    int acrossAtOnce = 1, downAtOnce = 1;
    Ref<GlSprite> repeated;
    if (client.gl.enabled) {
        const bool repeatsAcross = ints::isPowerOf2(sprite->width), repeatsDown = ints::isPowerOf2(sprite->height);
        if (repeatsAcross) acrossAtOnce = across;
        if (repeatsDown) downAtOnce = down;
        if (repeatsAcross || repeatsDown) repeated = castRef<GlSprite>(sprite);
    }
    for (int i = 0; i < across; i += acrossAtOnce) {
        for (int j = 0; j < down; j += downAtOnce) {
            const int x = p.x + i * width, y = p.y + j * height;
            if (repeated != nullptr) {
                if (p.transparency == 0) repeated->renderTiled(client, x, y, acrossAtOnce, downAtOnce);
                else repeated->renderTiledAlpha(client, x, y, p.opacity(), acrossAtOnce, downAtOnce);
            } else if (c.look->angle2d != 0 && !client.gl.enabled) {
                sprite->renderAngled(client, x + width / 2, y + height / 2, c.look->angle2d, 4096);
            } else if (p.transparency == 0) {
                sprite->render(client, x, y);
            } else {
                sprite->renderAlpha(client, x, y, p.opacity());
            }
        }
    }
    setClip(client, p.clip);
}

void drawSprite(Client& client, const Placed& p) {
    Component& c = *p.component;
    Ref<Sprite> sprite;
    if (!c.isNewer) sprite = c.getSprite(client, OldScripts::isActive(client, c));
    else if (c.objId == -1) sprite = c.getSprite(client, false);
    else sprite = ObjPicture::get(client, c.look->outlineThickness, c.objId, c.objDrawText, c.objCount, c.look->shadowColor);

    if (sprite == nullptr) redrawIfFailed(client, p.component);
    else if (!c.isNewer) sprite->render(client, p.x, p.y);
    else if (c.isTiled) drawTiles(client, p, sprite);
    else if (c.look->angle2d != 0) sprite->renderAngled(client, p.x + c.width / 2, p.y + c.height / 2, c.look->angle2d, divide(c.width * 4096, sprite->innerWidth));
    else if (p.transparency != 0) sprite->renderAlpha(client, p.x, p.y, c.width, c.height, p.opacity());
    else if (sprite->innerWidth == c.width && sprite->innerHeight == c.height) sprite->render(client, p.x, p.y);
    else sprite->renderResized(client, p.x, p.y, c.width, c.height);
}

Ref<Model> playerModel(Client& client, const Component& c, const Ref<SeqType>& seq) {
    if (c.model->id == -1) return client.user.defaultAppearance->getBodyModel(client, BodyPose());
    // Its lowest bits are who it is, the others are of the name.
    const int id = c.model->id & 0x7FF;
    const Ref<Player> player = client.players.players.at(id == client.players.selfId ? 2047 : id);
    if (player == nullptr || (int)player->username.toBase37() << 11 != (c.model->id & ~0x7FF)) return nullptr;
    BodyPose pose;
    pose.action = AnimationFrame(seq, c.model->seqFrame, -1, 0);
    return player->appearance->getBodyModel(client, pose);
}

// yOffset: how far to move it down
Ref<Model> modelOf(Client& client, const Placed& p, int& yOffset) {
    Component& c = *p.component;
    const bool isActive = OldScripts::isActive(client, c);
    const int seqId = isActive ? c.model->activeSeqId : c.model->seqId;
    const Ref<SeqType> seq = seqId == -1 ? Ref<SeqType>() : client.seqTypes.get(seqId);
    if (c.objId != -1) {
        const Ref<ObjType> item = client.objTypes.get(c.objId)->getCountVariant(client, c.objCount);
        const Ref<Model> model = item->getModel(client, c.model->seqNextFrame, c.model->seqCycle, seq, 1, c.model->seqFrame);
        if (model == nullptr) client.interfaces.redraw(*p.component);
        else yOffset = -model->getMinY() / 2;
        return model;
    }
    if (c.model->kind == Component::OWN_BODY) return playerModel(client, c, seq);
    const AnimationFrame frame = seqId == -1 ? AnimationFrame() : AnimationFrame(seq, c.model->seqFrame, c.model->seqNextFrame, c.model->seqCycle);
    const Ref<Model> model = c.getModel(client, frame, isActive, client.players.self->appearance);
    if (model == nullptr) redrawIfFailed(client, p.component);
    return model;
}

void drawModel(Client& client, const Placed& p) {
    int yOffset = 0;
    const Ref<Model> model = modelOf(client, p, yOffset);
    if (model == nullptr) return;

    const Component& c = *p.component;
    const int scaleX = c.model->viewportWidth > 0 ? divide(c.width << 8, c.model->viewportWidth) : 256;
    const int scaleY = c.model->viewportHeight > 0 ? divide(c.height << 8, c.model->viewportHeight) : 256;
    const int centerX = p.x + c.width / 2 + ((scaleX * c.model->originX) >> 8);
    const int centerY = p.y + c.height / 2 + ((scaleY * c.model->originY) >> 8);
    int roll = 0, x = 0;
    int y = (Wrapping(MathUtils::sin.at(c.model->xAngle)) * c.model->zoom) >> 16;
    int z = (Wrapping(MathUtils::cos.at(c.model->xAngle)) * c.model->zoom) >> 16;
    if (c.isNewer) {
        roll = c.model->yOffset;
        x = c.model->xOffset;
        y += c.model->zOffset + yOffset;
        z += c.model->zOffset;
    }

    if (!client.gl.enabled) {
        // Not in the original: a graphics chip gets it as a picture, as large as what is shown of it.
        ChipPainter* const chip = client.raster.chip();
        const int left = client.raster.clipLeft, top = client.raster.clipTop, width = client.raster.clipRight - left, height = client.raster.clipBottom - top;
        if (chip != nullptr && (width <= 0 || height <= 0)) return;
        Ref<SoftwareSprite> drawn;
        {
            const SoftwareRaster::SavedTarget saved(client.raster);
            if (chip != nullptr) {
                drawn = makeRef<SoftwareSprite>(width, height);
                drawn->makeTarget(client);
                client.rasteriser.prepare();
            }
            client.rasteriser.setCenter(chip == nullptr ? centerX : centerX - left, chip == nullptr ? centerY : centerY - top);
            if (c.isNewer && c.model->isOrtho) castRef<SoftwareModel>(model)->drawWithoutPerspective(client, c.model->yAngle, roll, c.model->xAngle, x, y, z, c.model->zoom);
            else model->draw(client, c.model->yAngle, roll, c.model->xAngle, x, y, z, -1);
            client.rasteriser.resetCenter();
        }
        if (drawn != nullptr) {
            drawn = drawn->withoutEdges();
            if (drawn != nullptr) {
                drawn->isBrief = true;
                drawn->render(client, left, top);
            }
            client.rasteriser.prepare();
        }
        return;
    }
    if (c.model->isOrtho) {
        client.gl.setupModelPreview(centerX, centerY, c.model->zoom, c.model->viewAngle, scaleX, scaleY);
    } else {
        client.gl.setFullscreenCamera(centerX, centerY, scaleX, scaleY);
        client.gl.setDepthBias(c.model->nearClip, (float)c.model->viewAngle * 1.5f);
    }
    client.gl.restoreLighting();
    client.gl.setDepthTestEnabled(true);
    client.gl.setFogEnabled(false);
    client.atmosphere.useDefault(client.preferences.brightness);
    if (client.gameView.isDepthUsed) {
        client.glRaster.resetClip();
        client.gl.clearDepthBuffer();
        setClip(client, p.clip);
        client.gameView.isDepthUsed = false;
    }
    if (c.model->isTransparent) client.gl.disableDepthMask();
    model->draw(client, c.model->yAngle, roll, c.model->xAngle, x, y, z, -1);
    if (c.model->isTransparent) client.gl.enableDepthMask();
}

// ---- Older interfaces only: inventories, tooltips and scrollbars ----

// Items held at the edge of a list scroll it.
void scrollWithItem(Client& client, Component& list, int itemY) {
    const int top = client.gl.enabled ? client.glRaster.clipTop : client.raster.clipTop;
    const int bottom = client.gl.enabled ? client.glRaster.clipBottom : client.raster.clipBottom;
    const int cycles = client.gameLoop.undrawnCycles;
    const auto scroll = [&](int amount) {
        list.scrollY += amount;
        client.heldItem.grabY -= amount;
        client.interfaces.redraw(list);
    };
    const int above = top - itemY, below = itemY + 32 - bottom;
    if (above > 0 && list.scrollY > 0) scroll(-std::min(std::min(cycles * above / 3, cycles * 10), list.scrollY));
    const int rest = list.contentHeight - list.height - list.scrollY;
    if (below > 0 && rest > 0) scroll(std::min(std::min(cycles * below / 3, cycles * 10), rest));
}

void drawHeldItem(Client& client, const Placed& p, Sprite& sprite, int x, int y) {
    int movedX = client.mouse.lastMouseX - client.heldItem.grabX;
    int movedY = client.mouse.lastMouseY - client.heldItem.grabY;
    if (std::abs(movedX) < 5 || client.heldItem.cycles < 5) movedX = 0;
    if (std::abs(movedY) < 5 || client.heldItem.cycles < 5) movedY = 0;
    sprite.renderAlpha(client, x + movedX, y + movedY, 128);
    if (p.scrolled != nullptr) scrollWithItem(client, *p.scrolled, y + movedY);
}

void drawItem(Client& client, const Placed& p, int slot, int x, int y) {
    const Component& c = *p.component;
    const bool isHeld = client.heldItem.isHeld(c, slot);
    if (!p.clip.touches(x, y, 32) && !isHeld) return;
    const bool isSelected = client.selection.kind == Selection::ITEM && client.selection.itemSlot == slot && client.selection.inventoryId == c.id;
    const Ref<Sprite> sprite = ObjPicture::get(client, isSelected ? ObjPicture::WHITE : ObjPicture::BLACK, c.items->objTypes.at(slot) - 1, c.objDrawText, c.items->objCounts.at(slot), isSelected ? 0 : 0x302020);
    if (client.rasteriser.replacedTexture) client.screenAreas.all[p.area].isStale = true;
    if (sprite == nullptr) client.interfaces.redraw(*p.component);
    else if (isHeld) drawHeldItem(client, p, *sprite, x, y);
    else if (client.heldItem.isPressed(c, slot)) sprite->renderAlpha(client, x, y, 128);
    else sprite->render(client, x, y);
}

void drawInventory(Client& client, const Placed& p) {
    const int WITH_BACKGROUND = 20;
    Component& c = *p.component;
    for (int slot = 0; slot < c.baseWidth * c.baseHeight; slot++) {
        const Component::Point corner = c.slotPosition(slot);
        const int x = p.x + corner.x, y = p.y + corner.y;
        if (c.items->objTypes.at(slot) > 0) {
            drawItem(client, p, slot, x, y);
        } else if (!c.items->sprites.empty() && slot < WITH_BACKGROUND) {
            const Ref<Sprite> background = c.getInvSprite(client, slot);
            if (background != nullptr) background->render(client, x, y);
            else redrawIfFailed(client, p.component);
        }
    }
}

void drawInventoryAsText(Client& client, const Placed& p) {
    Component& c = *p.component;
    const Ref<Font> font = c.getFont(client, client.sprites.nameIcons);
    if (font == nullptr) {
        redrawIfFailed(client, p.component);
        return;
    }
    const int shadow = c.shadowed ? 0 : -1;
    for (int slot = 0; slot < c.baseWidth * c.baseHeight; slot++) {
        if (c.items->objTypes.at(slot) <= 0) continue;
        const Ref<ObjType> item = client.objTypes.get(c.items->objTypes.at(slot) - 1);
        Text text = MiniMenu::ITEM_COLOR + item->name + "</col>";
        if (item->stackable == 1 || c.items->objCounts.at(slot) != 1) text = text + " x" + itemCount(c.items->objCounts.at(slot));
        const int x = p.x + slot % c.baseWidth * (c.items->marginX + 115), y = p.y + slot / c.baseWidth * (c.items->marginY + 12);
        if (c.halign == 0) font->renderLeft(client, text, x, y, c.color, shadow);
        else if (c.halign == 1) font->renderCenter(client, text, x + 57, y, c.color, shadow);
        else font->renderRight(client, text, x + 114, y, c.color, shadow);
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
void drawTooltipOf(Client& client, const Placed& p) {
    const Component& c = *p.component;
    Font& font = *client.fonts.p12Full;
    const std::vector<Text> lines = linesOf(OldScripts::fillIn(client, c, c.text));
    int width = 0;
    for (const Text& line : lines) width = std::max(width, font.getStringWidth(line));
    width += 6;
    const int height = (int)lines.size() * (font.lineHeight + 1) + 7;

    const int x = std::min(std::max(p.x + c.width - width - 5, p.x + 5), p.clip.right - width);
    int y = std::min(p.y + c.height + 5, p.clip.bottom - height);
    Raster::fillRect(client, x, y, width, height, 0xFFFFA0);
    Raster::drawRect(client, x, y, width, height, 0);
    y += font.lineHeight + 2;
    for (const Text& line : lines) {
        font.renderLeft(client, line, x + 3, y, 0, -1);
        y += font.lineHeight + 1;
    }
}

void drawScrollbar(Client& client, const Component& c, int x, int y) {
    const int TRACK = 0x23201B, THUMB = 0x4D4233, LIGHT = 0x766654, DARK = 0x332D25;
    client.sprites.scrollbars[0]->renderTransparent(client, x, y);
    client.sprites.scrollbars[1]->renderTransparent(client, x, y + c.height - 16);
    const int size = std::max(divide(c.height * (c.height - 32), c.contentHeight), 8);
    const int top = y + 16 + divide(c.scrollY * (c.height - size - 32), c.contentHeight - c.height);
    Raster::fillRect(client, x, y + 16, 16, c.height - 32, TRACK);
    Raster::fillRect(client, x, top, 16, size, THUMB);
    Raster::drawVerticalLine(client, x, top, size, LIGHT);
    Raster::drawVerticalLine(client, x + 1, top, size, LIGHT);
    Raster::drawHorizontalLine(client, x, top, 16, LIGHT);
    Raster::drawHorizontalLine(client, x, top + 1, 16, LIGHT);
    Raster::drawVerticalLine(client, x + 15, top, size, DARK);
    Raster::drawVerticalLine(client, x + 14, top + 1, size - 1, DARK);
    Raster::drawHorizontalLine(client, x, top + size - 1, 16, DARK);
    Raster::drawHorizontalLine(client, x + 1, top + size - 2, 15, DARK);
}

// ---- All of them ----

void drawLayer(Client& client, Hidden& my, const Components& components, int layer, const Clip& clip, int x, int y, int area);

void drawChildren(Client& client, Hidden& my, const Placed& p, const Components& siblings) {
    Component& c = *p.component;
    const Clip& visible = p.visible;
    const int x = p.x - c.scrollX, y = p.y - c.scrollY;
    drawLayer(client, my, siblings, c.id, visible, x, y, p.area);
    if (c.children != nullptr) drawLayer(client, my, c.children, c.id, visible, x, y, p.area);

    const OpenInterface* const opened = client.interfaces.openInterfaces.get(c.id);
    if (opened != nullptr) {
        const bool isWindow = opened->type == 0;
        if (isWindow) {
            if (!client.miniMenu.isOpen && visible.hasMouse(client) && !client.cheats.qaOpTest) client.miniMenu.clear();
            client.padFocus.cover(visible.left, visible.top, visible.right, visible.bottom);
            client.padFocus.enterWindow({visible.left, visible.top, visible.right, visible.bottom});
        }
        drawInterface(client, my, opened->interfaceId, visible, p.x, p.y, p.area);
        if (isWindow) client.padFocus.leaveWindow();
    }
    startClip(client, p.clip);
}

void addToMenu(Client& client, const Placed& p) {
    const Component& c = *p.component;
    const Clip& visible = p.visible;
    const bool isCover = c.type == Component::LAYER && c.blocksMouse;
    if (isCover) client.padFocus.cover(visible.left, visible.top, visible.right, visible.bottom);
    client.padFocus.found(p.component, p.x, p.y, visible.left, visible.top, visible.right, visible.bottom);
    if (client.miniMenu.isOpen || !visible.hasMouse(client)) return;
    if (isCover && !client.cheats.qaOpTest) client.miniMenu.clear();
    MenuEntries::addComponent(client, c, client.interfaceInput.mouseX - p.x, client.interfaceInput.mouseY - p.y);
}

void drawPlaced(Client& client, Hidden& my, const Placed& p, const Components& siblings) {
    Component& c = *p.component;
    if (c.clientCode != 0 && drawContents(client, my, p)) return;
    addToMenu(client, p);
    if (c.type == Component::LAYER) {
        if (!c.isNewer) {
            if (client.interfaces.isHidden(*p.component) && !p.isHovered(client)) return;
            c.scrollY = std::max(std::min(c.scrollY, c.contentHeight - c.height), 0);
        }
        drawChildren(client, my, p, siblings);
    }

    if (!client.screenAreas.all[p.area].isDrawn && client.cheats.rectDebug <= 1) return;
    switch (c.type) {
    case Component::LAYER:
        if (!c.isNewer && c.contentHeight > c.height) drawScrollbar(client, c, p.x + c.width, p.y);
        break;
    case Component::INVENTORY: drawInventory(client, p); break;
    case Component::RECTANGLE: drawRectangle(client, p); break;
    case Component::TEXT: drawText(client, p); break;
    case Component::SPRITE: drawSprite(client, p); break;
    case Component::MODEL: drawModel(client, p); break;
    case Component::INVENTORY_AS_TEXT: drawInventoryAsText(client, p); break;
    case Component::TOOLTIP:
        if (client.interfaceInput.tooltipOf == p.component && client.interfaceInput.isTooltipShown()) drawTooltipOf(client, p);
        break;
    case Component::LINE: drawLine(client, p); break;
    }
}

// The components that are in another, or -1 for those that are in none. area: of the screen, -1 if each is one.
void drawLayer(Client& client, Hidden& my, const Components& components, int layer, const Clip& clip, int x, int y, int area) {
    startClip(client, clip);
    const LayerParts parts(components, layer);
    const bool isTop = layer == NO_LAYER;  // where the one that is dragged is drawn, too, which is in another layer
    const auto after = [&](int i) { return !isTop ? parts.after(i) : i + 1 < components.length() ? i + 1 : -1; };
    for (int i = isTop ? after(-1) : parts.first(); i != -1; i = after(i)) {
        const Ref<Component>& component = components.at(i);
        const bool isDragged = component != nullptr && component == client.dragging.component;
        if (component == nullptr || (component->layer != layer && !(layer == NO_LAYER && isDragged))) continue;
        Component& c = *component;
        c.areaCycle = client.cycle;
        c.area = area != -1 ? area : client.screenAreas.add(x + c.x, y + c.y, c.width, c.height);
        if (c.isNewer && client.interfaces.isHidden(*component)) continue;
        if (c.clientCode > 0) updateContents(client, c);

        const int parent = layer & 0xFFFF;
        Component* const scrolled = layer != -1 && parent < components.length() ? components.at(parent).get() : nullptr;
        Placed placed{component, x + c.x, y + c.y + client.titleScreen.logoDown(c), clip, clip, c.area, c.alpha, scrolled};
        if (client.worldMap.component != nullptr) {  // not in the original
            const WorldMapMarkers::Shift shift = WorldMapMarkers::shiftOf(client, c);
            placed.x += shift.x;
            placed.y += shift.y;
        }
        if (client.cheats.qaOpTest && placed.transparency > 127 && (c.type == Component::LAYER || client.interfaces.getServerActiveProperties(*component).events != 0)) placed.transparency = 127;
        if (isDragged) {
            if (layer != NO_LAYER && !c.handling->dragRenderBehavior) {
                my.dragged.components = components;
                my.dragged.x = x;
                my.dragged.y = y;
                continue;
            }
            if (client.dragging.hasMoved && client.dragging.isAreaFound()) {
                const Dragging::Point at = client.dragging.position();
                placed.x = at.x;
                placed.y = at.y;
            }
            if (!c.handling->dragRenderBehavior) placed.transparency = 128;
        }
        if (c.type != Component::INVENTORY) {
            const int edge = c.type == Component::LINE ? 1 : 0;
            placed.visible = clip.with(Clip{placed.x, placed.y, placed.x + c.width + edge, placed.y + c.height + edge});
        }
        if (!c.isNewer || !placed.visible.isEmpty()) drawPlaced(client, my, placed, components);
    }
}

void drawInterface(Client& client, Hidden& my, int id, const Clip& clip, int x, int y, int area) {
    if (client.interfaces.load(id)) {
        drawLayer(client, my, client.interfaces.components.at(id), -1, clip, x, y, area);
    } else if (area == -1) {
        client.screenAreas.redrawAll();
    } else {
        client.screenAreas.all[area].isStale = true;
    }
}

} // namespace

InterfaceDrawing::InterfaceDrawing(Client& client) : client_(client), hidden(new Hidden()) {}
InterfaceDrawing::~InterfaceDrawing() = default;

void InterfaceDrawing::draw() {
    Hidden& my = *hidden;
    client_.screenAreas.beginFrame();
    my.tooltip = nullptr;
    my.hasSceneTooltip = false;
    client_.heldItem.hovered = nullptr;
    if (client_.gl.enabled) client_.gameView.isDepthUsed = true;
    if (client_.interfaces.topLevelInterface == -1) return;

    client_.screenAreas.clear();
    const Clip screen{0, 0, client_.canvasWidth, client_.canvasHeight};
    my.dragged.components = nullptr;
    client_.padFocus.begin();
    drawInterface(client_, my, client_.interfaces.topLevelInterface, screen, 0, 0, -1);
    if (my.dragged.components != nullptr) {
        drawLayer(client_, my, my.dragged.components, NO_LAYER, screen, my.dragged.x, my.dragged.y, client_.dragging.area->area);
        my.dragged.components = nullptr;
    }
    client_.padFocus.end();
    Raster::resetClip(client_);
}

void InterfaceDrawing::drawTooltip() {
    Hidden& my = *hidden;
    if (my.tooltip != nullptr) client_.miniMenu.drawTooltip(my.tooltip.get(), my.tooltipAt.x, my.tooltipAt.y);
    else if (my.hasSceneTooltip) client_.miniMenu.drawTooltip(nullptr, my.sceneTooltipAt.x + (ConsoleProfile::isNative() ? +NativeLayout::EDGE : 0), my.sceneTooltipAt.y + (ConsoleProfile::isNative() ? +NativeLayout::EDGE : 0));
}

} // namespace rt4
