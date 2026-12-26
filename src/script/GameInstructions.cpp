// The instructions about the game: the player, what they carry, the server, and other players.
#include "audio/MusicPlayer.h"
#include "audio/SoundPlayer.h"
#include "client/client.h"
#include "config/Inv.h"
#include "config/InvType.h"
#include "config/InvTypeList.h"
#include "config/PlayerSkillXpTable.h"
#include "config/QuickChatCatType.h"
#include "config/QuickChatCatTypeList.h"
#include "config/QuickChatPhrase.h"
#include "config/QuickChatPhraseType.h"
#include "config/QuickChatPhraseTypeList.h"
#include "core/HuffmanCodec.h"
#include "core/LocalizedText.h"
#include "core/Packet.h"
#include "net/ClientProt.h"
#include "net/HostName.h"
#include "net/LoginManager.h"
#include "net/Protocol.h"
#include "script/Cs1ScriptRunner.h"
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
#include "ui/StockMarketOffer.h"
#include "world/Camera.h"
#include "world/Player.h"
#include "world/PlayerAppearance.h"
#include "world/PlayerList.h"

namespace rt4 {

namespace {

// Pushes a number or a flag of the client.
template <int* NUMBER> void get(ScriptRun& s) { s.push(*NUMBER); }
template <bool* FLAG> void get(ScriptRun& s) { s.pushFlag(*FLAG); }

Packet& send(int opcode) {
    Packet& out = *Protocol::outboundBuffer;
    out.p1isaac(opcode);
    return out;
}

// A packet that says how long it is, in a byte of its own.
template <typename Write> void sendSized(int opcode, Write write) {
    Packet& out = send(opcode);
    out.p1(0);
    const int start = out.offset;
    write(out);
    out.psize1(out.offset - start);
}

// ---- The player --------------------------------------------------------------------------------

template <Array<int>* OF_SKILLS> void getOfSkill(ScriptRun& s) { s.push((*OF_SKILLS)[s.number()]); }

// Of a container and a place in it. Other players' containers have numbers of their own.
template <int (*ASK)(int, int), bool IS_OTHERS> void askContainer(ScriptRun& s) {
    const int* const n = s.numbers(2);
    s.push(ASK(IS_OTHERS ? n[0] + 32768 : n[0], n[1]));
}

template <bool COUNTS_STACKS> void askTotal(ScriptRun& s) {
    const int* const n = s.numbers(2);
    s.push(Inv::getTotalParam(COUNTS_STACKS, n[0], n[1]));
}

int blackMarks() { return LoginManager::blackmarks >= 5 && LoginManager::blackmarks <= 9 ? LoginManager::blackmarks : 0; }

// A tile as scripts have it: the plane, x and y in one number.
int tileNumber(int plane, int x, int y) { return (plane << 28) + (x << 14) + y; }

const ScriptInstruction PLAYER[] = {
    {403, [](ScriptRun& s) {
        const int* const n = s.numbers(2);
        PlayerList::self->appearance->setKit(n[0], n[1]);
    }},
    {404, [](ScriptRun& s) {
        const int* const n = s.numbers(2);
        PlayerList::self->appearance->setColor(n[0], n[1]);
    }},
    {410, [](ScriptRun& s) { PlayerList::self->appearance->setGender(s.number() != 0); }},
    {3100, [](ScriptRun& s) { Chat::add("", 0, s.text()); }},
    {3101, [](ScriptRun& s) {
        const int* const n = s.numbers(2);
        PlayerList::self->act(n[0], n[1]);
    }},
    {3200, [](ScriptRun& s) {
        const int* const n = s.numbers(3);
        SoundPlayer::play(n[1], n[0], n[2]);
    }},
    {3201, [](ScriptRun& s) { MusicPlayer::playSong(s.number()); }},
    {3202, [](ScriptRun& s) { MusicPlayer::playJingle(s.numbers(2)[0]); }},
    {3300, get<&client::loop>},
    {3301, askContainer<Inv::getItemType, false>},
    {3302, askContainer<Inv::getItemCount, false>},
    {3303, askContainer<Inv::getSlotTotal, false>},
    {3304, [](ScriptRun& s) { s.push(InvTypeList::get(s.number())->size); }},
    {3305, getOfSkill<&PlayerSkillXpTable::boostedLevels>},
    {3306, getOfSkill<&PlayerSkillXpTable::baseLevels>},
    {3307, getOfSkill<&PlayerSkillXpTable::experience>},
    {3308, [](ScriptRun& s) {
        const Player& self = *PlayerList::self;
        s.push(tileNumber(Player::plane, Camera::originX + (self.xFine >> 7), Camera::originY + (self.yFine >> 7)));
    }},
    {3309, [](ScriptRun& s) { s.push((s.number() >> 14) & 0x3FFF); }},  // a tile's x
    {3310, [](ScriptRun& s) { s.push(s.number() >> 28); }},             // plane
    {3311, [](ScriptRun& s) { s.push(s.number() & 0x3FFF); }},          // y
    {3312, get<&LoginManager::mapMembers>},
    {3313, askContainer<Inv::getItemType, true>},
    {3314, askContainer<Inv::getItemCount, true>},
    {3315, askContainer<Inv::getSlotTotal, true>},
    {3316, [](ScriptRun& s) { s.push(LoginManager::staffModLevel < 2 ? 0 : LoginManager::staffModLevel); }},
    {3317, get<&Player::rebootTimer>},
    {3318, get<&Player::worldId>},
    {3321, get<&Player::runEnergy>},
    {3322, get<&Player::weight>},
    {3323, [](ScriptRun& s) { s.pushFlag(blackMarks() != 0); }},
    {3324, [](ScriptRun& s) { s.push(blackMarks()); }},
    {3325, get<&LoginManager::playerMember>},
    {3326, [](ScriptRun& s) { s.push(PlayerList::self->combatLevel); }},
    {3327, [](ScriptRun& s) { s.pushFlag(PlayerList::self->appearance->gender); }},
    {3328, [](ScriptRun& s) { s.pushFlag(LoginManager::playerUnderage && !LoginManager::parentalChatConsent); }},
    {3329, get<&LoginManager::mapQuickChat>},
    {3330, [](ScriptRun& s) { s.push(Inv::getFreeSpace(s.number())); }},
    {3331, askTotal<false>},
    {3332, askTotal<true>},
    {3333, get<&LoginManager::loginType>},
    {3335, get<&client::language>},
    {3336, [](ScriptRun& s) {  // moves a tile
        const int* const n = s.numbers(4);
        s.push(n[0] + tileNumber(n[2], n[1], n[3]));
    }},
    {3337, get<&client::affiliate>},
    {5100, [](ScriptRun& s) { s.pushFlag(Keyboard::pressedKeys[Keyboard::KEY_ALT]); }},
    {5101, [](ScriptRun& s) { s.pushFlag(Keyboard::pressedKeys[Keyboard::KEY_CTRL]); }},
    {5102, [](ScriptRun& s) { s.pushFlag(Keyboard::pressedKeys[Keyboard::KEY_SHIFT]); }},
};

// ---- Answers to the server ---------------------------------------------------------------------

const ScriptInstruction ANSWERS[] = {
    {3103, [](ScriptRun&) { ClientProt::closeWidget(); }},
    {3104, [](ScriptRun& s) {
        const Text text = s.text();
        const int number = text.isNumber() ? text.toNumber() : 0;
        send(ClientProt::RESUME_P_COUNTDIALOG).p4(number);
    }},
    {3105, [](ScriptRun& s) {
        const Text name = s.text();
        send(ClientProt::RESUME_P_NAMEDIALOG).p8(name.toBase37());
    }},
    {3106, [](ScriptRun& s) {
        const Text text = s.text();
        Packet& out = send(ClientProt::RESUME_P_STRINGDIALOG);
        out.p1(text.length() + 1);
        out.pjstr(text);
    }},
    {3107, [](ScriptRun& s) {
        const int option = s.number();
        ClientProt::clickPlayerOption(option, s.text());
    }},
    {3108, [](ScriptRun& s) {
        const int* const n = s.numbers(3);
        Cs1ScriptRunner::startComponentDrag(n[1], n[0], InterfaceList::getComponent(n[2]));
    }},
    {3109, [](ScriptRun& s) {
        const int* const n = s.numbers(2);
        Cs1ScriptRunner::startComponentDrag(n[1], n[0], s.active());
    }},
    {3110, [](ScriptRun& s) {
        const int number = s.number();
        send(111).p2(number);
    }},
    {5400, [](ScriptRun& s) {
        const Text* const t = s.texts(2);
        const int number = s.number();
        Packet& out = send(117);
        out.p1(Buffer::gjstrlen(t[0]) + Buffer::gjstrlen(t[1]) + 1);
        out.pjstr(t[0]);
        out.pjstr(t[1]);
        out.p1(number);
    }},
};

// ---- Friends, ignored players and the clan -----------------------------------------------------

Text orNothing(const Text& text) { return text == nullptr ? Text("") : text; }

const FriendsList::Friend* friendAt(ScriptRun& s) { return FriendsList::at(s.number()); }
const ClanChat::Member* memberAt(ScriptRun& s) { return ClanChat::at(s.number()); }

// A player's name without the crown in front of it.
Text nameOf(const Text& shown) { return shown.startsWith("<img=0>") || shown.startsWith("<img=1>") ? shown.substring(7) : shown; }

template <void (*DO)(int64_t)> void withName(ScriptRun& s) { DO(s.text().toBase37()); }

const ScriptInstruction OTHERS[] = {
    {3600, [](ScriptRun& s) { s.push(FriendsList::state == 0 ? -2 : FriendsList::state == 1 ? -1 : (int)FriendsList::all.size()); }},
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
        FriendsList::setRank(s.text(), rank);
    }},
    {3605, withName<FriendsList::add>},
    {3606, withName<FriendsList::remove>},
    {3607, withName<IgnoreList::add>},
    {3608, withName<IgnoreList::remove>},
    {3609, [](ScriptRun& s) { s.pushFlag(FriendsList::contains(nameOf(s.text()))); }},
    {3610, [](ScriptRun& s) {
        const FriendsList::Friend* const one = friendAt(s);
        s.push(one == nullptr ? Text("") : one->worldName);
    }},
    {3611, [](ScriptRun& s) { s.push(orNothing(ClanChat::name).toTitleCase()); }},
    {3612, [](ScriptRun& s) { s.push(ClanChat::name == nullptr ? 0 : (int)ClanChat::members.size()); }},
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
    {3616, [](ScriptRun& s) { s.push((int)ClanChat::minKick); }},
    {3617, [](ScriptRun& s) { ClanChat::kick(s.text()); }},
    {3618, [](ScriptRun& s) { s.push((int)ClanChat::rank); }},
    {3619, withName<ClanChat::join>},
    {3620, [](ScriptRun&) { ClanChat::leave(); }},
    {3621, [](ScriptRun& s) { s.push(FriendsList::state == 0 ? -1 : (int)IgnoreList::all.size()); }},
    {3622, [](ScriptRun& s) {
        const int index = s.number();
        const bool isThere = FriendsList::state != 0 && index >= 0 && index < (int)IgnoreList::all.size();
        s.push(isThere ? IgnoreList::all[index].name.toTitleCase() : Text(""));
    }},
    {3623, [](ScriptRun& s) { s.pushFlag(IgnoreList::contains(nameOf(s.text()))); }},
    {3624, [](ScriptRun& s) {  // is it the user?
        const ClanChat::Member* const one = memberAt(s);
        s.pushFlag(one != nullptr && one->name.equalsIgnoreCase(PlayerList::self->username));
    }},
    {3625, [](ScriptRun& s) { s.push(orNothing(ClanChat::owner).toTitleCase()); }},
    {3626, [](ScriptRun& s) {
        const ClanChat::Member* const one = memberAt(s);
        s.push(one == nullptr ? Text("") : one->worldName);
    }},
    {3627, [](ScriptRun& s) {
        const FriendsList::Friend* const one = friendAt(s);
        s.pushFlag(one != nullptr && one->sameGame);
    }},
    {3628, [](ScriptRun& s) { s.push(FriendsList::indexOf(nameOf(s.text()))); }},
    {3629, get<&client::country>},
};

