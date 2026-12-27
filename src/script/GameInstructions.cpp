// The instructions about the game: the player, what they carry, the server, and other players.
#include <cstdint>

#include "audio/MusicPlayer.h"
#include "core/Arithmetic.h"
#include "core/Array.h"
#include "core/UniqueArray.h"
#include "core/Errors.h"
#include "audio/SoundPlayer.h"
#include "client/Client.h"
#include "config/Inv.h"
#include "config/InvType.h"
#include "config/InvTypeList.h"
#include "config/PlayerSkillXpTable.h"
#include "config/QuickChatCatType.h"
#include "config/QuickChatCatTypeList.h"
#include "config/QuickChatPhraseType.h"
#include "config/QuickChatPhraseTypeList.h"
#include "core/HuffmanCodec.h"
#include "core/LocalizedText.h"
#include "core/Packet.h"
#include "net/ClientProt.h"
#include "net/HostName.h"
#include "net/LoginManager.h"
#include "net/Protocol.h"
#include "ui/Dragging.h"
#include "script/ScriptRun.h"
#include "ui/Chat.h"
#include "ui/Cheat.h"
#include "ui/ClanChat.h"
#include "ui/Component.h"
#include "ui/FriendsList.h"
#include "ui/IgnoreList.h"
#include "ui/InterfaceList.h"
#include "ui/Keyboard.h"
#include "ui/StockMarketManager.h"
#include "world/Camera.h"
#include "world/Player.h"
#include "world/PlayerAppearance.h"
#include "world/PlayerList.h"
#include "world/User.h"

