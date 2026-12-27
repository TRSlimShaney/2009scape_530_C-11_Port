#include <cstdint>
#include <vector>

#include "config/QuickChatPhraseType.h"
#include "client/Client.h"
#include "config/QuickChatPhraseTypeList.h"
#include "core/Base37.h"
#include "core/HuffmanCodec.h"
#include "core/LocalizedText.h"
#include "core/Packet.h"
#include "graphics/Font.h"
#include "net/Protocol.h"
#include "net/ServerPackets.h"
#include "ui/Chat.h"
#include "ui/ClanChat.h"
#include "ui/FriendsList.h"
#include "ui/IgnoreList.h"
#include "ui/InterfaceList.h"
#include "world/Player.h"
#include "world/User.h"

namespace rt4 {

namespace {

Text nameOf(int64_t key) { return Base37::decode37(key).toTitleCase(); }

// What the server says about another player ends with one of these; the name is in front.
struct Notice {
    const char* ending;
    int type;       // for Chat
    bool isPlayer;  // someone who could be ignored
    bool hasText;   // between the name and the ending
};
const Notice NOTICES[] = {
    {":tradereq:", 4, true, false}, {":chalreq:", 8, true, true},     {":assistreq:", 10, true, false}, {":clan:", 11, false, false},
    {":trade:", 12, false, false},  {":assist:", 13, false, false},   {":duelstake:", 14, true, false}, {":duelfriend:", 15, true, false},
    {":clanreq:", 16, true, false}, {":allyreq:", 21, true, true},
};
enum { TRADE_REQUEST = 4, CLAN_NOTICE = 11 };

void readMessage(Packet& in, int) {
    const Text message = in.gjstr();
    for (const Notice& notice : NOTICES) {
        const Text ending = notice.ending;
        if (!message.endsWith(ending)) continue;
        if (theClient().user.inTutorialIsland != 0 && notice.type != CLAN_NOTICE) return;
        if (!notice.isPlayer) {
            theClient().chat.add("", notice.type, message.substring(0, message.indexOf(ending)));
            return;
        }
        const int nameEnd = message.indexOf(":");
        const Text name = message.substring(0, nameEnd);
        if (theClient().ignoreList.contains(name.toBase37())) return;
        const Text text = notice.hasText ? message.substring(nameEnd + 1, message.length() - ending.length()) : notice.type == TRADE_REQUEST ? LocalizedText::of(Phrase::TRADEREQ) : Text("");
        theClient().chat.add(name, notice.type, text);
        return;
    }
    theClient().chat.add("", 0, message);
}

// Messages of others have a number, as they can come more than once.
int64_t readNumber(Packet& in) {
    const int64_t high = in.g2();
    return (high << 32) + in.g3();
}

// Also remembers it
bool isWanted(int64_t number, int64_t sender, int rank, bool isQuickChat) {
    if (theClient().chat.isRepeated(number) || theClient().chat.isHidden(sender, rank, isQuickChat) || theClient().user.inTutorialIsland != 0) return false;
    theClient().chat.remember(number);
    return true;
}

Text readText(Packet& in) { return Font::escape(theClient().chatCodec->read(in).toSentenceCase()); }
Text readPhrase(int phrase) { return theClient().quickChatPhrases.get(phrase)->decodeMessage(theClient().protocol.inboundBuffer); }

void readPrivate(Packet& in, int) {
    const int64_t sender = in.g8(), number = readNumber(in);
    const int rank = in.g1();
    if (isWanted(number, sender, rank, false)) theClient().chat.add(Chat::crownOf(rank) + nameOf(sender), rank >= 1 && rank <= 3 ? 7 : 3, readText(in));
}

void readPrivatePhrase(Packet& in, int) {
    const int64_t sender = in.g8(), number = readNumber(in);
    const int rank = in.g1(), phrase = in.g2();
    if (isWanted(number, sender, rank, true)) theClient().chat.add(phrase, 18, readPhrase(phrase), nullptr, (rank == 3 ? Text("") : Chat::crownOf(rank)) + nameOf(sender));
}

// What the user sent
void readOwnPrivate(Packet& in, int) {
    const int64_t receiver = in.g8();
    theClient().chat.add(nameOf(receiver), 6, readText(in));
}

void readOwnPrivatePhrase(Packet& in, int) {
    const int64_t receiver = in.g8();
    const int phrase = in.g2();
    theClient().chat.add(phrase, 19, readPhrase(phrase), nullptr, nameOf(receiver));
}

void readClanMessage(Packet& in, int) {
    const int64_t sender = in.g8();
    in.g1b();
    const int64_t clan = in.g8(), number = readNumber(in);
    const int rank = in.g1();
    if (isWanted(number, sender, rank, false)) theClient().chat.add(-1, 9, readText(in), nameOf(clan), Chat::crownOf(rank) + nameOf(sender));
}

void readClanPhrase(Packet& in, int) {
    const int64_t sender = in.g8();
    in.g1b();
    const int64_t clan = in.g8(), number = readNumber(in);
    const int rank = in.g1(), phrase = in.g2();
    if (isWanted(number, sender, rank, true)) theClient().chat.add(phrase, 20, readPhrase(phrase), nameOf(clan), Chat::crownOf(rank) + nameOf(sender));
}

void setFilters(Packet& in, int) {
    theClient().chat.publicFilter = in.g1();
    theClient().chat.privateFilter = in.g1();
    theClient().chat.tradeFilter = in.g1();
}

// Friends and the clan

void setFriendsState(Packet& in, int) {
    theClient().friendsList.state = in.g1();
    theClient().friendsList.transmitAt = theClient().interfaces.transmitTimer;
}

void setFriend(Packet& in, int) {
    const int64_t packed = in.g8();
    FriendsList::Friend update;
    update.key = packed & INT64_MAX;
    update.sameGame = packed >= 0;
    update.world = in.g2();
    update.rank = in.g1();
    update.worldName = update.world > 0 ? in.gjstr() : Text("");
    update.name = nameOf(update.key);
    theClient().friendsList.update(update);
}

void setIgnored(Packet& in, int length) {
    theClient().ignoreList.all.clear();
    for (int left = length / 8; left > 0; left--) {
        const int64_t key = in.g8();
        theClient().ignoreList.all.push_back({key, Base37::decode37(key)});
    }
    theClient().friendsList.transmitAt = theClient().interfaces.transmitTimer;
}

void setClan(Packet& in, int) {
    theClient().clanChat.transmitAt = theClient().interfaces.transmitTimer;
    const int64_t owner = in.g8();
    if (owner == 0) {
        theClient().clanChat.owner = theClient().clanChat.name = nullptr;
        theClient().clanChat.members.clear();
        return;
    }
    theClient().clanChat.name = Base37::decode37(in.g8());
    theClient().clanChat.owner = Base37::decode37(owner);
    theClient().clanChat.minKick = in.g1b();
    const int size = in.g1();
    if (size == 255) return;  // the members stay the same
    std::vector<ClanChat::Member> members(size);
    for (ClanChat::Member& member : members) {
        member.key = in.g8();
        member.name = Base37::decode37(member.key);
        member.world = in.g2();
        member.rank = in.g1b();
        member.worldName = in.gjstr();
    }
    theClient().clanChat.setMembers(members);
}

void setClanMember(Packet& in, int) {
    const int64_t packed = in.g8();
    ClanChat::Member member;
    member.key = packed & INT64_MAX;
    member.name = Base37::decode37(member.key);
    member.world = in.g2();
    member.rank = in.g1b();
    if (packed < 0) {
        theClient().clanChat.removeMember(member.key, member.world);
    } else {
        member.worldName = in.gjstr();
        theClient().clanChat.updateMember(member);
    }
}

} // namespace

const std::vector<ServerPacket> ChatPackets::all = {
    {70, ServerPacket::BYTE, readMessage},
    {0, ServerPacket::BYTE, readPrivate},
    {247, ServerPacket::BYTE, readPrivatePhrase},
    {71, ServerPacket::BYTE, readOwnPrivate},
    {141, ServerPacket::BYTE, readOwnPrivatePhrase},
    {54, ServerPacket::BYTE, readClanMessage},
    {81, ServerPacket::BYTE, readClanPhrase},
    {232, 3, setFilters},
    {197, 1, setFriendsState},
    {62, ServerPacket::BYTE, setFriend},
    {126, ServerPacket::SHORT, setIgnored},
    {55, ServerPacket::SHORT, setClan},
    {196, ServerPacket::BYTE, setClanMember},
};

} // namespace rt4