// ---- The Grand Exchange ------------------------------------------------------------------------

template <int StockMarketOffer::* FIELD> void getOfOffer(ScriptRun& s) { s.push((*StockMarketManager::offers[s.number()]).*FIELD); }
template <int STATUS> void isOfferSo(ScriptRun& s) { s.pushFlag(StockMarketManager::offers[s.number()]->getStatus() == STATUS); }

const ScriptInstruction EXCHANGE[] = {
    {3903, [](ScriptRun& s) { s.push(StockMarketManager::offers[s.number()]->getType()); }},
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

bool mayTalk() { return LoginManager::staffModLevel != 0 || ((!LoginManager::playerUnderage || LoginManager::parentalChatConsent) && !LoginManager::mapQuickChat); }

// What can stand in front of a message, in English and in the user's language.
typedef LocalizedText L;
const Text* const COLORS[] = {&L::STABLE_CHATCOL0, &L::STABLE_CHATCOL1, &L::STABLE_CHATCOL2, &L::STABLE_CHATCOL3, &L::STABLE_CHATCOL4, &L::STABLE_CHATCOL5,
                              &L::STABLE_CHATCOL6, &L::STABLE_CHATCOL7, &L::STABLE_CHATCOL8, &L::STABLE_CHATCOL9, &L::STABLE_CHATCOL10, &L::STABLE_CHATCOL11};
const Text* const LOCAL_COLORS[] = {&L::CHATCOL0, &L::CHATCOL1, &L::CHATCOL2, &L::CHATCOL3, &L::CHATCOL4, &L::CHATCOL5,
                                    &L::CHATCOL6, &L::CHATCOL7, &L::CHATCOL8, &L::CHATCOL9, &L::CHATCOL10, &L::CHATCOL11};
const Text* const EFFECTS[] = {&L::STABLE_CHATEFFECT1, &L::STABLE_CHATEFFECT2, &L::STABLE_CHATEFFECT3, &L::STABLE_CHATEFFECT4, &L::STABLE_CHATEFFECTC5};
const Text* const LOCAL_EFFECTS[] = {&L::CHATEFFECT1, &L::CHATEFFECT2, &L::CHATEFFECT3, &L::CHATEFFECT4, &L::CHATEFFECT5};

// Takes one of them off the message. Returns which, or -1.
template <int N> int takeOff(Text& message, const Text* const (&words)[N], const Text* const (&localWords)[N]) {
    const Text lower = message.toLowerCase();
    for (const auto* some : {&words, &localWords}) {
        if (some == &localWords && client::language == 0) break;
        for (int i = 0; i < N; i++) {
            if (!lower.startsWith(*(*some)[i])) continue;
            message = message.substring((*some)[i]->length());
            return i;
        }
    }
    return -1;
}

void say(ScriptRun& s) {
    Text message = s.text();
    if (message.startsWith("::")) return Cheat::execute(message);
    if (!mayTalk()) return;
    const int color = takeOff(message, COLORS, LOCAL_COLORS), effect = takeOff(message, EFFECTS, LOCAL_EFFECTS);
    sendSized(ClientProt::MESSAGE_PUBLIC, [&](Packet& out) {
        out.p1(color == -1 ? 0 : color);
        out.p1(effect + 1);
        HuffmanCodec::chat->write(out, message);
    });
}

void tell(ScriptRun& s) {
    const Text* const t = s.texts(2);
    if (!mayTalk()) return;
    sendSized(ClientProt::MESSAGE_PRIVATE, [&](Packet& out) {
        out.p8(t[0].toBase37());
        HuffmanCodec::chat->write(out, t[1]);
    });
}

const int MESSAGES = 100;

// Of one of the last messages
template <Array<Text>* LINES> void getLine(ScriptRun& s) {
    const int index = s.number();
    s.push(index < MESSAGES ? orNothing((*LINES)[index]) : Text(""));
}

const ScriptInstruction CHAT[] = {
    {5000, get<&Chat::publicFilter>},
    {5001, [](ScriptRun& s) {
        const int* const n = s.numbers(3);
        Chat::publicFilter = n[0];
        Chat::privateFilter = n[1];
        Chat::tradeFilter = n[2];
        Packet& out = send(ClientProt::SET_CHATFILTERSETTINGS);
        for (int i = 0; i < 3; i++) out.p1(n[i]);
    }},
    {5002, [](ScriptRun& s) {  // reports a player
        const Text name = s.text();
        const int* const n = s.numbers(2);
        Packet& out = send(ClientProt::BUG_REPORT);
        out.p8(name.toBase37());
        out.p1(n[0] - 1);
        out.p1(n[1]);
    }},
    {5003, getLine<&Chat::messages>},
    {5004, [](ScriptRun& s) {
        const int index = s.number();
        s.push(index < MESSAGES && Chat::messages[index] != nullptr ? Chat::types[index] : -1);
    }},
    {5005, get<&Chat::privateFilter>},
    {5008, say},
    {5009, tell},
    {5010, getLine<&Chat::names>},
    {5011, getLine<&Chat::clans>},
    {5012, [](ScriptRun& s) {
        const int index = s.number();
        s.push(index < MESSAGES ? Chat::phraseIds[index] : -1);
    }},
    {5015, [](ScriptRun& s) {
        const bool isLoggedIn = PlayerList::self != nullptr && PlayerList::self->username != nullptr;
        s.push(isLoggedIn ? PlayerList::self->getName() : Player::usernameInput);
    }},
    {5016, get<&Chat::tradeFilter>},
    {5017, get<&Chat::size>},
};

// ---- Quick chat --------------------------------------------------------------------------------

// The phrase that the user puts together
Ref<QuickChatPhrase> phrase;

void writePhrase(Packet& out) {
    out.p2(phrase->id);
    phrase->type->encodeMessage(Protocol::outboundBuffer, phrase->values);
}

template <int TO_CLAN> void sayPhrase(ScriptRun&) {
    sendSized(ClientProt::MESSAGE_QUICKCHAT_PUBLIC, [](Packet& out) {
        out.p1(TO_CLAN);
        writePhrase(out);
    });
}

void setPhraseValue(ScriptRun& s) {
    const int* const n = s.numbers(2);
    phrase->values[n[0]] = n[1];
}

// Lists of a menu's or a phrase's: how many, and which
template <typename Types, typename Type, Array<int> Type::* NUMBERS> void countOf(ScriptRun& s) {
    const Array<int> all = (*Types::get(s.number())).*NUMBERS;
    s.push(all == nullptr ? 0 : all.length());
}
template <typename Types, typename Type, Array<int> Type::* NUMBERS> void oneOf(ScriptRun& s) {
    const int* const n = s.numbers(2);
    s.push(((*Types::get(n[0])).*NUMBERS)[n[1]]);
}
typedef QuickChatCatTypeList Menus;
typedef QuickChatCatType Menu;
typedef QuickChatPhraseTypeList Phrases;
typedef QuickChatPhraseType Phrase;

const ScriptInstruction QUICK_CHAT[] = {
    {5050, [](ScriptRun& s) { s.push(Menus::get(s.number())->description); }},
    {5051, countOf<Menus, Menu, &Menu::subcategories>},
    {5052, oneOf<Menus, Menu, &Menu::subcategories>},
    {5053, countOf<Menus, Menu, &Menu::phrases>},
    {5054, oneOf<Menus, Menu, &Menu::phrases>},
    {5055, [](ScriptRun& s) { s.push(Phrases::get(s.number())->getText()); }},
    {5056, countOf<Phrases, Phrase, &Phrase::automaticResponses>},
    {5057, oneOf<Phrases, Phrase, &Phrase::automaticResponses>},
    {5058, [](ScriptRun& s) {
        phrase = makeRef<QuickChatPhrase>();
        phrase->id = s.number();
        phrase->type = Phrases::get(phrase->id);
        phrase->values = Array<int>(phrase->type->getDynamicCommandCount());
    }},
    {5059, sayPhrase<0>},
    {5060, [](ScriptRun& s) {
        const Text name = s.text();
        sendSized(ClientProt::MESSAGE_QUICKCHAT_PRIVATE, [&](Packet& out) {
            out.p8(name.toBase37());
            writePhrase(out);
        });
    }},
    {5061, sayPhrase<1>},
    {5062, oneOf<Menus, Menu, &Menu::subcategoryShortcuts>},
    {5063, oneOf<Menus, Menu, &Menu::phraseShortcuts>},
    {5064, [](ScriptRun& s) {
        const int* const n = s.numbers(2);
        s.push(n[1] == -1 ? -1 : Menus::get(n[0])->getSubcategoryByShortcut(n[1]));
    }},
    {5065, [](ScriptRun& s) {
        const int* const n = s.numbers(2);
        s.push(n[1] == -1 ? -1 : Menus::get(n[0])->getPhraseByShortcut(n[1]));
    }},
    {5066, [](ScriptRun& s) { s.push(Phrases::get(s.number())->getDynamicCommandCount()); }},
    {5067, [](ScriptRun& s) {
        const int* const n = s.numbers(2);
        s.push(Phrases::get(n[0])->getDynamicCommand(n[1]));
    }},
    {5068, setPhraseValue},
    {5069, setPhraseValue},
    {5070, [](ScriptRun& s) {
        const int* const n = s.numbers(3);
        const Ref<Phrase> type = Phrases::get(n[0]);
        if (type->getDynamicCommand(n[1]) != 0) throw jvm::RuntimeException("bad command");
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