namespace rt4 {

namespace {

// Pushes a number or a flag of the client.

Packet& send(Client& client, int opcode) {
    Packet& out = client.protocol.outboundBuffer;
    out.p1isaac(opcode);
    return out;
}

// A packet that says how long it is, in a byte of its own.
template <typename Write> void sendSized(Client& client, int opcode, Write write) {
    Packet& out = send(client, opcode);
    out.p1(0);
    const int start = out.offset;
    write(out);
    out.psize1(out.offset - start);
}

// ---- The player --------------------------------------------------------------------------------

// Of a container and a place in it. Other players' containers have numbers of their own.
template <int (Inv::*ASK)(int, int), bool IS_OTHERS> void askContainer(ScriptRun& s) {
    const int* const n = s.numbers(2);
    s.push((s.client.inventories.*ASK)(IS_OTHERS ? n[0] + 32768 : n[0], n[1]));
}

template <bool COUNTS_STACKS> void askTotal(ScriptRun& s) {
    const int* const n = s.numbers(2);
    s.push(s.client.inventories.getTotalParam(COUNTS_STACKS, n[0], n[1]));
}

int blackMarks(Client& client) { return client.login.blackmarks >= 5 && client.login.blackmarks <= 9 ? client.login.blackmarks : 0; }

// A tile as scripts have it: the plane, x and y in one number.
int tileNumber(int plane, int x, int y) { return Wrapping(plane << 28) + (x << 14) + y; }

const ScriptInstruction PLAYER[] = {
    {403, [](ScriptRun& s) {
        const int* const n = s.numbers(2);
        s.client.players.self->appearance->setKit(s.client, n[0], n[1]);
    }},
    {404, [](ScriptRun& s) {
        const int* const n = s.numbers(2);
        s.client.players.self->appearance->setColor(s.client, n[0], n[1]);
    }},
    {410, [](ScriptRun& s) { s.client.players.self->appearance->setGender(s.client, s.number() != 0); }},
    {3100, [](ScriptRun& s) { s.client.chat.add("", 0, s.text()); }},
    {3101, [](ScriptRun& s) {
        const int* const n = s.numbers(2);
        s.client.players.self->act(s.client, n[0], n[1]);
    }},
    {3200, [](ScriptRun& s) {
        const int* const n = s.numbers(3);
        s.client.soundPlayer.play(n[1], n[0], n[2]);
    }},
    {3201, [](ScriptRun& s) { s.client.musicPlayer.playSong(s.number()); }},
    {3202, [](ScriptRun& s) { s.client.musicPlayer.playJingle(s.numbers(2)[0]); }},
    {3300, [](ScriptRun& s) { s.push(s.client.cycle); }},
    {3301, askContainer<&Inv::getItemType, false>},
    {3302, askContainer<&Inv::getItemCount, false>},
    {3303, askContainer<&Inv::getSlotTotal, false>},
    {3304, [](ScriptRun& s) { s.push(s.client.invTypes.get(s.number())->size); }},
    {3305, [](ScriptRun& s) { s.push(s.client.skills.boostedLevels.at(s.number())); }},
    {3306, [](ScriptRun& s) { s.push(s.client.skills.baseLevels.at(s.number())); }},
    {3307, [](ScriptRun& s) { s.push(s.client.skills.experience.at(s.number())); }},
    {3308, [](ScriptRun& s) {
        const Player& self = *s.client.players.self;
        s.push(tileNumber(s.client.user.plane, s.client.camera.originX + (self.xFine >> 7), s.client.camera.originY + (self.yFine >> 7)));
    }},
    {3309, [](ScriptRun& s) { s.push((s.number() >> 14) & 0x3FFF); }},  // a tile's x
    {3310, [](ScriptRun& s) { s.push(s.number() >> 28); }},             // plane
    {3311, [](ScriptRun& s) { s.push(s.number() & 0x3FFF); }},          // y
    {3312, [](ScriptRun& s) { s.pushFlag(s.client.login.mapMembers); }},
    {3313, askContainer<&Inv::getItemType, true>},
    {3314, askContainer<&Inv::getItemCount, true>},
    {3315, askContainer<&Inv::getSlotTotal, true>},
    {3316, [](ScriptRun& s) { s.push(s.client.login.staffModLevel < 2 ? 0 : s.client.login.staffModLevel); }},
    {3317, [](ScriptRun& s) { s.push(s.client.user.rebootTimer); }},
    {3318, [](ScriptRun& s) { s.push(s.client.user.worldId); }},
    {3321, [](ScriptRun& s) { s.push(s.client.user.runEnergy); }},
    {3322, [](ScriptRun& s) { s.push(s.client.user.weight); }},
    {3323, [](ScriptRun& s) { s.pushFlag(blackMarks(s.client) != 0); }},
    {3324, [](ScriptRun& s) { s.push(blackMarks(s.client)); }},
    {3325, [](ScriptRun& s) { s.pushFlag(s.client.login.playerMember); }},
    {3326, [](ScriptRun& s) { s.push(s.client.players.self->combatLevel); }},
    {3327, [](ScriptRun& s) { s.pushFlag(s.client.players.self->appearance->gender); }},
    {3328, [](ScriptRun& s) { s.pushFlag(s.client.login.playerUnderage && !s.client.login.parentalChatConsent); }},
    {3329, [](ScriptRun& s) { s.pushFlag(s.client.login.mapQuickChat); }},
    {3330, [](ScriptRun& s) { s.push(s.client.inventories.getFreeSpace(s.number())); }},
    {3331, askTotal<false>},
    {3332, askTotal<true>},
    {3333, [](ScriptRun& s) { s.push(s.client.login.loginType); }},
    {3335, [](ScriptRun& s) { s.push(s.client.language); }},
    {3336, [](ScriptRun& s) {  // moves a tile
        const int* const n = s.numbers(4);
        s.push(Wrapping(n[0]) + tileNumber(n[2], n[1], n[3]));
    }},
    {3337, [](ScriptRun& s) { s.push(s.client.affiliate); }},
    {5100, [](ScriptRun& s) { s.pushFlag(s.client.keyboard.pressedKeys.at(Keyboard::KEY_ALT)); }},
    {5101, [](ScriptRun& s) { s.pushFlag(s.client.keyboard.pressedKeys.at(Keyboard::KEY_CTRL)); }},
    {5102, [](ScriptRun& s) { s.pushFlag(s.client.keyboard.pressedKeys.at(Keyboard::KEY_SHIFT)); }},
};

// ---- Answers to the server ---------------------------------------------------------------------

const ScriptInstruction ANSWERS[] = {
    {3103, [](ScriptRun& s) { ClientProt::closeWidget(s.client); }},
    {3104, [](ScriptRun& s) {
        const Text text = s.text();
        const int number = text.isNumber() ? text.toNumber() : 0;
        send(s.client, ClientProt::RESUME_P_COUNTDIALOG).p4(number);
    }},
    {3105, [](ScriptRun& s) {
        const Text name = s.text();
        send(s.client, ClientProt::RESUME_P_NAMEDIALOG).p8(name.toBase37());
    }},
    {3106, [](ScriptRun& s) {
        const Text text = s.text();
        Packet& out = send(s.client, ClientProt::RESUME_P_STRINGDIALOG);
        out.p1(text.length() + 1);
        out.pjstr(text);
    }},
    {3107, [](ScriptRun& s) {
        const int option = s.number();
        ClientProt::clickPlayerOption(s.client, option, s.text());
    }},
    {3108, [](ScriptRun& s) {
        const int* const n = s.numbers(3);
        s.client.dragging.start(s.client.interfaces.getComponent(n[2]), n[0], n[1]);
    }},
    {3109, [](ScriptRun& s) {
        const int* const n = s.numbers(2);
        s.client.dragging.start(s.active(), n[0], n[1]);
    }},
    {3110, [](ScriptRun& s) {
        const int number = s.number();
        send(s.client, 111).p2(number);
    }},
    {5400, [](ScriptRun& s) {
        const Text* const t = s.texts(2);
        const int number = s.number();
        Packet& out = send(s.client, 117);
        out.p1(Buffer::gjstrlen(t[0]) + Buffer::gjstrlen(t[1]) + 1);
        out.pjstr(t[0]);
        out.pjstr(t[1]);
        out.p1(number);
    }},
};

// ---- Friends, ignored players and the clan -----------------------------------------------------

Text orNothing(const Text& text) { return text == nullptr ? Text("") : text; }

const FriendsList::Friend* friendAt(ScriptRun& s) { return s.client.friendsList.at(s.number()); }
const ClanChat::Member* memberAt(ScriptRun& s) { return s.client.clanChat.at(s.number()); }

// A player's name without the crown in front of it.
Text nameOf(const Text& shown) { return shown.startsWith("<img=0>") || shown.startsWith("<img=1>") ? shown.substring(7) : shown; }

const ScriptInstruction OTHERS[] = {
    {3600, [](ScriptRun& s) { s.push(s.client.friendsList.state == 0 ? -2 : s.client.friendsList.state == 1 ? -1 : (int)s.client.friendsList.all.size()); }},
    {3601, [](ScriptRun& s) {
        const FriendsList::Friend* const one = friendAt(s);
        s.push(one == nullptr ? Text("") : one->name);
    }},
    {3602, [](ScriptRun& s) {
        const FriendsList::Friend* const one = friendAt(s);
        s.push(one == nullptr ? 0 : one->world);
    }},
    {3603, [](ScriptRun& s) {
        const FriendsList::Friend* const one = friendAt(s);
        s.push(one == nullptr ? 0 : one->rank);
    }},
    {3604, [](ScriptRun& s) {
        const int rank = s.number();
        s.client.friendsList.setRank(s.text(), rank);
    }},
    {3605, [](ScriptRun& s) { s.client.friendsList.add(s.text().toBase37()); }},
    {3606, [](ScriptRun& s) { s.client.friendsList.remove(s.text().toBase37()); }},
    {3607, [](ScriptRun& s) { s.client.ignoreList.add(s.text().toBase37()); }},
    {3608, [](ScriptRun& s) { s.client.ignoreList.remove(s.text().toBase37()); }},
    {3609, [](ScriptRun& s) { s.pushFlag(s.client.friendsList.contains(nameOf(s.text()))); }},
    {3610, [](ScriptRun& s) {
        const FriendsList::Friend* const one = friendAt(s);
        s.push(one == nullptr ? Text("") : one->worldName);
    }},
    {3611, [](ScriptRun& s) { s.push(orNothing(s.client.clanChat.name).toTitleCase()); }},
    {3612, [](ScriptRun& s) { s.push(s.client.clanChat.name == nullptr ? 0 : (int)s.client.clanChat.members.size()); }},
    {3613, [](ScriptRun& s) {
        const ClanChat::Member* const one = memberAt(s);
        s.push(one == nullptr ? Text("") : one->name.toTitleCase());
    }},
    {3614, [](ScriptRun& s) {
        const ClanChat::Member* const one = memberAt(s);
        s.push(one == nullptr ? 0 : one->world);
    }},
    {3615, [](ScriptRun& s) {
        const ClanChat::Member* const one = memberAt(s);
        s.push(one == nullptr ? 0 : (int)one->rank);
    }},
    {3616, [](ScriptRun& s) { s.push((int)s.client.clanChat.minKick); }},
    {3617, [](ScriptRun& s) { s.client.clanChat.kick(s.text()); }},
    {3618, [](ScriptRun& s) { s.push((int)s.client.clanChat.rank); }},
    {3619, [](ScriptRun& s) { s.client.clanChat.join(s.text().toBase37()); }},
    {3620, [](ScriptRun& s) { s.client.clanChat.leave(); }},
    {3621, [](ScriptRun& s) { s.push(s.client.friendsList.state == 0 ? -1 : (int)s.client.ignoreList.all.size()); }},
    {3622, [](ScriptRun& s) {
        const int index = s.number();
        const bool isThere = s.client.friendsList.state != 0 && index >= 0 && index < (int)s.client.ignoreList.all.size();
        s.push(isThere ? s.client.ignoreList.all[index].name.toTitleCase() : Text(""));
    }},
    {3623, [](ScriptRun& s) { s.pushFlag(s.client.ignoreList.contains(nameOf(s.text()))); }},
    {3624, [](ScriptRun& s) {  // is it the user?
        const ClanChat::Member* const one = memberAt(s);
        s.pushFlag(one != nullptr && one->name.equalsIgnoreCase(s.client.players.self->username));
    }},
    {3625, [](ScriptRun& s) { s.push(orNothing(s.client.clanChat.owner).toTitleCase()); }},
    {3626, [](ScriptRun& s) {
        const ClanChat::Member* const one = memberAt(s);
        s.push(one == nullptr ? Text("") : one->worldName);
    }},
    {3627, [](ScriptRun& s) {
        const FriendsList::Friend* const one = friendAt(s);
        s.pushFlag(one != nullptr && one->sameGame);
    }},
    {3628, [](ScriptRun& s) { s.push(s.client.friendsList.indexOf(nameOf(s.text()))); }},
    {3629, [](ScriptRun& s) { s.push(s.client.country); }},
};

// ---- The Grand Exchange ------------------------------------------------------------------------

template <int StockMarketOffer::* FIELD> void getOfOffer(ScriptRun& s) { s.push((*s.client.stockMarket.offers.at(s.number())).*FIELD); }
template <int STATUS> void isOfferSo(ScriptRun& s) { s.pushFlag(s.client.stockMarket.offers.at(s.number())->status == STATUS); }

const ScriptInstruction EXCHANGE[] = {
    {3903, getOfOffer<&StockMarketOffer::type>},
    {3904, getOfOffer<&StockMarketOffer::item>},
    {3905, getOfOffer<&StockMarketOffer::price>},
    {3906, getOfOffer<&StockMarketOffer::count>},
    {3907, getOfOffer<&StockMarketOffer::completedCount>},
    {3908, getOfOffer<&StockMarketOffer::completedGold>},
    {3910, isOfferSo<0>},
    {3911, isOfferSo<2>},
    {3912, isOfferSo<5>},
    {3913, isOfferSo<1>},
};

// ---- Chat --------------------------------------------------------------------------------------

bool mayTalk(Client& client) { return client.login.staffModLevel != 0 || ((!client.login.playerUnderage || client.login.parentalChatConsent) && !client.login.mapQuickChat); }

// What can stand in front of a message, in English and in the user's language.
typedef Phrase P;
const P COLORS[] = {P::STABLE_CHATCOL0, P::STABLE_CHATCOL1, P::STABLE_CHATCOL2, P::STABLE_CHATCOL3, P::STABLE_CHATCOL4, P::STABLE_CHATCOL5,
                    P::STABLE_CHATCOL6, P::STABLE_CHATCOL7, P::STABLE_CHATCOL8, P::STABLE_CHATCOL9, P::STABLE_CHATCOL10, P::STABLE_CHATCOL11};
const P LOCAL_COLORS[] = {P::CHATCOL0, P::CHATCOL1, P::CHATCOL2, P::CHATCOL3, P::CHATCOL4, P::CHATCOL5,
                          P::CHATCOL6, P::CHATCOL7, P::CHATCOL8, P::CHATCOL9, P::CHATCOL10, P::CHATCOL11};
const P EFFECTS[] = {P::STABLE_CHATEFFECT1, P::STABLE_CHATEFFECT2, P::STABLE_CHATEFFECT3, P::STABLE_CHATEFFECT4, P::STABLE_CHATEFFECTC5};
const P LOCAL_EFFECTS[] = {P::CHATEFFECT1, P::CHATEFFECT2, P::CHATEFFECT3, P::CHATEFFECT4, P::CHATEFFECT5};

// Takes one of them off the message. Returns which, or -1.
template <int N> int takeOff(Client& client, Text& message, const P (&words)[N], const P (&localWords)[N]) {
    const Text lower = message.toLowerCase();
    for (const auto* some : {&words, &localWords}) {
        if (some == &localWords && client.language == 0) break;
        for (int i = 0; i < N; i++) {
            const Text& word = LocalizedText::of((*some)[i]);
            if (!lower.startsWith(word)) continue;
            message = message.substring(word.length());
            return i;
        }
    }
    return -1;
}

void say(ScriptRun& s) {
    Text message = s.text();
    if (message.startsWith("::")) return s.client.cheats.execute(message);
    if (!mayTalk(s.client)) return;
    const int color = takeOff(s.client, message, COLORS, LOCAL_COLORS), effect = takeOff(s.client, message, EFFECTS, LOCAL_EFFECTS);
    sendSized(s.client, ClientProt::MESSAGE_PUBLIC, [&](Packet& out) {
        out.p1(color == -1 ? 0 : color);
        out.p1(effect + 1);
        s.client.chatCodec->write(out, message);
    });
}

void tell(ScriptRun& s) {
    const Text* const t = s.texts(2);
    if (!mayTalk(s.client)) return;
    sendSized(s.client, ClientProt::MESSAGE_PRIVATE, [&](Packet& out) {
        out.p8(t[0].toBase37());
        s.client.chatCodec->write(out, t[1]);
    });
}

const int MESSAGES = 100;

// Of one of the last messages
void pushLine(ScriptRun& s, const UniqueArray<Text>& lines) {
    const int index = s.number();
    s.push(index < MESSAGES ? orNothing(lines.at(index)) : Text(""));
}

const ScriptInstruction CHAT[] = {
    {5000, [](ScriptRun& s) { s.push(s.client.chat.publicFilter); }},
    {5001, [](ScriptRun& s) {
        const int* const n = s.numbers(3);
        s.client.chat.publicFilter = n[0];
        s.client.chat.privateFilter = n[1];
        s.client.chat.tradeFilter = n[2];
        Packet& out = send(s.client, ClientProt::SET_CHATFILTERSETTINGS);
        for (int i = 0; i < 3; i++) out.p1(n[i]);
    }},
    {5002, [](ScriptRun& s) {  // reports a player
        const Text name = s.text();
        const int* const n = s.numbers(2);
        Packet& out = send(s.client, ClientProt::BUG_REPORT);
        out.p8(name.toBase37());
        out.p1(n[0] - 1);
        out.p1(n[1]);
    }},
    {5003, [](ScriptRun& s) { pushLine(s, s.client.chat.messages); }},
    {5004, [](ScriptRun& s) {
        const int index = s.number();
        s.push(index < MESSAGES && s.client.chat.messages.at(index) != nullptr ? s.client.chat.types.at(index) : -1);
    }},
    {5005, [](ScriptRun& s) { s.push(s.client.chat.privateFilter); }},
    {5008, say},
    {5009, tell},
    {5010, [](ScriptRun& s) { pushLine(s, s.client.chat.names); }},
    {5011, [](ScriptRun& s) { pushLine(s, s.client.chat.clans); }},
    {5012, [](ScriptRun& s) {
        const int index = s.number();
        s.push(index < MESSAGES ? s.client.chat.phraseIds.at(index) : -1);
    }},
    {5015, [](ScriptRun& s) {
        const bool isLoggedIn = s.client.players.self != nullptr && s.client.players.self->username != nullptr;
        s.push(isLoggedIn ? s.client.players.self->getName(s.client) : s.client.user.usernameInput);
    }},
    {5016, [](ScriptRun& s) { s.push(s.client.chat.tradeFilter); }},
    {5017, [](ScriptRun& s) { s.push(s.client.chat.size); }},
};

// ---- Quick chat --------------------------------------------------------------------------------

void writePhrase(const Chat::Phrase& phrase, Packet& out) {
    out.p2(phrase.id);
    phrase.type->encodeMessage(out, phrase.values);
}

template <int TO_CLAN> void sayPhrase(ScriptRun& s) {
    sendSized(s.client, ClientProt::MESSAGE_QUICKCHAT_PUBLIC, [&s](Packet& out) {
        out.p1(TO_CLAN);
        writePhrase(s.client.chat.phrase, out);
    });
}

void setPhraseValue(ScriptRun& s) {
    const int* const n = s.numbers(2);
    s.client.chat.phrase.values[n[0]] = n[1];
}

// Lists of a menu's or a phrase's: how many, and which
template <typename Type, Ref<Type> (*GET)(Client&, int), UniqueArray<int> Type::* NUMBERS> void countOf(ScriptRun& s) {
    s.push(((*GET(s.client, s.number())).*NUMBERS).length());
}
template <typename Type, Ref<Type> (*GET)(Client&, int), UniqueArray<int> Type::* NUMBERS> void oneOf(ScriptRun& s) {
    const int* const n = s.numbers(2);
    s.push(((*GET(s.client, n[0])).*NUMBERS).at(n[1]));
}
typedef QuickChatCatType Menu;
typedef QuickChatPhraseType QuickPhrase;
Ref<Menu> menu(Client& client, int id) { return client.quickChatCategories.get(id); }
Ref<QuickPhrase> quickPhrase(Client& client, int id) { return client.quickChatPhrases.get(id); }

const ScriptInstruction QUICK_CHAT[] = {
    {5050, [](ScriptRun& s) { s.push(s.client.quickChatCategories.get(s.number())->description); }},
    {5051, countOf<Menu, menu, &Menu::subcategories>},
    {5052, oneOf<Menu, menu, &Menu::subcategories>},
    {5053, countOf<Menu, menu, &Menu::phrases>},
    {5054, oneOf<Menu, menu, &Menu::phrases>},
    {5055, [](ScriptRun& s) { s.push(s.client.quickChatPhrases.get(s.number())->getText()); }},
    {5056, countOf<QuickPhrase, quickPhrase, &QuickPhrase::automaticResponses>},
    {5057, oneOf<QuickPhrase, quickPhrase, &QuickPhrase::automaticResponses>},
    {5058, [](ScriptRun& s) {
        Chat::Phrase& phrase = s.client.chat.phrase;
        phrase.id = s.number();
        phrase.type = s.client.quickChatPhrases.get(phrase.id);
        phrase.values = UniqueArray<int>(phrase.type->getDynamicCommandCount());
    }},
    {5059, sayPhrase<0>},
    {5060, [](ScriptRun& s) {
        const Text name = s.text();
        sendSized(s.client, ClientProt::MESSAGE_QUICKCHAT_PRIVATE, [&](Packet& out) {
            out.p8(name.toBase37());
            writePhrase(s.client.chat.phrase, out);
        });
    }},
    {5061, sayPhrase<1>},
    {5062, oneOf<Menu, menu, &Menu::subcategoryShortcuts>},
    {5063, oneOf<Menu, menu, &Menu::phraseShortcuts>},
    {5064, [](ScriptRun& s) {
        const int* const n = s.numbers(2);
        s.push(n[1] == -1 ? -1 : s.client.quickChatCategories.get(n[0])->getSubcategoryByShortcut(n[1]));
    }},
    {5065, [](ScriptRun& s) {
        const int* const n = s.numbers(2);
        s.push(n[1] == -1 ? -1 : s.client.quickChatCategories.get(n[0])->getPhraseByShortcut(n[1]));
    }},
    {5066, [](ScriptRun& s) { s.push(s.client.quickChatPhrases.get(s.number())->getDynamicCommandCount()); }},
    {5067, [](ScriptRun& s) {
        const int* const n = s.numbers(2);
        s.push(s.client.quickChatPhrases.get(n[0])->getDynamicCommand(n[1]));
    }},
    {5068, setPhraseValue},
    {5069, setPhraseValue},
    {5070, [](ScriptRun& s) {
        const int* const n = s.numbers(3);
        const Ref<QuickPhrase> type = s.client.quickChatPhrases.get(n[0]);
        if (type->getDynamicCommand(n[1]) != 0) throw Error("bad command");
        s.push(type->getDynamicCommandParam(n[2], n[1]));
    }},
};

} // namespace

void addGameInstructions(ScriptInstructions& to) {
    to.add(PLAYER);
    to.add(ANSWERS);
    to.add(OTHERS);
    to.add(EXCHANGE);
    to.add(CHAT);
    to.add(QUICK_CHAT);
}

} // namespace rt4
