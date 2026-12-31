#include "ui/Overheads.h"

#include <vector>

#include "client/Archives.h"
#include "client/Client.h"
#include "config/HitBarList.h"
#include "config/NpcType.h"
#include "config/VarpDomain.h"
#include "core/Array.h"
#include "core/UniqueArray.h"
#include "core/Text.h"
#include "graphics/Font.h"
#include "graphics/Fonts.h"
#include "graphics/Raster.h"
#include "graphics/Sprite.h"
#include "graphics/SpriteFile.h"
#include "graphics/Sprites.h"
#include "ui/Chat.h"
#include "ui/FriendsList.h"
#include "ui/GameView.h"
#include "ui/MiniMap.h"
#include "world/Camera.h"
#include "world/Npc.h"
#include "world/NpcList.h"
#include "world/PathingEntity.h"
#include "world/Player.h"
#include "world/PlayerList.h"

namespace rt4 {

namespace {

const int MOST_MESSAGES = 50;
const int MESSAGE_CYCLES = 150;

struct Message {
    const PathingEntity* speaker;
    int x, y;  // from the corner of the view
    int halfWidth, height;
};

GameView::Spot spotOver(Client& client, const PathingEntity& one, int above) { return client.gameView.project(one.xFine, one.yFine, above); }

void drawIcon(Client& client, ArrayView<const Ref<Sprite>> icons, int icon, const GameView::Spot& at, int up) {
    if (icon < 0 || icon >= icons.length()) return;
    icons[icon]->render(client, client.gameView.x + at.x - 12, client.gameView.y + at.y - up);
}

// How high what belongs to someone hovers
int heightOf(PathingEntity& one, const NpcType* type) { return type != nullptr && type->iconHeight != -1 ? type->iconHeight : one.getModelHeight(); }

// ---- Icons and arrows --------------------------------------------------------------------------

void drawNpcIcons(Client& client, PathingEntity& npc, const NpcType& type, int id) {
    const GameView::Spot at = spotOver(client, npc, heightOf(npc, &type) + 15);
    if (!at.isVisible()) return;
    if (type.headicon >= 0 && type.headicon < client.sprites.headiconPrayers.length()) drawIcon(client, client.sprites.headiconPrayers, type.headicon, at, 30);
    if (client.cycle % 20 >= 10) return;
    for (const HintArrow& arrow : client.miniMap.arrows) {
        if (arrow.kind == HintArrow::NPC && arrow.target == id) drawIcon(client, client.sprites.headhints, arrow.sprite, at, 28);
    }
}

void drawPlayerIcons(Client& client, Player& player, int id) {  // id: -1 for the user
    const GameView::Spot at = spotOver(client, player, player.getModelHeight() + 15);
    if (!at.isVisible()) return;
    int up = 30;
    if (player.skullHeadIcon != -1) {
        drawIcon(client, client.sprites.headiconPks, player.skullHeadIcon, at, up);
        up += 25;
    }
    if (player.prayerHeadIcon != -1) {
        drawIcon(client, client.sprites.headiconPrayers, player.prayerHeadIcon, at, up);
        up += 25;
    }
    if (id == -1) return;
    for (const HintArrow& arrow : client.miniMap.arrows) {
        if (arrow.kind == HintArrow::PLAYER && arrow.target == id) drawIcon(client, client.sprites.headhints, arrow.sprite, at, up);
    }
}

void drawPlaceArrows(Client& client) {
    if (client.cycle % 20 >= 10) return;
    for (const HintArrow& arrow : client.miniMap.arrows) {
        if (arrow.kind != HintArrow::TILE) continue;
        const int xFine = ((arrow.x - client.camera.originX) << 7) + arrow.fineX, yFine = ((arrow.y - client.camera.originY) << 7) + arrow.fineY;
        const GameView::Spot at = client.gameView.project(xFine, yFine, arrow.height * 2);
        if (at.isVisible()) drawIcon(client, client.sprites.headhints, arrow.sprite, at, 28);
    }
}

// ---- Health and hits ---------------------------------------------------------------------------

void drawHealth(Client& client, PathingEntity& one, const Npc* npc) {
    Ref<Sprite> empty = client.sprites.hitbars[0], full = client.sprites.hitbars[1];
    if (npc != nullptr) {
        const int id = npc->type->hitBarId;
        Ref<HitBar> own = client.healthBars.hitBars.get(id);
        if (own == nullptr) {
            const UniqueArray<Ref<Sprite>> sprites = SpriteFile(client.archives.all[Archives::SPRITES], id).alphaSprites(client);
            if (!sprites.empty()) {
                own = makeRef<HitBar>();
                if (sprites.length() == 2) {
                    own->empty = sprites[0];
                    own->full = sprites[1];
                }
                client.healthBars.hitBars.put(own, id);
            }
        }
        if (own != nullptr && own->empty != nullptr) {
            empty = own->empty;
            full = own->full;
        }
    }
    const GameView::Spot at = spotOver(client, one, heightOf(one, npc == nullptr ? nullptr : npc->type.get()) + empty->height + 10);
    if (!at.isVisible()) return;
    const int x = client.gameView.x + at.x - (empty->width >> 1), y = client.gameView.y + at.y - 3;
    const int height = empty->height;
    empty->render(client, x, y);
    Raster::shrinkClip(client, x, y, x + empty->width * one.hitpointsBar / 255, y + height);
    full->render(client, x, y);
    Raster::setClip(client, client.gameView.x, client.gameView.y, client.gameView.x + client.gameView.width, client.gameView.y + client.gameView.height);
}

void drawHits(Client& client, PathingEntity& one, const NpcType* type) {
    static const struct { int x, y; } MOVED[] = {{0, 0}, {0, -20}, {-15, -10}, {15, -10}};
    for (int i = 0; i < 4; i++) {
        const PathingEntity::Hit& hit = one.hits[i];
        if (hit.end <= client.cycle) continue;
        const GameView::Spot at = spotOver(client, one, heightOf(one, type) / 2);
        if (!at.isVisible()) continue;
        const int x = client.gameView.x + at.x + MOVED[i].x, y = client.gameView.y + at.y + MOVED[i].y;
        client.sprites.hitmarks.at(hit.type)->render(client, x - 12, y - 12);
        client.fonts.p11Full->renderCenter(client, Text::number(hit.damage), x - 1, y + 3, 0xFFFFFF, 0);
    }
}

// ---- What they say -----------------------------------------------------------------------------

bool isHeard(Client& client, const PathingEntity& one, bool isPlayer) {
    if (one.chatMessage == nullptr) return false;
    if (!isPlayer || client.chat.publicFilter == 0 || client.chat.publicFilter == 3) return true;
    return client.chat.publicFilter == 1 && client.friendsList.contains(static_cast<const Player&>(one).username);
}

// Moves a message above those before it that it would cover.
void makeRoom(std::vector<Message>& messages, int index) {
    Message& one = messages[index];
    for (bool isMoved = true; isMoved;) {
        isMoved = false;
        for (int i = 0; i < index; i++) {
            const Message& other = messages[i];
            const int top = other.y - other.height;
            const bool isOver = top < one.y + 2 && one.y - one.height < other.y + 2 && one.x - one.halfWidth < other.x + other.halfWidth && other.x - other.halfWidth < one.x + one.halfWidth;
            if (!isOver || top >= one.y) continue;
            one.y = top;
            isMoved = true;
        }
    }
}

int messageColor(Client& client, int color, int age) {
    static const int PLAIN[] = {0xFFFF00, 0xFF0000, 0x00FF00, 0x00FFFF, 0xFF00FF, 0xFFFFFF};
    const bool isFirstHalf = client.gameView.frame % 20 < 10;
    if (color < 6) return PLAIN[color];
    switch (color) {
        case 6: return isFirstHalf ? 0xFF0000 : 0xFFFF00;
        case 7: return isFirstHalf ? 0x0000FF : 0x00FFFF;
        case 8: return isFirstHalf ? 0x00B000 : 0x80FF80;
        case 9:  // from red by yellow and green to blue
            if (age < 50) return 0xFF0000 + age * 1280;
            if (age < 100) return 0xFFFF00 - (age - 50) * 327680;
            if (age < 150) return 0x00FF00 + (age - 100) * 5;
            break;
        case 10:  // from red by purple to blue
            if (age < 50) return 0xFF0000 + age * 5;
            if (age < 100) return 0xFF00FF - (age - 50) * 327680;
            if (age < 150) return 0x0000FF + (age - 100) * 327680 - (age - 100) * 5;
            break;
        case 11:  // from white by green to blue-green
            if (age < 50) return 0xFFFFFF - age * 327685;
            if (age < 100) return 0x00FF00 + (age - 50) * 327685;
            if (age < 150) return 0xFFFFFF - (age - 100) * 327680;
            break;
    }
    return 0xFFFF00;
}

void drawMessage(Client& client, const Message& one) {
    const PathingEntity& speaker = *one.speaker;
    const Text& text = speaker.chatMessage;
    Font& font = *client.fonts.b12Full;
    const int left = client.gameView.x, top = client.gameView.y, right = left + client.gameView.width, bottom = top + client.gameView.height;
    const int x = left + one.x, y = top + one.y, age = MESSAGE_CYCLES - speaker.chatLoops;
    if (client.varps.chatEffectsDisabled != 0) return font.renderCenter(client, text, x, y, 0xFFFF00, 0);
    const int color = messageColor(client, speaker.chatColor, age);
    switch (speaker.chatEffect) {
        case 0: font.renderCenter(client, text, x, y, color, 0); break;
        case 1: font.renderWave(client, text, x, y, color, client.gameView.frame); break;
        case 2: font.renderWave2(client, text, x, y, color, client.gameView.frame); break;
        case 3: font.renderShake(client, text, x, y, color, client.gameView.frame, age); break;
        case 4:  // passes by
            Raster::shrinkClip(client, x - 50, top, x + 50, bottom);
            font.renderLeft(client, text, x + 50 - age * (font.getStringWidth(text) + 100) / 150, y, color, 0);
            Raster::setClip(client, left, top, right, bottom);
            break;
        case 5:  // slides in from above and out below
            Raster::shrinkClip(client, left, y - font.lineHeight - 1, right, y + 5);
            font.renderCenter(client, text, x, y + (age < 25 ? age - 25 : age > 125 ? age - 125 : 0), color, 0);
            Raster::setClip(client, left, top, right, bottom);
            break;
    }
}

// Everything but what they say, which is kept for later: it comes on top.
void drawPerson(Client& client, PathingEntity& one, Player* player, const Npc* npc, int id, std::vector<Message>& messages) {
    if (npc != nullptr) {
        Ref<NpcType> shown = npc->type;
        if (shown->variants) shown = shown->getVariant(client);
        if (shown == nullptr) return;
        drawNpcIcons(client, one, *shown, id);
    } else {
        drawPlayerIcons(client, *player, id);
    }
    if (isHeard(client, one, npc == nullptr) && (int)messages.size() < MOST_MESSAGES) {
        const GameView::Spot at = spotOver(client, one, one.getModelHeight());
        if (at.isVisible()) messages.push_back({&one, at.x, at.y, client.fonts.b12Full->getStringWidth(one.chatMessage) / 2, client.fonts.b12Full->lineHeight});
    }
    if (one.hitpointsBarVisibleUntil > client.cycle) drawHealth(client, one, npc);
    drawHits(client, one, npc == nullptr ? nullptr : npc->type.get());
}

void forgetMessage(PathingEntity* one) {
    if (one == nullptr || one->chatLoops <= 0) return;
    if (--one->chatLoops == 0) one->chatMessage = nullptr;
}

} // namespace

void Overheads::draw(Client& client) {
    std::vector<Message> messages;
    const auto drawPlayer = [&](const Ref<Player>& player, int id) {
        if (player != nullptr && player->isVisible() && !player->isLeftOut) drawPerson(client, *player, player.get(), nullptr, id, messages);
    };
    drawPlayer(client.players.self, -1);
    for (int i = 0; i < client.players.size; i++) drawPlayer(client.players.players.at(client.players.ids[i]), client.players.ids[i]);
    for (int i = 0; i < client.npcs.size; i++) {
        const int id = client.npcs.ids[i];
        const Ref<Npc> npc = client.npcs.npcs.at(id);
        if (npc != nullptr && npc->isVisible() && !npc->isLeftOut) drawPerson(client, *npc, nullptr, npc.get(), id, messages);
    }
    for (int i = 0; i < (int)messages.size(); i++) {
        makeRoom(messages, i);
        drawMessage(client, messages[i]);
    }
    drawPlaceArrows(client);
}

void Overheads::update(Client& client) {
    forgetMessage(client.players.players[2047].get());
    for (int i = 0; i < client.players.size; i++) forgetMessage(client.players.players.at(client.players.ids[i]).get());
    for (int i = 0; i < client.npcs.size; i++) forgetMessage(client.npcs.npcs.at(client.npcs.ids[i]).get());
}

} // namespace rt4
