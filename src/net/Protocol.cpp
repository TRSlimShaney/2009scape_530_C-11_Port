#include "net/Protocol.h"

#include "audio/AreaSoundManager.h"
#include "audio/MusicPlayer.h"
#include "audio/SoundPlayer.h"
#include "audio/SynthSound.h"
#include "cache/FileOnDisk.h"
#include "cache/Js5.h"
#include "client/client.h"
#include "client/GameShell.h"
#include "config/BasType.h"
#include "ui/DelayedStateChange.h"
#include "config/Inv.h"
#include "config/LocType.h"
#include "config/NpcType.h"
#include "config/NpcTypeList.h"
#include "config/ObjType.h"
#include "config/ObjTypeList.h"
#include "config/PlayerSkillXpTable.h"
#include "config/Preferences.h"
#include "config/QuickChatPhrase.h"
#include "config/QuickChatPhraseType.h"
#include "config/QuickChatPhraseTypeList.h"
#include "config/SeqType.h"
#include "config/SeqTypeList.h"
#include "config/ServerActiveProperties.h"
#include "config/SpotAnimType.h"
#include "config/SpotAnimTypeList.h"
#include "config/VarcDomain.h"
#include "config/VarpDomain.h"
#include "core/Base37.h"
#include "core/Buffer.h"
#include "core/DateUtil.h"
#include "core/HashTable.h"
#include "core/HuffmanCodec.h"
#include "core/Text.h"
#include "core/LinkedList.h"
#include "core/LocalizedText.h"
#include "core/MathUtils.h"
#include "core/MonotonicClock.h"
#include "core/Node.h"
#include "core/Packet.h"
#include "core/ErrorLog.h"
#include "gamepad/PadControls.h"
#include "gamepad/PadKeys.h"
#include "graphics/Font.h"
#include "graphics/Fonts.h"
#include "graphics/GlRenderer.h"
#include "graphics/Sprite.h"
#include "graphics/Sprites.h"
#include "net/BufferedSocket.h"
#include "net/ClientProt.h"
#include "net/LoginManager.h"
#include "net/MapPackets.h"
#include "net/PeoplePackets.h"
#include "net/PrivilegedRequest.h"
#include "net/ReflectionCheck.h"
#include "net/ServerProt.h"
#include "net/SignLink.h"
#include "script/Cs1ScriptRunner.h"
#include "script/HookRequest.h"
#include "script/ScriptRunner.h"
#include "ui/Chat.h"
#include "ui/Cheat.h"
#include "ui/ClanChat.h"
#include "ui/ClanMember.h"
#include "ui/Component.h"
#include "ui/ComponentPointer.h"
#include "ui/Cross.h"
#include "ui/DisplayMode.h"
#include "ui/FriendsList.h"
#include "ui/IgnoreList.h"
#include "ui/InterfaceList.h"
#include "ui/Keyboard.h"
#include "ui/MapMarker.h"
#include "ui/MiniMap.h"
#include "ui/MiniMenu.h"
#include "ui/Mouse.h"
#include "ui/MouseRecorder.h"
#include "ui/MouseWheel.h"
#include "ui/OverheadChat.h"
#include "ui/StockMarketManager.h"
#include "ui/StockMarketOffer.h"
#include "ui/WorldMap.h"
#include "world/Camera.h"
#include "world/Effects.h"
#include "world/Entity.h"
#include "world/GroundItems.h"
#include "world/LocChanges.h"
#include "world/MapLoader.h"
#include "world/MapLocs.h"
#include "world/Npc.h"
#include "world/NpcList.h"
#include "world/PathFinder.h"
#include "world/PathingEntity.h"
#include "world/Player.h"
#include "world/PlayerAppearance.h"
#include "world/PlayerList.h"
#include "world/SceneGraph.h"
#include "jvm/JavaExternals.h"
#include "world/Tile.h"

namespace rt4 {

Ref<Packet> Protocol::inboundBuffer;
Ref<Packet> Protocol::outboundBuffer;
Array<int> Protocol::PACKET_LENGTHS = Array<int>{-1, 0, 8, 0, 2, 0, 0, 0, 0, 12, 0, 1, 0, 3, 7, 0, 15, 6, 0, 0, 4, 7, -2, -1, 2, 0, 2, 8, 0, 0, 0, 0,
    -2, 5, 0, 0, 8, 3, 6, 0, 0, 0, -1, 0, -1, 0, 0, 6, -2, 0, 12, 0, 0, 0, -1, -2, 10, 0, 0, 0, 3, 0, -1,
    0, 0, 5, 6, 0, 0, 8, -1, -1, 0, 8, 0, 0, 0, 0, 0, 0, 0, -1, 0, 0, 6, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0,
    0, 5, 0, 0, 0, 0, 5, 0, 0, -2, 0, 0, 0, 0, 0, 12, 2, 0, -2, -2, 20, 0, 0, 10, 0, 15, 0, -1, 0, 8, -2,
    0, 0, 0, 8, 0, 12, 0, 0, 7, 0, 0, 0, 0, 0, -1, -1, 0, 4, 5, 0, 0, 0, 6, 0, 0, 0, 0, 8, 9, 0, 0, 0, 2,
    -1, 0, -2, 0, 4, 14, 0, 0, 0, 24, 0, -2, 5, 0, 0, 0, 10, 0, 0, 4, 0, 0, 0, 0, 0, 0, 0, 6, 0, 0, 0, 2,
    1, 0, 0, 2, -1, 1, 0, 0, 0, 0, 14, 0, 0, 0, 0, 10, 5, 0, 0, 0, 0, 0, -2, 0, 0, 9, 0, 0, 8, 0, 0, 0, 0,
    -2, 6, 0, 0, 0, -2, 0, 3, 0, 1, 7, 0, 0, 0, 0, 3, 0, 0, 0, 0, 0, 0, -1, 0, 0, 0, 0, 0, 3, 0, 0};
Ref<BufferedSocket> Protocol::socket;
Ref<PrivilegedRequest> Protocol::socketRequest;
int Protocol::verifyId = 0;
int Protocol::opcode = 0;
int Protocol::length = 0;
int Protocol::mouseIdleSamples = 0;
bool Protocol::verifyIdChanged = false;
int Protocol::opcode4 = 0;
int Protocol::opcode3 = 0;
int Protocol::opcode2 = 0;
Ref<Component> Protocol::tooltipComponent;
int Protocol::tooltipTimer = 0;
bool Protocol::cameraPositionChanged = true;
int Protocol::logoutOnDisconnectTimer = 0;
Ref<BufferedSocket> Protocol::previousSocket;
int Protocol::sceneDelta = 0;
int Protocol::cameraSendCooldown = 0;
int Protocol::viewportWalkState = 0;
bool Protocol::prevFocus = true;
Ref<PrivilegedRequest> Protocol::openUrlRequest;
bool Protocol::newTab;
int Protocol::ticksSinceWrite = 0;

bool Protocol::readPacketInternal() {
    if (socket == nullptr) {
        return false;
    }
    int available = socket->available();
    if (available == 0) {
        return false;
    }
    if (opcode == -1) {
        available--;
        socket->read(0, 1, inboundBuffer->data);
        inboundBuffer->offset = 0;
        opcode = inboundBuffer->g1isaac();
        length = PACKET_LENGTHS[opcode];
    }
    if (length == -1) {
        if (available <= 0) {
            return false;
        }
        socket->read(0, 1, inboundBuffer->data);
        available--;
        length = inboundBuffer->data[0] & 0xFF;
    } else if (length == -2) {
        if (available <= 1) {
            return false;
        }
        available -= 2;
        socket->read(0, 2, inboundBuffer->data);
        inboundBuffer->offset = 0;
        length = inboundBuffer->g2();
    }
    if (length > available) {
        return false;
    }
    inboundBuffer->offset = 0;
    socket->read(0, length, inboundBuffer->data);
    opcode4 = opcode3;
    opcode3 = opcode2;
    opcode2 = opcode;
    LoginManager::ticksSinceLastPacket = 0;
    if (opcode == ServerProt::VARP_SMALL) {
        int id = inboundBuffer->g2add();
        int8_t value = inboundBuffer->g1bneg();
        VarpDomain::set((int)value, id);
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::RUN_CS2) {
        int tracknum = inboundBuffer->g2();
        Text argTypes = inboundBuffer->gjstr();
        ScriptCall scriptArgs(argTypes.length() + 1);
        for (int i = argTypes.length() - 1; i >= 0; i--) {
            if (argTypes.charAt(i) == 115) {
                scriptArgs[i + 1] = inboundBuffer->gjstr();
            } else {
                scriptArgs[i + 1] = inboundBuffer->g4();
            }
        }
        scriptArgs[0] = inboundBuffer->g4();
        setVerifyId(tracknum);
        Ref<HookRequest> request = makeRef<HookRequest>();
        request->arguments = scriptArgs;
        ScriptRunner::run(request);
        PadKeys::script(scriptArgs[0].number);  // not in Java
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::MESSAGE_GAME) {
        Text message = inboundBuffer->gjstr();
        if (message.endsWith(":tradereq:")) {
            Text name = message.substring(0, message.indexOf(":"));
            int64_t name37 = name.toBase37();
            bool ignored = false;
            for (int i = 0; i < IgnoreList::size; i++) {
                if (IgnoreList::encodedUsernames[i] == name37) {
                    ignored = true;
                    break;
                }
            }
            if (!ignored && Player::inTutorialIsland == 0) {
                Chat::add(name, 4, LocalizedText::TRADEREQ);
            }
        } else if (message.endsWith(":chalreq:")) {
            Text name = message.substring(0, message.indexOf(":"));
            int64_t name37 = name.toBase37();
            bool ignored = false;
            for (int i = 0; i < IgnoreList::size; i++) {
                if (IgnoreList::encodedUsernames[i] == name37) {
                    ignored = true;
                    break;
                }
            }
            if (!ignored && Player::inTutorialIsland == 0) {
                Text detail = message.substring(message.indexOf(":") + 1, message.length() - 9);
                Chat::add(name, 8, detail);
            }
        } else if (message.endsWith(":assistreq:")) {
            Text name = message.substring(0, message.indexOf(":"));
            int64_t name37 = name.toBase37();
            bool ignored = false;
            for (int i = 0; i < IgnoreList::size; i++) {
                if (name37 == IgnoreList::encodedUsernames[i]) {
                    ignored = true;
                    break;
                }
            }
            if (!ignored && Player::inTutorialIsland == 0) {
                Chat::add(name, 10, "");
            }
        } else if (message.endsWith(":clan:")) {
            Text name = message.substring(0, message.indexOf(":clan:"));
            Chat::add("", 11, name);
        } else if (message.endsWith(":trade:")) {
            Text name = message.substring(0, message.indexOf(":trade:"));
            if (Player::inTutorialIsland == 0) {
                Chat::add("", 12, name);
            }
        } else if (message.endsWith(":assist:")) {
            Text name = message.substring(0, message.indexOf(":assist:"));
            if (Player::inTutorialIsland == 0) {
                Chat::add("", 13, name);
            }
        } else if (message.endsWith(":duelstake:")) {
            Text name = message.substring(0, message.indexOf(":"));
            int64_t name37 = name.toBase37();
            bool ignored = false;
            for (int i = 0; i < IgnoreList::size; i++) {
                if (name37 == IgnoreList::encodedUsernames[i]) {
                    ignored = true;
                    break;
                }
            }
            if (!ignored && Player::inTutorialIsland == 0) {
                Chat::add(name, 14, "");
            }
        } else if (message.endsWith(":duelfriend:")) {
            Text name = message.substring(0, message.indexOf(":"));
            int64_t name37 = name.toBase37();
            bool ignored = false;
            for (int i = 0; i < IgnoreList::size; i++) {
                if (IgnoreList::encodedUsernames[i] == name37) {
                    ignored = true;
                    break;
                }
            }
            if (!ignored && Player::inTutorialIsland == 0) {
                Chat::add(name, 15, "");
            }
        } else if (message.endsWith(":clanreq:")) {
            Text name = message.substring(0, message.indexOf(":"));
            int64_t name37 = name.toBase37();
            bool ignored = false;
            for (int i = 0; i < IgnoreList::size; i++) {
                if (name37 == IgnoreList::encodedUsernames[i]) {
                    ignored = true;
                    break;
                }
            }
            if (!ignored && Player::inTutorialIsland == 0) {
                Chat::add(name, 16, "");
            }
        } else if (message.endsWith(":allyreq:")) {
            Text name = message.substring(0, message.indexOf(":"));
            int64_t name37 = name.toBase37();
            bool ignored = false;
            for (int i = 0; i < IgnoreList::size; i++) {
                if (IgnoreList::encodedUsernames[i] == name37) {
                    ignored = true;
                    break;
                }
            }
            if (!ignored && Player::inTutorialIsland == 0) {
                Text detail = message.substring(message.indexOf(":") + 1, message.length() - 9);
                Chat::add(name, 21, detail);
            }
        } else {
            Chat::add("", 0, message);
        }
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::IF_SETTEXT3) {
        int id = inboundBuffer->ig2();
        int tracknum = inboundBuffer->g2add();
        Text value = inboundBuffer->gjstr();
        setVerifyId(tracknum);
        DelayedStateChange::fromServer(DelayedStateChange::VARC_STRING, id, value);
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::UPDATE_ZONE_PARTIAL_ENCLOSED) {
        SceneGraph::currentChunkY = inboundBuffer->g1add();
        SceneGraph::currentChunkX = inboundBuffer->g1sub();
        while (length > inboundBuffer->offset) {
            opcode = inboundBuffer->g1();
            MapPackets::readZoneChange(opcode, *inboundBuffer);
        }
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::CLEAR_MINIMAP_FLAG) {
        opcode = -1;
        MiniMap::flagX = 0;
        return true;
    } else if (opcode == ServerProt::IF_SETSCROLLPOS) {
        int id = inboundBuffer->mg4();
        int pos = inboundBuffer->ig2();
        int tracknum = inboundBuffer->g2();
        setVerifyId(tracknum);
        DelayedStateChange::fromServer(DelayedStateChange::SCROLL, id, pos);
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::CLAN_QUICK_CHAT) {
        int64_t name37 = inboundBuffer->g8();
        inboundBuffer->g1b();
        int64_t clan37 = inboundBuffer->g8();
        int top = inboundBuffer->g2();
        int bot = inboundBuffer->g3();
        int rights = inboundBuffer->g1();
        int quickchatId = inboundBuffer->g2();
        bool ignored = false;
        int64_t messageId = ((int64_t)top << 32) + bot;
        int n = 0;
        while (true) {
            if (n < 100) {
                if (messageId != Chat::recentMessages[n]) {
                    n++;
                    continue;
                }
                ignored = true;
                break;
            }
            if (rights <= 1) {
                for (n = 0; n < IgnoreList::size; n++) {
                    if (IgnoreList::encodedUsernames[n] == name37) {
                        ignored = true;
                        goto check_break1;
                    }
                }
            }
            break;
        }
        check_break1:;
        if (!ignored && Player::inTutorialIsland == 0) {
            Chat::recentMessages[Chat::messageCounter] = messageId;
            Chat::messageCounter = (Chat::messageCounter + 1) % 100;
            Text message = QuickChatPhraseTypeList::get(quickchatId)->decodeMessage(inboundBuffer);
            if ((rights == 2) || (rights == 3)) {
                Chat::add(quickchatId, 20, message, Base37::decode37(clan37).toTitleCase(), "<img=1>" + Base37::decode37(name37).toTitleCase());
            } else if (rights == 1) {
                Chat::add(quickchatId, 20, message, Base37::decode37(clan37).toTitleCase(), "<img=0>" + Base37::decode37(name37).toTitleCase());
            } else {
                Chat::add(quickchatId, 20, message, Base37::decode37(clan37).toTitleCase(), Base37::decode37(name37).toTitleCase());
            }
        }
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::JOIN_CLAN_CHAT) {
        ClanChat::transmitAt = InterfaceList::transmitTimer;
        int64_t owner37 = inboundBuffer->g8();
        if (owner37 == INT64_C(0)) {
            ClanChat::owner = nullptr;
            opcode = -1;
            ClanChat::name = nullptr;
            ClanChat::members = nullptr;
            ClanChat::size = 0;
            return true;
        }
        int64_t name37 = inboundBuffer->g8();
        ClanChat::name = Base37::decode37(name37);
        ClanChat::owner = Base37::decode37(owner37);
        ClanChat::minKick = inboundBuffer->g1b();
        int clanSize = inboundBuffer->g1();
        if (clanSize == 255) {
            opcode = -1;
            return true;
        }
        ClanChat::size = clanSize;
        Array<Ref<ClanMember>> members = Array<Ref<ClanMember>>(100);
        for (int i = 0; i < ClanChat::size; i++) {
            members[i] = makeRef<ClanMember>();
            members[i]->key = inboundBuffer->g8();
            members[i]->username = Base37::decode37(members[i]->key);
            members[i]->world = inboundBuffer->g2();
            members[i]->rank = inboundBuffer->g1b();
            members[i]->worldName = inboundBuffer->gjstr();
            if (members[i]->key == Player::name37) {
                ClanChat::rank = members[i]->rank;
            }
        }
        int count = ClanChat::size;
        while (count > 0) {
            bool sorted = true;
            count--;
            for (int i = 0; i < count; i++) {
                if (members[i]->username.compare(members[i + 1]->username) > 0) {
                    sorted = false;
                    Ref<ClanMember> member = members[i];
                    members[i] = members[i + 1];
                    members[i + 1] = member;
                }
            }
            if (sorted) {
                break;
            }
        }
        ClanChat::members = members;
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::LAST_LOGIN_INFO) {
        int ip32 = inboundBuffer->img4();
        Player::lastLogAddress = GameShell::signLink->getReverseDns(ip32);
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::PLAYER_INFO) {
        PeoplePackets::readPlayers(*inboundBuffer, length);
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::IF_SETTEXT2) {
        int tracknum = inboundBuffer->g2();
        Text text = inboundBuffer->gjstr();
        int id = inboundBuffer->ig2add();
        setVerifyId(tracknum);
        DelayedStateChange::fromServer(DelayedStateChange::VARC_STRING, id, text);
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::CHAT_FILTER_SETTINGS) {
        Chat::publicFilter = inboundBuffer->g1();
        Chat::privateFilter = inboundBuffer->g1();
        Chat::tradeFilter = inboundBuffer->g1();
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::SET_INTERACTION) {
        int cursor = inboundBuffer->ig2add();
        if (cursor == 65535) {
            cursor = -1;
        }
        int top = inboundBuffer->g1();
        int optId = inboundBuffer->g1();
        Text option = inboundBuffer->gjstr();
        if (optId >= 1 && optId <= 8) {
            if (option.equalsIgnoreCase("null")) {
                option = nullptr;
            }
            Player::options[optId - 1] = option;
            Player::cursors[optId - 1] = cursor;
            Player::secondaryOptions[optId - 1] = top == 0;
        }
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::VARP_LARGE) {
        int value = inboundBuffer->g4();
        int id = inboundBuffer->g2add();
        VarpDomain::set(value, id);
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::IF_SETHIDE) {
        int hidden = inboundBuffer->g1neg();
        int tracknum = inboundBuffer->g2();
        int id = inboundBuffer->ig4();
        setVerifyId(tracknum);
        DelayedStateChange::fromServer(DelayedStateChange::HIDDEN, id, hidden);
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::IF_OPENSUB) {
        int parent = inboundBuffer->ig2add();
        int reset = inboundBuffer->g1add();
        int tracknum = inboundBuffer->ig2add();
        setVerifyId(tracknum);
        if (reset == 2) {
            WorldMap::reset();
        }
        InterfaceList::topLevelInterface = parent;
        InterfaceList::resetAnimations(parent);
        InterfaceList::layoutTopLevel(false);
        InterfaceList::runOnLoadScripts(InterfaceList::topLevelInterface);
        for (int i = 0; i < 100; i++) {
            InterfaceList::rectangleDirty[i] = true;
        }
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::CLIENT_SETVARC_LARGE) {
        int tracknum = inboundBuffer->ig2add();
        int value = inboundBuffer->g4();
        int id = inboundBuffer->g2add();
        setVerifyId(tracknum);
        DelayedStateChange::fromServer(DelayedStateChange::VARC, id, value);
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::MESSAGE_QUICKCHAT_PRIVATE_ECHO) {
        int64_t name37 = inboundBuffer->g8();
        int chatId = inboundBuffer->g2();
        Text message = QuickChatPhraseTypeList::get(chatId)->decodeMessage(inboundBuffer);
        Chat::add(chatId, 19, message, nullptr, Base37::decode37(name37).toTitleCase());
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::UPDATE_UID192) {
        writeRandom(inboundBuffer);
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::RESET_CLIENT_VARCACHE) {
        VarpDomain::reset();
        InterfaceList::redrawActiveInterfaces();
        VarpDomain::updates.addAll();
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::CAM_LOOKAT) {
        int tracknum = inboundBuffer->g2();
        int tx = inboundBuffer->g1();
        int tz = inboundBuffer->g1();
        int cy = inboundBuffer->g2();
        int step = inboundBuffer->g1();
        int dur = inboundBuffer->g1();
        setVerifyId(tracknum);
        Camera::lookAt({tx, tz, cy, step, dur});
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::IF_SETANIM) {
        int id = inboundBuffer->mg4();
        int value = inboundBuffer->ig2b();
        int tracknum = inboundBuffer->g2add();
        setVerifyId(tracknum);
        DelayedStateChange::fromServer(DelayedStateChange::ANIMATION, id, value);
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::WIDGETSTRUCT_SETTING) {
        int value = inboundBuffer->ig2add();
        int parent = inboundBuffer->ig4();
        int tracknum = inboundBuffer->g2add();
        int end = inboundBuffer->ig2();
        if (end == 65535) {
            end = -1;
        }
        int start = inboundBuffer->g2add();
        if (start == 65535) {
            start = -1;
        }
        setVerifyId(tracknum);
        Ref<ServerActiveProperties> properties;
        for (int slot = start; slot <= end; slot++) {
            int64_t ptr = (int64_t)slot + ((int64_t)parent << 32);
            Ref<ServerActiveProperties> prev = InterfaceList::properties->get(ptr);
            if (prev != nullptr) {
                properties = makeRef<ServerActiveProperties>(prev->events, value);
                prev->unlink();
            } else if (slot == -1) {
                properties = makeRef<ServerActiveProperties>(InterfaceList::getComponent(parent)->properties->events, value);
            } else {
                properties = makeRef<ServerActiveProperties>(0, value);
            }
            InterfaceList::properties->put(properties, ptr);
        }
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::SPOTANIM_ENTITY) {
        int delay = inboundBuffer->g2();
        int height = inboundBuffer->ig2();
        int target = inboundBuffer->img4();
        int gfxId = inboundBuffer->ig2add();
        if (target >> 30 == 0) {
            Ref<PathingEntity> entity;
            if (target >> 29 != 0) entity = NpcList::npcs[target & 0xFFFF];
            else if (target >> 28 != 0) entity = PlayerList::withServerId(target & 0xFFFF);
            if (entity != nullptr) entity->showSpot(gfxId == 65535 ? -1 : gfxId, height, delay);
        } else {
            int plane = (target >> 28) & 0x3;
            int posX = ((target >> 14) & 0x3FFF) - Camera::originX;
            int posY = (target & 0x3FFF) - Camera::originY;
            if (posX >= 0 && posY >= 0 && posX < 104 && posY < 104) {
                Effects::show(gfxId, plane, posX * 128 + 64, posY * 128 + 64, height, delay);
            }
        }
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::INTERFACE_ANIMATE_ROTATE) {
        int ptr = inboundBuffer->mg4();
        int tracknum = inboundBuffer->g2add();
        int pitchStep = inboundBuffer->g2();
        int yawStep = inboundBuffer->g2add();
        setVerifyId(tracknum);
        DelayedStateChange::fromServer(DelayedStateChange::ROTATION, ptr, yawStep + (pitchStep << 16));
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::UPDATE_STAT) {
        InterfaceList::redrawActiveInterfaces();
        int level = inboundBuffer->g1add();
        int xp = inboundBuffer->img4();
        int skill = inboundBuffer->g1();
        PlayerSkillXpTable::experience[skill] = xp;
        PlayerSkillXpTable::boostedLevels[skill] = level;
        PlayerSkillXpTable::baseLevels[skill] = PlayerSkillXpTable::levelAt(xp);
        PlayerSkillXpTable::updates.add(skill);
        opcode = -1;
        return true;
    } else if ((opcode == ServerProt::MAP_PROJANIM) || (opcode == ServerProt::MAP_PROJANIM_3) || (opcode == ServerProt::SOUND_AREA) || (opcode == ServerProt::OBJ_COUNT) || (opcode == ServerProt::LOC_ADD_CHANGE) || (opcode == ServerProt::OBJ_ADD) || (opcode == ServerProt::SPOTANIM_SPECIFIC) || (opcode == ServerProt::MAP_PROJANIM_2) || (opcode == ServerProt::OBJ_DEL) || (opcode == ServerProt::OBJ_REVEAL) || (opcode == ServerProt::LOC_ANIM) || (opcode == ServerProt::LOC_DEL) || (opcode == ServerProt::LOC_ADD)) {
        MapPackets::readZoneChange(opcode, *inboundBuffer);
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::IF_CLOSESUB) {
        int tracknum = inboundBuffer->g2();
        int id = inboundBuffer->g4();
        setVerifyId(tracknum);
        Ref<ComponentPointer> pointer = InterfaceList::openInterfaces->get((int64_t)id);
        if (pointer != nullptr) {
            InterfaceList::closeInterface(true, pointer);
        }
        if (Cs1ScriptRunner::pleaseWaitComponent != nullptr) {
            InterfaceList::redraw(Cs1ScriptRunner::pleaseWaitComponent);
            Cs1ScriptRunner::pleaseWaitComponent = nullptr;
        }
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::CAM_FORCEANGLE) {
        int yaw = inboundBuffer->ig2();
        int tracknum = inboundBuffer->g2();
        int pitch = inboundBuffer->g2();
        setVerifyId(tracknum);
        Camera::setAngles(pitch, yaw);
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::IF_SETANGLE) {
        int pitch = inboundBuffer->g2();
        int tracknum = inboundBuffer->g2add();
        int scale = inboundBuffer->ig2add();
        int yaw = inboundBuffer->ig2add();
        int ptr = inboundBuffer->g4();
        setVerifyId(tracknum);
        DelayedStateChange::fromServer(DelayedStateChange::VIEW, ptr, pitch, yaw, scale);
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::UPDATE_ZONE_FULL_FOLLOWS) {
        SceneGraph::currentChunkX = inboundBuffer->g1();
        SceneGraph::currentChunkY = inboundBuffer->g1neg();
        for (int x = SceneGraph::currentChunkX; x < SceneGraph::currentChunkX + 8; x++) {
            for (int y = SceneGraph::currentChunkY; y < SceneGraph::currentChunkY + 8; y++) {
                GroundItems::clear(x, y);
            }
        }
        LocChanges::undo(Player::plane, SceneGraph::currentChunkX, SceneGraph::currentChunkY, 8);
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::UPDATE_INV_CLEAR) {
        int id = inboundBuffer->mg4();
        Ref<Component> component = InterfaceList::getComponent(id);
        for (int i = 0; i < component->objTypes.length(); i++) {
            component->objTypes[i] = -1;
            component->objTypes[i] = 0;
        }
        InterfaceList::redraw(component);
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::IF_SETMODEL) {
        int id = inboundBuffer->ig4();
        int tracknum = inboundBuffer->ig2add();
        int modelId = inboundBuffer->g2add();
        if (modelId == 65535) {
            modelId = -1;
        }
        setVerifyId(tracknum);
        DelayedStateChange::fromServer(DelayedStateChange::MODEL, id, 1, -1, modelId);
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::SET_MINIMAP_STATE) {
        MiniMap::state = inboundBuffer->g1();
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::TELEPORT_LOCAL_PLAYER) {
        int pos1 = inboundBuffer->g1sub();
        int flags = inboundBuffer->g1add();
        int pos2 = inboundBuffer->g1();
        Player::plane = flags >> 1;
        PlayerList::self->teleport(pos1, pos2, (flags & 0x1) == 1);
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::UPDATE_FRIENDLIST) {
        int64_t name37 = inboundBuffer->g8();
        int worldId = inboundBuffer->g2();
        int x = inboundBuffer->g1();
        bool ignored = true;
        if (name37 < INT64_C(0)) {
            name37 &= INT64_C(9223372036854775807);
            ignored = false;
        }
        Text worldName = "";
        if (worldId > 0) {
            worldName = inboundBuffer->gjstr();
        }
        Text name = Base37::decode37(name37).toTitleCase();
        for (int i = 0; i < FriendsList::size; i++) {
            if (name37 == FriendsList::encodedUsernames[i]) {
                if (worldId != FriendsList::worlds[i]) {
                    FriendsList::worlds[i] = worldId;
                    if (worldId > 0) {
                        Chat::add("", 5, name + LocalizedText::FRIENDLOGIN);
                    }
                    if (worldId == 0) {
                        Chat::add("", 5, name + LocalizedText::FRIENDLOGOUT);
                    }
                }
                FriendsList::worldNames[i] = worldName;
                FriendsList::ranks[i] = x;
                name = nullptr;
                FriendsList::sameGame[i] = ignored;
                break;
            }
        }
        if (name != nullptr && FriendsList::size < 200) {
            FriendsList::encodedUsernames[FriendsList::size] = name37;
            FriendsList::usernames[FriendsList::size] = name;
            FriendsList::worlds[FriendsList::size] = worldId;
            FriendsList::worldNames[FriendsList::size] = worldName;
            FriendsList::ranks[FriendsList::size] = x;
            FriendsList::sameGame[FriendsList::size] = ignored;
            FriendsList::size++;
        }
        FriendsList::transmitAt = InterfaceList::transmitTimer;
        int friendCount = FriendsList::size;
        while (friendCount > 0) {
            friendCount--;
            bool sorting = true;
            for (int i = 0; i < friendCount; i++) {
                if ((FriendsList::worlds[i] != Player::worldId && Player::worldId == FriendsList::worlds[i + 1]) || (FriendsList::worlds[i] == 0 && FriendsList::worlds[i + 1] != 0)) {
                    sorting = false;
                    int tmpWorld = FriendsList::worlds[i];
                    FriendsList::worlds[i] = FriendsList::worlds[i + 1];
                    FriendsList::worlds[i + 1] = tmpWorld;
                    Text tmpWorldName = FriendsList::worldNames[i];
                    FriendsList::worldNames[i] = FriendsList::worldNames[i + 1];
                    FriendsList::worldNames[i + 1] = tmpWorldName;
                    Text tmpUsername = FriendsList::usernames[i];
                    FriendsList::usernames[i] = FriendsList::usernames[i + 1];
                    FriendsList::usernames[i + 1] = tmpUsername;
                    int64_t tmpEncoded = FriendsList::encodedUsernames[i];
                    FriendsList::encodedUsernames[i] = FriendsList::encodedUsernames[i + 1];
                    FriendsList::encodedUsernames[i + 1] = tmpEncoded;
                    int tmpRank = FriendsList::ranks[i];
                    FriendsList::ranks[i] = FriendsList::ranks[i + 1];
                    FriendsList::ranks[i + 1] = tmpRank;
                    bool tmpSameGame = FriendsList::sameGame[i];
                    FriendsList::sameGame[i] = FriendsList::sameGame[i + 1];
                    FriendsList::sameGame[i + 1] = tmpSameGame;
                }
            }
            if (sorting) {
                break;
            }
        }
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::SET_WALK_TEXT) {
        if (length == 0) {
            MiniMenu::walkText = LocalizedText::WALKHERE;
        } else {
            MiniMenu::walkText = inboundBuffer->gjstr();
        }
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::FORCE_VARP_REFRESH) {
        VarpDomain::restoreAll();
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::CAMERA_DETACH) {
        int tracknum = inboundBuffer->g2();
        int type = inboundBuffer->g1();
        int modelId = inboundBuffer->g1();
        int counter = inboundBuffer->g2();
        int speed = inboundBuffer->g1();
        int accel = inboundBuffer->g1();
        setVerifyId(tracknum);
        Camera::goTo({type, modelId, counter, speed, accel}, true);
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::MESSAGE_QUICKCHAT_PRIVATE) {
        int64_t name = inboundBuffer->g8();
        int top = inboundBuffer->g2();
        int bot = inboundBuffer->g3();
        int rights = inboundBuffer->g1();
        int chatId = inboundBuffer->g2();
        bool ignore = false;
        int64_t messageId = ((int64_t)top << 32) + bot;
        int ix = 0;
        while (true) {
            if (ix < 100) {
                if (messageId != Chat::recentMessages[ix]) {
                    ix++;
                    continue;
                }
                ignore = true;
                break;
            }
            if (rights <= 1) {
                for (ix = 0; ix < IgnoreList::size; ix++) {
                    if (name == IgnoreList::encodedUsernames[ix]) {
                        ignore = true;
                        goto check_break2;
                    }
                }
            }
            break;
        }
        check_break2:;
        if (!ignore && Player::inTutorialIsland == 0) {
            Chat::recentMessages[Chat::messageCounter] = messageId;
            Chat::messageCounter = (Chat::messageCounter + 1) % 100;
            Text message = QuickChatPhraseTypeList::get(chatId)->decodeMessage(inboundBuffer);
            if (rights == 2) {
                Chat::add(chatId, 18, message, nullptr, "<img=1>" + Base37::decode37(name).toTitleCase());
            } else if (rights == 1) {
                Chat::add(chatId, 18, message, nullptr, "<img=0>" + Base37::decode37(name).toTitleCase());
            } else {
                Chat::add(chatId, 18, message, nullptr, Base37::decode37(name).toTitleCase());
            }
        }
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::SWITCH_WIDGET) {
        int source = inboundBuffer->img4();
        int tracknum = inboundBuffer->g2add();
        int target = inboundBuffer->img4();
        setVerifyId(tracknum);
        Ref<ComponentPointer> src = InterfaceList::openInterfaces->get((int64_t)source);
        Ref<ComponentPointer> tgt = InterfaceList::openInterfaces->get((int64_t)target);
        if (tgt != nullptr) {
            InterfaceList::closeInterface((src == nullptr) || (tgt->interfaceId != src->interfaceId), tgt);
        }
        if (src != nullptr) {
            src->unlink();
            InterfaceList::openInterfaces->put(src, (int64_t)target);
        }
        Ref<Component> component = InterfaceList::getComponent(source);
        if (component != nullptr) {
            InterfaceList::redraw(component);
        }
        component = InterfaceList::getComponent(target);
        if (component != nullptr) {
            InterfaceList::redraw(component);
            InterfaceList::layoutComponent(component, true);
        }
        if (InterfaceList::topLevelInterface != -1) {
            InterfaceList::runScripts(1, InterfaceList::topLevelInterface);
        }
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::CAM_SHAKE) {
        int tracknum = inboundBuffer->g2();
        int cameraId = inboundBuffer->g1();
        int jitter = inboundBuffer->g1();
        int amplitude = inboundBuffer->g1();
        int frequency = inboundBuffer->g1();
        int shake4 = inboundBuffer->g2();
        setVerifyId(tracknum);
        Camera::shakes[cameraId] = {true, jitter, amplitude, frequency, shake4};
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::IF_SETCOLOUR) {
        int id = inboundBuffer->img4();
        int tracknum = inboundBuffer->g2add();
        int color = inboundBuffer->ig2add();
        setVerifyId(tracknum);
        DelayedStateChange::fromServer(DelayedStateChange::COLOR, id, color);
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::UPDATE_REBOOT_TIMER) {
        Player::rebootTimer = inboundBuffer->g2() * 30;
        opcode = -1;
        InterfaceList::miscTransmitAt = InterfaceList::transmitTimer;
        return true;
    } else if (opcode == ServerProt::REFLECTION_CHEAT_CHECK) {
        ReflectionCheck::push(GameShell::signLink, inboundBuffer, length);
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::CLIENT_SETVARC_SMALL) {
        int tracknum = inboundBuffer->ig2();
        int value = inboundBuffer->g1neg();
        int id = inboundBuffer->ig2add();
        setVerifyId(tracknum);
        DelayedStateChange::fromServer(DelayedStateChange::VARC, id, value);
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::UPDATE_RUNENERGY) {
        InterfaceList::redrawActiveInterfaces();
        Player::runEnergy = inboundBuffer->g1();
        InterfaceList::miscTransmitAt = InterfaceList::transmitTimer;
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::GAME_FRAME_UNK) {
        if (InterfaceList::topLevelInterface != -1) {
            InterfaceList::runScripts(0, InterfaceList::topLevelInterface);
        }
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::DELETE_INVENTORY) {
        int id = inboundBuffer->ig2();
        Inv::delete_(id);
        Inv::updates.add(id & 0x7FFF);
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::NPC_ANIM_SPECIFIC) {
        int npcId = inboundBuffer->ig2();
        int value = inboundBuffer->g1sub();
        int seqId = inboundBuffer->g2();
        Ref<Npc> npc = NpcList::npcs[npcId];
        if (npc != nullptr) {
            npc->act(seqId, value);
        }
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::UPDATE_RUNWEIGHT) {
        InterfaceList::redrawActiveInterfaces();
        Player::weight = inboundBuffer->g2b();
        InterfaceList::miscTransmitAt = InterfaceList::transmitTimer;
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::MESSAGE_PRIVATE_ECHO) {
        int64_t name37 = inboundBuffer->g8();
        Text message = Font::escape(HuffmanCodec::chat->read(*inboundBuffer).toSentenceCase());
        Chat::add(Base37::decode37(name37).toTitleCase(), 6, message);
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::URL_OPEN) {
        if (GameShell::fullScreenFrame != nullptr) {
            DisplayMode::setWindowMode(false, Preferences::favoriteWorlds, -1, -1);
        }
        Array<int8_t> data = Array<int8_t>(length);
        inboundBuffer->gBytesIsaac(data, length);
        Text url = Text::fromBytes(data, 0, length);
        if (GameShell::frame == nullptr && ((SignLink::clientMode == 3) || !jvm::startsWith(SignLink::osName, jvm::String("win")) || client::haveIe6)) {
            ScriptRunner::openUrl(url, true);
        } else {
            ScriptRunner::url = url;
            newTab = true;
            openUrlRequest = GameShell::signLink->openUrl(jvm::newStringLatin1(url.toByteArray()));
        }
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::GENERATE_CHAT_HEAD_FROM_BODY) {
        int tracknum = inboundBuffer->g2add();
        int id = inboundBuffer->mg4();
        int value1 = inboundBuffer->ig2add();
        int value2 = inboundBuffer->ig2();
        int value3 = inboundBuffer->ig2add();
        setVerifyId(tracknum);
        DelayedStateChange::fromServer(DelayedStateChange::MODEL, id, 7, value1, (value2 << 16) | value3);
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::VARBIT_SMALL) {
        int value = inboundBuffer->g1add();
        int id = inboundBuffer->ig2();
        VarpDomain::setVarbit(value, id);
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::IF_OPENTOP) {
        int type = inboundBuffer->g1();
        int pointer = inboundBuffer->mg4();
        int tracknum = inboundBuffer->g2add();
        int component = inboundBuffer->g2();
        setVerifyId(tracknum);
        Ref<ComponentPointer> ptr = InterfaceList::openInterfaces->get((int64_t)pointer);
        if (ptr != nullptr) {
            InterfaceList::closeInterface(ptr->interfaceId != component, ptr);
        }
        openTopLevelInterface(component, pointer, type);
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::RESET_ANIMS) {
        for (int i = 0; i < PlayerList::players.length(); i++) {
            if (PlayerList::players[i] != nullptr) {
                PlayerList::players[i]->action.id = -1;
            }
        }
        for (int i = 0; i < NpcList::npcs.length(); i++) {
            if (NpcList::npcs[i] != nullptr) {
                NpcList::npcs[i]->action.id = -1;
            }
        }
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::HINT_ARROW) {
        int flags = inboundBuffer->g1();
        Ref<MapMarker> mapMarker = makeRef<MapMarker>();
        int slot = flags >> 6;
        mapMarker->type = flags & 0x3F;
        mapMarker->arrowSpriteId = inboundBuffer->g1();
        if (mapMarker->arrowSpriteId >= 0 && mapMarker->arrowSpriteId < Sprites::headhints.length()) {
            if ((mapMarker->type == 1) || (mapMarker->type == 10)) {
                mapMarker->actorTargetId = inboundBuffer->g2();
                inboundBuffer->offset += 3;
            } else if (mapMarker->type >= 2 && mapMarker->type <= 6) {
                if (mapMarker->type == 2) {
                    mapMarker->targetXFine = 64;
                    mapMarker->targetYFine = 64;
                }
                if (mapMarker->type == 3) {
                    mapMarker->targetXFine = 0;
                    mapMarker->targetYFine = 64;
                }
                if (mapMarker->type == 4) {
                    mapMarker->targetXFine = 128;
                    mapMarker->targetYFine = 64;
                }
                if (mapMarker->type == 5) {
                    mapMarker->targetXFine = 64;
                    mapMarker->targetYFine = 0;
                }
                if (mapMarker->type == 6) {
                    mapMarker->targetXFine = 64;
                    mapMarker->targetYFine = 128;
                }
                mapMarker->type = 2;
                mapMarker->targetX = inboundBuffer->g2();
                mapMarker->targetY = inboundBuffer->g2();
                mapMarker->targetHeight = inboundBuffer->g1();
            }
            mapMarker->playerModelId = inboundBuffer->g2();
            if (mapMarker->playerModelId == 65535) {
                mapMarker->playerModelId = -1;
            }
            MiniMap::hintMapMarkers[slot] = mapMarker;
        }
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::UPDATE_IGNORELIST) {
        IgnoreList::size = length / 8;
        for (int i = 0; i < IgnoreList::size; i++) {
            IgnoreList::encodedUsernames[i] = inboundBuffer->g8();
            IgnoreList::usernames[i] = Base37::decode37(IgnoreList::encodedUsernames[i]);
        }
        FriendsList::transmitAt = InterfaceList::transmitTimer;
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::NPC_INFO) {
        PeoplePackets::readNpcs(*inboundBuffer, length);
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::IF_SETPOSITION) {
        int tracknum = inboundBuffer->g2add();
        int ptr = inboundBuffer->ig4();
        int x = inboundBuffer->g2b();
        int y = inboundBuffer->g2badd();
        setVerifyId(tracknum);
        DelayedStateChange::fromServer(DelayedStateChange::POSITION, ptr, x, y);
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::LOC_ANIM_SPECIFIC) {
        int slot = inboundBuffer->g1sub();
        int type = slot >> 2;
        int rotation = slot & 0x3;
        int type2 = MapLocs::layerOf(type);
        int seqId = inboundBuffer->g2();
        int pos = inboundBuffer->g4();
        if (seqId == 65535) {
            seqId = -1;
        }
        int y = pos & 0x3FFF;
        int x = (pos >> 14) & 0x3FFF;
        x -= Camera::originX;
        y -= Camera::originY;
        int plane = (pos >> 28) & 0x3;
        MapLocs::animate(plane, type2, x, y, type, rotation, seqId);
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::MESSAGE_PRIVATE) {
        int64_t name37 = inboundBuffer->g8();
        int top = inboundBuffer->g2();
        int bot = inboundBuffer->g3();
        int rights = inboundBuffer->g1();
        bool ignored = false;
        int64_t messageId = bot + ((int64_t)top << 32);
        int ix = 0;
        while (true) {
            if (ix >= 100) {
                if (rights <= 1) {
                    if ((LoginManager::playerUnderage && !LoginManager::parentalChatConsent) || LoginManager::mapQuickChat) {
                        ignored = true;
                    } else {
                        for (ix = 0; ix < IgnoreList::size; ix++) {
                            if (name37 == IgnoreList::encodedUsernames[ix]) {
                                ignored = true;
                                goto check_break3;
                            }
                        }
                    }
                }
                break;
            }
            if (messageId == Chat::recentMessages[ix]) {
                ignored = true;
                break;
            }
            ix++;
        }
        check_break3:;
        if (!ignored && Player::inTutorialIsland == 0) {
            Chat::recentMessages[Chat::messageCounter] = messageId;
            Chat::messageCounter = (Chat::messageCounter + 1) % 100;
            Text message = Font::escape(HuffmanCodec::chat->read(*inboundBuffer).toSentenceCase());
            if ((rights == 2) || (rights == 3)) {
                Chat::add("<img=1>" + Base37::decode37(name37).toTitleCase(), 7, message);
            } else if (rights == 1) {
                Chat::add("<img=0>" + Base37::decode37(name37).toTitleCase(), 7, message);
            } else {
                Chat::add(Base37::decode37(name37).toTitleCase(), 3, message);
            }
        }
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::MESSAGE_CLANCHANNEL) {
        int64_t name37 = inboundBuffer->g8();
        inboundBuffer->g1b();
        int64_t chat37 = inboundBuffer->g8();
        int top = inboundBuffer->g2();
        int bot = inboundBuffer->g3();
        int64_t messageId = ((int64_t)top << 32) + bot;
        int rights = inboundBuffer->g1();
        bool ignored = false;
        int ix = 0;
        while (true) {
            if (ix >= 100) {
                if (rights <= 1) {
                    if ((LoginManager::playerUnderage && !LoginManager::parentalChatConsent) || LoginManager::mapQuickChat) {
                        ignored = true;
                    } else {
                        for (ix = 0; ix < IgnoreList::size; ix++) {
                            if (IgnoreList::encodedUsernames[ix] == name37) {
                                ignored = true;
                                goto check_break4;
                            }
                        }
                    }
                }
                break;
            }
            if (Chat::recentMessages[ix] == messageId) {
                ignored = true;
                break;
            }
            ix++;
        }
        check_break4:;
        if (!ignored && Player::inTutorialIsland == 0) {
            Chat::recentMessages[Chat::messageCounter] = messageId;
            Chat::messageCounter = (Chat::messageCounter + 1) % 100;
            Text message = Font::escape(HuffmanCodec::chat->read(*inboundBuffer).toSentenceCase());
            if ((rights == 2) || (rights == 3)) {
                Chat::addClanChannelMessage(message, "<img=1>" + Base37::decode37(name37).toTitleCase(), Base37::decode37(chat37).toTitleCase());
            } else if (rights == 1) {
                Chat::addClanChannelMessage(message, "<img=0>" + Base37::decode37(name37).toTitleCase(), Base37::decode37(chat37).toTitleCase());
            } else {
                Chat::addClanChannelMessage(message, Base37::decode37(name37).toTitleCase(), Base37::decode37(chat37).toTitleCase());
            }
        }
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::REBUILD_REGION) {
        MapPackets::readMapOfParts(*inboundBuffer, length);
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::SYNTH_SOUND) {
        int trackId = inboundBuffer->g2();
        int volume = inboundBuffer->g1();
        if (trackId == 65535) {
            trackId = -1;
        }
        int delay = inboundBuffer->g2();
        SoundPlayer::play(volume, trackId, delay);
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::IF_SETPLAYERHEAD) {
        int tracknum = inboundBuffer->ig2add();
        int id = inboundBuffer->img4();
        setVerifyId(tracknum);
        int set = 0;
        if (PlayerList::self->appearance != nullptr) {
            set = PlayerList::self->appearance->getAppearanceHash();
        }
        DelayedStateChange::fromServer(DelayedStateChange::MODEL, id, 3, -1, set);
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::IF_SETTEXT1) {
        int id = inboundBuffer->mg4();
        Text text = inboundBuffer->gjstr();
        int tracknum = inboundBuffer->g2add();
        setVerifyId(tracknum);
        DelayedStateChange::fromServer(DelayedStateChange::TEXT, id, text);
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::VARBIT_LARGE) {
        int value = inboundBuffer->ig4();
        int id = inboundBuffer->ig2add();
        VarpDomain::setVarbit(value, id);
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::UPDATE_INV_PARTIAL) {
        int componentHash = inboundBuffer->g4();
        int containerId = inboundBuffer->g2();
        if (componentHash < -70000) {
            containerId += 32768;
        }
        Ref<Component> component;
        if (componentHash < 0) {
            component = nullptr;
        } else {
            component = InterfaceList::getComponent(componentHash);
        }
        while (inboundBuffer->offset < length) {
            int slot = inboundBuffer->gsmarts();
            int amount = inboundBuffer->g2();
            int id = 0;
            if (amount != 0) {
                id = inboundBuffer->g1();
                if (id == 255) {
                    id = inboundBuffer->g4();
                }
            }
            if (component != nullptr && slot >= 0 && component->objTypes.length() > slot) {
                component->objTypes[slot] = amount;
                component->objCounts[slot] = id;
            }
            Inv::updateContainer(amount - 1, slot, id, containerId);
        }
        if (component != nullptr) {
            InterfaceList::redraw(component);
        }
        InterfaceList::redrawActiveInterfaces();
        Inv::updates.add(containerId & 0x7FFF);
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::CAM_RESET) {
        int tracknum = inboundBuffer->g2();
        setVerifyId(tracknum);
        Camera::release();
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::LOGOUT) {
        LoginManager::processLogout();
        opcode = -1;
        return false;
    } else if (opcode == ServerProt::GRAND_EXCHANGE_OFFERS) {
        int offer = inboundBuffer->g1();
        if (inboundBuffer->g1() == 0) {
            StockMarketManager::offers[offer] = makeRef<StockMarketOffer>();
        } else {
            inboundBuffer->offset--;
            StockMarketManager::offers[offer] = makeRef<StockMarketOffer>(Ref<Buffer>(inboundBuffer));
        }
        opcode = -1;
        StockMarketManager::transmitAt = InterfaceList::transmitTimer;
        return true;
    } else if (opcode == ServerProt::IF_SETNPCHEAD) {
        int npcId = inboundBuffer->g2add();
        int id = inboundBuffer->ig4();
        if (npcId == 65535) {
            npcId = -1;
        }
        int tracknum = inboundBuffer->ig2();
        setVerifyId(tracknum);
        DelayedStateChange::fromServer(DelayedStateChange::MODEL, id, 2, -1, npcId);
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::REBUILD_NORMAL) {
        MapPackets::readMap(*inboundBuffer, length);
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::SET_INTERFACE_SETTINGS) {
        int tracknum = inboundBuffer->ig2();
        int end = inboundBuffer->ig2();
        if (end == 65535) {
            end = -1;
        }
        int pointer = inboundBuffer->g4();
        int start = inboundBuffer->g2add();
        int accessMask = inboundBuffer->img4();
        if (start == 65535) {
            start = -1;
        }
        setVerifyId(tracknum);
        for (int slot = start; slot <= end; slot++) {
            int64_t key = ((int64_t)pointer << 32) + ((int64_t)slot);
            Ref<ServerActiveProperties> properties = InterfaceList::properties->get(key);
            Ref<ServerActiveProperties> target;
            if (properties != nullptr) {
                target = makeRef<ServerActiveProperties>(accessMask, properties->targetParam);
                properties->unlink();
            } else if (slot == -1) {
                target = makeRef<ServerActiveProperties>(accessMask, InterfaceList::getComponent(pointer)->properties->targetParam);
            } else {
                target = makeRef<ServerActiveProperties>(accessMask, -1);
            }
            InterfaceList::properties->put(target, key);
        }
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::FRIENDLIST_LOADED) {
        FriendsList::state = inboundBuffer->g1();
        FriendsList::transmitAt = InterfaceList::transmitTimer;
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::UPDATE_CLAN) {
        int64_t name37 = inboundBuffer->g8();
        int worldId = inboundBuffer->g2();
        int8_t rights = inboundBuffer->g1b();
        bool ignored = (INT64_MIN & name37) != INT64_C(0);
        if (ignored) {
            if (ClanChat::size == 0) {
                opcode = -1;
                return true;
            }
            name37 &= INT64_C(9223372036854775807);
            int i = 0;
            for (i = 0; ClanChat::size > i && ((name37 != ClanChat::members[i]->key) || (worldId != ClanChat::members[i]->world)); i++) {
            }
            if (i < ClanChat::size) {
                while (ClanChat::size - 1 > i) {
                    ClanChat::members[i] = ClanChat::members[i + 1];
                    i++;
                }
                ClanChat::size--;
                ClanChat::members[ClanChat::size] = nullptr;
            }
        } else {
            Text worldName = inboundBuffer->gjstr();
            Ref<ClanMember> member = makeRef<ClanMember>();
            member->key = name37;
            member->username = Base37::decode37(member->key);
            member->rank = rights;
            member->worldName = worldName;
            member->world = worldId;
            int n = 0;
            for (n = ClanChat::size - 1; n >= 0; n--) {
                int m = ClanChat::members[n]->username.compare(member->username);
                if (m == 0) {
                    ClanChat::members[n]->world = worldId;
                    ClanChat::members[n]->rank = rights;
                    ClanChat::members[n]->worldName = worldName;
                    if (name37 == Player::name37) {
                        ClanChat::rank = rights;
                    }
                    ClanChat::transmitAt = InterfaceList::transmitTimer;
                    opcode = -1;
                    return true;
                }
                if (m < 0) {
                    break;
                }
            }
            if (ClanChat::members.length() <= ClanChat::size) {
                opcode = -1;
                return true;
            }
            for (int i = ClanChat::size - 1; i > n; i--) {
                ClanChat::members[i + 1] = ClanChat::members[i];
            }
            if (ClanChat::size == 0) {
                ClanChat::members = Array<Ref<ClanMember>>(100);
            }
            ClanChat::members[n + 1] = member;
            if (Player::name37 == name37) {
                ClanChat::rank = rights;
            }
            ClanChat::size++;
        }
        opcode = -1;
        ClanChat::transmitAt = InterfaceList::transmitTimer;
        return true;
    } else if (opcode == ServerProt::IF_SETOBJECT) {
        int slot = inboundBuffer->g4();
        int id = inboundBuffer->mg4();
        int itemId = inboundBuffer->ig2add();
        if (itemId == 65535) {
            itemId = -1;
        }
        int tracknum = inboundBuffer->ig2();
        setVerifyId(tracknum);
        Ref<Component> component = InterfaceList::getComponent(id);
        Ref<ObjType> objType;
        if (component->if3) {
            DelayedStateChange::fromServer(DelayedStateChange::OBJECT, id, itemId, slot);
            objType = ObjTypeList::get(itemId);
            DelayedStateChange::fromServer(DelayedStateChange::VIEW, id, objType->xAngle2D, objType->yAngle2D, objType->zoom2d);
            DelayedStateChange::fromServer(DelayedStateChange::MODEL_OFFSET, id, objType->xOffset2D, objType->zAngle2D, objType->yOffset2D);
        } else if (itemId == -1) {
            component->modelType = 0;
            opcode = -1;
            return true;
        } else {
            objType = ObjTypeList::get(itemId);
            component->modelXAngle = objType->xAngle2D;
            component->modelZoom = divide(objType->zoom2d * 100, slot);
            component->modelType = 4;
            component->modelId = itemId;
            component->modelYAngle = objType->yAngle2D;
            InterfaceList::redraw(component);
        }
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::UPDATE_INV_FULL) {
        int componentHash = inboundBuffer->g4();
        int containerId = inboundBuffer->g2();
        if (componentHash < -70000) {
            containerId += 32768;
        }
        Ref<Component> component;
        if (componentHash >= 0) {
            component = InterfaceList::getComponent(componentHash);
        } else {
            component = nullptr;
        }
        if (component != nullptr) {
            for (int i = 0; i < component->objTypes.length(); i++) {
                component->objTypes[i] = 0;
                component->objCounts[i] = 0;
            }
        }
        Inv::clearContainer(containerId);
        int total = inboundBuffer->g2();
        for (int slot = 0; slot < total; slot++) {
            int amount = inboundBuffer->g1sub();
            if (amount == 255) {
                amount = inboundBuffer->g4();
            }
            int itemId = inboundBuffer->g2();
            if (component != nullptr && slot < component->objTypes.length()) {
                component->objTypes[slot] = itemId;
                component->objCounts[slot] = amount;
            }
            Inv::updateContainer(itemId - 1, slot, amount, containerId);
        }
        if (component != nullptr) {
            InterfaceList::redraw(component);
        }
        InterfaceList::redrawActiveInterfaces();
        Inv::updates.add(containerId & 0x7FFF);
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::SET_SETTINGS_STRING) {
        saveSettingsCookie(inboundBuffer->gjstr());
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::UPDATE_ZONE_PARTIAL_FOLLOWS) {
        SceneGraph::currentChunkX = inboundBuffer->g1neg();
        SceneGraph::currentChunkY = inboundBuffer->g1();
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::MIDI_SONG) {
        int id = inboundBuffer->ig2add();
        if (id == 65535) {
            id = -1;
        }
        MusicPlayer::playSong(id);
        opcode = -1;
        return true;
    } else if (opcode == ServerProt::MIDI_JINGLE) {
        int volume = inboundBuffer->ig3();
        int id = inboundBuffer->ig2();
        if (id == 65535) {
            id = -1;
        }
        MusicPlayer::playJingle(id);
        opcode = -1;
        return true;
    } else {
        reportError(jvm::String("T1 - ") + jvm::str(opcode) + jvm::String(",") + jvm::str(opcode3) + jvm::String(",") + jvm::str(opcode4) + jvm::String(" - ") + jvm::str(length));
        LoginManager::processLogout();
        return true;
    }
}

bool Protocol::readPacket() {
    try {
        return readPacketInternal();
    } catch (const jvm::IOException& ex) {
        jvm::printStackTrace(ex);
        handleConnectionLost();
        return true;
    } catch (const jvm::Exception& ex) {
        jvm::printStackTrace(ex);
        jvm::String errorMsg = jvm::String("T2 - ") + jvm::str(opcode) + jvm::String(",") + jvm::str(opcode3) + jvm::String(",") + jvm::str(opcode4) + jvm::String(" - ") + jvm::str(length) + jvm::String(",") + jvm::str((Camera::originX + PlayerList::self->steps[0].x)) + jvm::String(",") + jvm::str((PlayerList::self->steps[0].y + Camera::originY)) + jvm::String(" - ");
        for (int i = 0; i < length && i < 50; i++) {
            errorMsg = errorMsg + jvm::str(inboundBuffer->data[i]) + jvm::String(",");
        }
        reportError(errorMsg, ex);
        LoginManager::processLogout();
        return true;
    }
}

void Protocol::loop() {
    if (logoutOnDisconnectTimer > 0) {
        logoutOnDisconnectTimer--;
    }
    if (Player::rebootTimer > 1) {
        Player::rebootTimer--;
        InterfaceList::miscTransmitAt = InterfaceList::transmitTimer;
    }
    if (LoginManager::pingFailed) {
        LoginManager::pingFailed = false;
        handleConnectionLost();
        return;
    }
    for (int i = 0; i < 100 && Protocol::readPacket(); i++) {
    }
    if (client::gameState != 30) {
        return;
    }
    ReflectionCheck::loop(outboundBuffer);
    Ref<Object> mouseRecorder = MouseRecorder::instance->lock;
    int offset = 0;
    int type = 0;
    int i = 0;
    int y = 0;
    int x = 0;
    int dx = 0;
    int dy = 0;
    {
        JSYNCHRONIZED(mouseRecorder->javaMonitor());
        if (!MouseRecorder::enabled) {
            MouseRecorder::instance->samples = 0;
        } else if ((Mouse::clickButton != 0) || (MouseRecorder::instance->samples >= 40)) {
            outboundBuffer->p1isaac(ClientProt::EVENT_MOUSE_MOVE);
            type = 0;
            outboundBuffer->p1(0);
            offset = outboundBuffer->offset;
            for (i = 0; MouseRecorder::instance->samples > i && Protocol::outboundBuffer->offset - offset < 240; i++) {
                type++;
                y = MouseRecorder::instance->y[i];
                x = MouseRecorder::instance->x[i];
                if (y < 0) {
                    y = 0;
                } else if (y > 65534) {
                    y = 65534;
                }
                if (x < 0) {
                    x = 0;
                } else if (x > 65534) {
                    x = 65534;
                }
                bool outsideWindow = false;
                if (MouseRecorder::instance->y[i] == -1 && MouseRecorder::instance->x[i] == -1) {
                    outsideWindow = true;
                    y = -1;
                    x = -1;
                }
                if ((MouseRecorder::mouseRecorderPrevX != x) || (y != MouseRecorder::mouseRecorderPrevY)) {
                    dx = x - MouseRecorder::mouseRecorderPrevX;
                    MouseRecorder::mouseRecorderPrevX = x;
                    dy = y - MouseRecorder::mouseRecorderPrevY;
                    MouseRecorder::mouseRecorderPrevY = y;
                    if (mouseIdleSamples < 8 && dx >= -32 && dx <= 31 && dy >= -32 && dy <= 31) {
                        dy += 32;
                        dx += 32;
                        outboundBuffer->p2(dy + (mouseIdleSamples << 12) + (dx << 6));
                        mouseIdleSamples = 0;
                    } else if (mouseIdleSamples < 32 && dx >= -128 && dx <= 127 && dy >= -128 && dy <= 127) {
                        outboundBuffer->p1(mouseIdleSamples + 128);
                        dy += 128;
                        dx += 128;
                        outboundBuffer->p2((dx << 8) + dy);
                        mouseIdleSamples = 0;
                    } else if (mouseIdleSamples < 32) {
                        outboundBuffer->p1(mouseIdleSamples + 192);
                        if (outsideWindow) {
                            outboundBuffer->p4(INT32_MIN);
                        } else {
                            outboundBuffer->p4(x | (y << 16));
                        }
                        mouseIdleSamples = 0;
                    } else {
                        outboundBuffer->p2(mouseIdleSamples + 57344);
                        if (outsideWindow) {
                            outboundBuffer->p4(INT32_MIN);
                        } else {
                            outboundBuffer->p4(x | (y << 16));
                        }
                        mouseIdleSamples = 0;
                    }
                } else if (mouseIdleSamples < 2047) {
                    mouseIdleSamples++;
                }
            }
            outboundBuffer->psize1(outboundBuffer->offset - offset);
            if (MouseRecorder::instance->samples > type) {
                MouseRecorder::instance->samples -= type;
                for (i = 0; i < MouseRecorder::instance->samples; i++) {
                    MouseRecorder::instance->x[i] = MouseRecorder::instance->x[type + i];
                    MouseRecorder::instance->y[i] = MouseRecorder::instance->y[type + i];
                }
            } else {
                MouseRecorder::instance->samples = 0;
            }
        }
    }
    if (Mouse::clickButton != 0) {
        int64_t loops = (Mouse::clickTime - Mouse::prevClickTime) / INT64_C(50);
        type = Mouse::clickY;
        if (type < 0) {
            type = 0;
        } else if (type > 65535) {
            type = 65535;
        }
        if (loops > INT64_C(32767)) {
            loops = INT64_C(32767);
        }
        i = Mouse::clickX;
        Mouse::prevClickTime = Mouse::clickTime;
        int8_t button = (int8_t)0;
        if (i < 0) {
            i = 0;
        } else if (i > 65535) {
            i = 65535;
        }
        x = (int)loops;
        if (Mouse::clickButton == 2) {
            button = (int8_t)1;
        }
        outboundBuffer->p1isaac(ClientProt::EVENT_MOUSE_CLICK);
        outboundBuffer->ip2add((button << 15) | x);
        outboundBuffer->mp4(i | (type << 16));
    }
    if (cameraSendCooldown > 0) {
        cameraSendCooldown--;
    }
    if (Preferences::keyboardCameraEnabled) {
        for (i = 0; i < InterfaceList::keyQueueSize; i++) {
            offset = InterfaceList::keyCodes[i];
            if ((offset == 98) || (offset == 99) || (offset == 96) || (offset == 97)) {
                cameraPositionChanged = true;
                break;
            }
        }
    } else if (Keyboard::pressedKeys[Keyboard::KEY_LEFT] || Keyboard::pressedKeys[Keyboard::KEY_RIGHT] || Keyboard::pressedKeys[Keyboard::KEY_UP] || Keyboard::pressedKeys[Keyboard::KEY_DOWN]) {
        cameraPositionChanged = true;
    }
    if (cameraPositionChanged && Protocol::cameraSendCooldown <= 0) {
        cameraSendCooldown = 20;
        cameraPositionChanged = false;
        outboundBuffer->p1isaac(ClientProt::EVENT_CAMERA_POSITION);
        outboundBuffer->p2add(truncToInt(Camera::pitch));
        outboundBuffer->ip2(truncToInt(Camera::yaw));
    }
    if (GameShell::focus && !prevFocus) {
        prevFocus = true;
        outboundBuffer->p1isaac(ClientProt::EVENT_APPLET_FOCUS);
        outboundBuffer->p1(1);
    }
    if (!GameShell::focus && Protocol::prevFocus) {
        prevFocus = false;
        outboundBuffer->p1isaac(ClientProt::EVENT_APPLET_FOCUS);
        outboundBuffer->p1(0);
    }
    if (!Preferences::sentToServer) {
        outboundBuffer->p1isaac(98);
        outboundBuffer->p4(Preferences::toInt());
        Preferences::sentToServer = true;
    }
    MapLoader::updateLevel();
    if (client::gameState != 30) {
        return;
    }
    LocChanges::update();
    SoundPlayer::update();
    MusicPlayer::update();
    LoginManager::ticksSinceLastPacket++;
    if (LoginManager::ticksSinceLastPacket > 750) {
        handleConnectionLost();
        return;
    }
    PlayerList::update();
    NpcList::update();
    OverheadChat::loop();
    if (WorldMap::component != nullptr) {
        WorldMap::updateZoomAndScroll();
    }
    VarpDomain::update();
    DelayedStateChange::applyAll();
    if (Cross::type != 0) {
        Cross::milliseconds += 20;
        if (Cross::milliseconds >= 400) {
            Cross::type = 0;
        }
    }
    sceneDelta++;
    if (MiniMenu::pressedInventoryComponent != nullptr) {
        MiniMenu::itemInteractionTick++;
        if (MiniMenu::itemInteractionTick >= 15) {
            InterfaceList::redraw(MiniMenu::pressedInventoryComponent);
            MiniMenu::pressedInventoryComponent = nullptr;
        }
    }
    Ref<Component> component;
    if (InterfaceList::clickedInventoryComponent != nullptr) {
        InterfaceList::redraw(InterfaceList::clickedInventoryComponent);
        if ((InterfaceList::clickedInventoryComponentX + 5 < Mouse::lastMouseX) || (Mouse::lastMouseX < InterfaceList::clickedInventoryComponentX - 5) || (InterfaceList::clickedInventoryComponentY + 5 < Mouse::lastMouseY) || (InterfaceList::clickedInventoryComponentY - 5 > Mouse::lastMouseY)) {
            InterfaceList::draggingClickedInventoryObject = true;
        }
        InterfaceList::clickedInventoryComponentCycle++;
        if (Mouse::pressedButton == 0) {
            if (InterfaceList::draggingClickedInventoryObject && InterfaceList::clickedInventoryComponentCycle >= 5) {
                if (InterfaceList::clickedInventoryComponent == InterfaceList::mouseOverInventoryInterface && InterfaceList::mouseOverInventoryObjectIndex != MiniMenu::clickedInventoryIndex) {
                    component = InterfaceList::clickedInventoryComponent;
                    int8_t inserting = (int8_t)0;
                    if (VarpDomain::inserting == 1 && component->clientCode == 206) {
                        inserting = (int8_t)1;
                    }
                    if (component->objTypes[MiniMenu::clickedInventoryIndex] <= 0) {
                        inserting = (int8_t)0;
                    }
                    if (InterfaceList::getServerActiveProperties(component)->isObjReplaceEnabled()) {
                        int newIndex = InterfaceList::mouseOverInventoryObjectIndex;
                        int currentIndex = MiniMenu::clickedInventoryIndex;
                        component->objTypes[currentIndex] = component->objTypes[newIndex];
                        component->objCounts[currentIndex] = component->objCounts[newIndex];
                        component->objTypes[newIndex] = -1;
                        component->objCounts[newIndex] = 0;
                    } else if (inserting == 1) {
                        int currentIndex = MiniMenu::clickedInventoryIndex;
                        int newIndex = InterfaceList::mouseOverInventoryObjectIndex;
                        while (currentIndex != newIndex) {
                            if (currentIndex > newIndex) {
                                component->swapObjs(currentIndex - 1, currentIndex);
                                currentIndex--;
                            } else {
                                component->swapObjs(currentIndex + 1, currentIndex);
                                currentIndex++;
                            }
                        }
                    } else {
                        component->swapObjs(MiniMenu::clickedInventoryIndex, InterfaceList::mouseOverInventoryObjectIndex);
                    }
                    outboundBuffer->p1isaac(231);
                    outboundBuffer->p2(InterfaceList::mouseOverInventoryObjectIndex);
                    outboundBuffer->ip4(InterfaceList::clickedInventoryComponent->id);
                    outboundBuffer->p2add(MiniMenu::clickedInventoryIndex);
                    outboundBuffer->p1sub((int)inserting);
                }
            } else if (((VarpDomain::mouseButtons == 1) || MiniMenu::isComponentOptionAction(MiniMenu::size - 1)) && MiniMenu::size > 2) {
                ScriptRunner::layoutMiniMenu();
            } else if (MiniMenu::size > 0) {
                MiniMenu::processClick();
            }
            Mouse::clickButton = 0;
            MiniMenu::itemInteractionTick = 10;
            InterfaceList::clickedInventoryComponent = nullptr;
        }
    }
    InterfaceList::dragParentFound = false;
    InterfaceList::dragTargetComponent = nullptr;
    InterfaceList::dragSourceFound = false;
    InterfaceList::keyQueueSize = 0;
    component = InterfaceList::hoveredComponent;
    InterfaceList::hoveredComponent = nullptr;
    Ref<Component> prevTooltip = tooltipComponent;
    tooltipComponent = nullptr;
    while (Keyboard::nextKey() && InterfaceList::keyQueueSize < 128) {
        InterfaceList::keyCodes[InterfaceList::keyQueueSize] = Keyboard::keyCode;
        InterfaceList::keyChars[InterfaceList::keyQueueSize] = Keyboard::keyChar;
        InterfaceList::keyQueueSize++;
    }
    WorldMap::component = nullptr;
    if (InterfaceList::topLevelInterface != -1) {
        InterfaceList::processSubInterface(0, 0, 0, GameShell::canvasWidth, InterfaceList::topLevelInterface, 0, GameShell::canvasHeight);
    }
    InterfaceList::transmitTimer++;
    while (true) {
        Ref<Component> priorityComponent;
        Ref<Component> prioritySource;
        Ref<HookRequest> priorityRequest;
        do {
            priorityRequest = InterfaceList::highPriorityRequests->removeHead();
            if (priorityRequest == nullptr) {
                while (true) {
                    do {
                        priorityRequest = InterfaceList::mediumPriorityRequests->removeHead();
                        if (priorityRequest == nullptr) {
                            while (true) {
                                do {
                                    priorityRequest = InterfaceList::lowPriorityRequests->removeHead();
                                    if (priorityRequest == nullptr) {
                                        if (WorldMap::component == nullptr) {
                                            InterfaceList::worldMapDragState = 0;
                                        }
                                        if (Cs1ScriptRunner::draggedComponent != nullptr) {
                                            Cs1ScriptRunner::updateComponentDrag();
                                        }
                                        if (LoginManager::staffModLevel > 0 && Keyboard::pressedKeys[Keyboard::KEY_CTRL] && Keyboard::pressedKeys[Keyboard::KEY_SHIFT] && MouseWheel::wheelRotation != 0) {
                                            y = Player::plane - MouseWheel::wheelRotation;
                                            if (y < 0) {
                                                y = 0;
                                            } else if (y > 3) {
                                                y = 3;
                                            }
                                            Cheat::teleport(PlayerList::self->steps[0].x + Camera::originX, PlayerList::self->steps[0].y + Camera::originY, y);
                                        }
                                        if (LoginManager::staffModLevel > 0 && Keyboard::pressedKeys[Keyboard::KEY_CTRL] && Keyboard::pressedKeys[Keyboard::KEY_SHIFT]) {
                                            if (MiniMenu::clickTileX != -1) {
                                                Cheat::teleport(Camera::originX + MiniMenu::clickTileX, Camera::originY - -MiniMenu::clickTileY, Player::plane);
                                            }
                                            viewportWalkState = 0;
                                            MiniMenu::minimapWalkState = 0;
                                        } else if (MiniMenu::minimapWalkState == 2) {
                                            if (MiniMenu::clickTileX != -1) {
                                                outboundBuffer->p1isaac(131);
                                                outboundBuffer->mp4(MiniMenu::targetInterfaceId);
                                                outboundBuffer->p2add(Camera::originX + MiniMenu::clickTileX);
                                                outboundBuffer->ip2add(MiniMenu::targetChildId);
                                                outboundBuffer->p2add(MiniMenu::clickTileY + Camera::originY);
                                                Cross::type = 1;
                                                Cross::milliseconds = 0;
                                                Cross::y = Mouse::clickY;
                                                Cross::x = Mouse::clickX;
                                            }
                                            MiniMenu::minimapWalkState = 0;
                                        } else if (viewportWalkState == 2) {
                                            if (MiniMenu::clickTileX != -1) {
                                                outboundBuffer->p1isaac(179);
                                                outboundBuffer->p2(Camera::originY + MiniMenu::clickTileY);
                                                outboundBuffer->p2(MiniMenu::clickTileX + Camera::originX);
                                                Cross::milliseconds = 0;
                                                Cross::type = 1;
                                                Cross::x = Mouse::clickX;
                                                Cross::y = Mouse::clickY;
                                            }
                                            viewportWalkState = 0;
                                        } else if (MiniMenu::clickTileX != -1 && MiniMenu::minimapWalkState == 0 && Protocol::viewportWalkState == 0) {
                                            bool pathFound = PathFinder::walkToOrNear(MiniMenu::clickTileX, MiniMenu::clickTileY, PathFinder::CLICK);
                                            if (pathFound) {
                                                Cross::y = Mouse::clickY;
                                                Cross::milliseconds = 0;
                                                Cross::x = Mouse::clickX;
                                                Cross::type = 1;
                                            }
                                        }
                                        MiniMenu::clickTileX = -1;
                                        processDefaultAction();
                                        if (InterfaceList::hoveredComponent != component) {
                                            if (component != nullptr) {
                                                InterfaceList::redraw(component);
                                            }
                                            if (InterfaceList::hoveredComponent != nullptr) {
                                                InterfaceList::redraw(InterfaceList::hoveredComponent);
                                            }
                                        }
                                        if (prevTooltip != tooltipComponent && Cs1ScriptRunner::TOOLTIP_DISPLAY_DELAY == tooltipTimer) {
                                            if (prevTooltip != nullptr) {
                                                InterfaceList::redraw(prevTooltip);
                                            }
                                            if (tooltipComponent != nullptr) {
                                                InterfaceList::redraw(tooltipComponent);
                                            }
                                        }
                                        if (tooltipComponent == nullptr) {
                                            if (tooltipTimer > 0) {
                                                tooltipTimer--;
                                            }
                                        } else if (tooltipTimer < Cs1ScriptRunner::TOOLTIP_DISPLAY_DELAY) {
                                            tooltipTimer++;
                                            if (Cs1ScriptRunner::TOOLTIP_DISPLAY_DELAY == tooltipTimer) {
                                                InterfaceList::redraw(tooltipComponent);
                                            }
                                        }
                                        Camera::update();
                                        y = Mouse::getIdleLoops();
                                        x = Keyboard::getIdleLoops();
                                        if (y > 15000 && x > 15000) {
                                            logoutOnDisconnectTimer = 250;
                                            Mouse::setIdleLoops(14500);
                                            outboundBuffer->p1isaac(245);
                                        }
                                        if (openUrlRequest != nullptr && Protocol::openUrlRequest->status == 1) {
                                            if (openUrlRequest->result != nullptr) {
                                                ScriptRunner::openUrl(ScriptRunner::url, newTab);
                                            }
                                            ScriptRunner::url = nullptr;
                                            openUrlRequest = nullptr;
                                            newTab = false;
                                        }
                                        ticksSinceWrite++;
                                        MiniMap::jitterTimer++;
                                        if (MiniMap::jitterTimer > 500) {
                                            MiniMap::jitterTimer = 0;
                                            const int which = (int)(randomDouble() * 8.0);
                                            if ((which & 0x1) == 1) {
                                                MiniMap::compassAngleOffset += MiniMap::angleJitterStep;
                                            }
                                            if ((which & 0x2) == 2) {
                                                MiniMap::zoomOffset += MiniMap::zoomJitterStep;
                                            }
                                        }
                                        if (MiniMap::compassAngleOffset < -60) {
                                            MiniMap::angleJitterStep = 2;
                                        }
                                        if (MiniMap::zoomOffset < -20) {
                                            MiniMap::zoomJitterStep = 1;
                                        }
                                        if (MiniMap::zoomOffset > 10) {
                                            MiniMap::zoomJitterStep = -1;
                                        }
                                        if (MiniMap::compassAngleOffset > 60) {
                                            MiniMap::angleJitterStep = -2;
                                        }
                                        if (ticksSinceWrite > 50) {
                                            outboundBuffer->p1isaac(93);
                                        }
                                        if (verifyIdChanged) {
                                            transmitVerifyId();
                                            verifyIdChanged = false;
                                        }
                                        try {
                                            if (socket != nullptr && Protocol::outboundBuffer->offset > 0) {
                                                socket->write(outboundBuffer->data, outboundBuffer->offset);
                                                ticksSinceWrite = 0;
                                                outboundBuffer->offset = 0;
                                            }
                                        } catch (const jvm::IOException&) {
                                            handleConnectionLost();
                                        }
                                        return;
                                    }
                                    prioritySource = priorityRequest->source;
                                    if (prioritySource->createdComponentId < 0) {
                                        break;
                                    }
                                    priorityComponent = InterfaceList::getComponent(prioritySource->overlayer);
                                } while ((priorityComponent == nullptr) || (priorityComponent->createdComponents == nullptr) || (prioritySource->createdComponentId >= priorityComponent->createdComponents.length()) || (prioritySource != priorityComponent->createdComponents[prioritySource->createdComponentId]));
                                ScriptRunner::run(priorityRequest);
                            }
                        }
                        prioritySource = priorityRequest->source;
                        if (prioritySource->createdComponentId < 0) {
                            break;
                        }
                        priorityComponent = InterfaceList::getComponent(prioritySource->overlayer);
                    } while ((priorityComponent == nullptr) || (priorityComponent->createdComponents == nullptr) || (priorityComponent->createdComponents.length() <= prioritySource->createdComponentId) || (priorityComponent->createdComponents[prioritySource->createdComponentId] != prioritySource));
                    ScriptRunner::run(priorityRequest);
                }
            }
            prioritySource = priorityRequest->source;
            if (prioritySource->createdComponentId < 0) {
                break;
            }
            priorityComponent = InterfaceList::getComponent(prioritySource->overlayer);
        } while ((priorityComponent == nullptr) || (priorityComponent->createdComponents == nullptr) || (prioritySource->createdComponentId >= priorityComponent->createdComponents.length()) || (priorityComponent->createdComponents[prioritySource->createdComponentId] != prioritySource));
        ScriptRunner::run(priorityRequest);
    }
}

bool Protocol::setVerifyId(int id) {
    verifyId = (id + 1) & 0xFFFF;
    verifyIdChanged = true;
    return true;
}

void Protocol::transmitVerifyId() {
    outboundBuffer->p1isaac(ClientProt::TRANSMITVAR_VERIFYID);
    outboundBuffer->p2(verifyId);
}

void Protocol::writeRandom(Ref<Buffer> buffer) {
    if (client::uid != nullptr) {
        try {
            client::uid->write(0, buffer->data.data() + buffer->offset, 24);
        } catch (const jvm::Exception&) {
        }
    }
    buffer->offset += 24;
}

void Protocol::handleConnectionLost() {
    if (logoutOnDisconnectTimer > 0) {
        LoginManager::processLogout();
    } else {
        previousSocket = socket;
        socket = nullptr;
        client::setGameState(40);
    }
}

void Protocol::saveSettingsCookie(Text value) {
    client::settings = value;
}

Ref<ComponentPointer> Protocol::openTopLevelInterface(int interfaceId, int parentComponentId, int type) {
    Ref<ComponentPointer> ptr = makeRef<ComponentPointer>();
    ptr->type = type;
    ptr->interfaceId = interfaceId;
    InterfaceList::openInterfaces->put(ptr, (int64_t)parentComponentId);
    InterfaceList::resetAnimations(interfaceId);
    Ref<Component> parent = InterfaceList::getComponent(parentComponentId);
    if (parent != nullptr) {
        InterfaceList::redraw(parent);
    }
    if (Cs1ScriptRunner::pleaseWaitComponent != nullptr) {
        InterfaceList::redraw(Cs1ScriptRunner::pleaseWaitComponent);
        Cs1ScriptRunner::pleaseWaitComponent = nullptr;
    }
    int menuSize = MiniMenu::size;
    int maxWidth = 0;
    for (maxWidth = 0; maxWidth < menuSize; maxWidth++) {
        if (InterfaceList::isInterfaceAction(MiniMenu::actions[maxWidth])) {
            MiniMenu::remove(maxWidth);
        }
    }
    if (MiniMenu::size == 1) {
        Cs1ScriptRunner::isMenuOpen = false;
        InterfaceList::redrawScreen(InterfaceList::menuX, InterfaceList::menuWidth, InterfaceList::menuY, InterfaceList::menuHeight);
    } else {
        InterfaceList::redrawScreen(InterfaceList::menuX, InterfaceList::menuWidth, InterfaceList::menuY, InterfaceList::menuHeight);
        maxWidth = Fonts::b12Full->getStringWidth(LocalizedText::CHOOSE_OPTION);
        for (int j = 0; j < MiniMenu::size; j++) {
            int opWidth = Fonts::b12Full->getStringWidth(MiniMenu::getOp(j));
            if (opWidth > maxWidth) {
                maxWidth = opWidth;
            }
        }
        InterfaceList::menuWidth = maxWidth + 8;
        InterfaceList::menuHeight = MiniMenu::size * 15 + (InterfaceList::useStyledMenu ? 26 : 22);
    }
    if (parent != nullptr) {
        InterfaceList::layoutComponent(parent, false);
    }
    InterfaceList::runOnLoadScripts(interfaceId);
    if (InterfaceList::topLevelInterface != -1) {
        InterfaceList::runScripts(1, InterfaceList::topLevelInterface);
    }
    return ptr;
}

void Protocol::processDefaultAction() {
    if ((InterfaceList::clickedInventoryComponent != nullptr) || (Cs1ScriptRunner::draggedComponent != nullptr)) {
        return;
    }
    int button = Mouse::clickButton;
    int mouseY = 0;
    int menuW = 0;
    if (!Cs1ScriptRunner::isMenuOpen) {
        if (button == 1 && MiniMenu::size > 0) {
            int16_t action = MiniMenu::actions[MiniMenu::size - 1];
            if ((action == 25) || (action == 23) || (action == 48) || (action == 7) || (action == 13) || (action == 47) || (action == 5) || (action == 43) || (action == 35) || (action == 58) || (action == 22) || (action == 1006)) {
                mouseY = MiniMenu::intArgs1[MiniMenu::size - 1];
                menuW = MiniMenu::intArgs2[MiniMenu::size - 1];
                Ref<Component> comp = InterfaceList::getComponent(menuW);
                Ref<ServerActiveProperties> props = InterfaceList::getServerActiveProperties(comp);
                if (props->isObjSwapEnabled() || props->isObjReplaceEnabled()) {
                    InterfaceList::clickedInventoryComponentCycle = 0;
                    InterfaceList::draggingClickedInventoryObject = false;
                    if (InterfaceList::clickedInventoryComponent != nullptr) {
                        InterfaceList::redraw(InterfaceList::clickedInventoryComponent);
                    }
                    InterfaceList::clickedInventoryComponent = InterfaceList::getComponent(menuW);
                    InterfaceList::clickedInventoryComponentX = Mouse::clickX;
                    InterfaceList::clickedInventoryComponentY = Mouse::clickY;
                    InterfaceList::mouseOverInventoryObjectIndex = mouseY;
                    InterfaceList::redraw(InterfaceList::clickedInventoryComponent);
                    return;
                }
            }
        }
        if (button == 1 && ((VarpDomain::mouseButtons == 1 && MiniMenu::size > 2) || MiniMenu::isComponentOptionAction(MiniMenu::size - 1))) {
            button = 2;
        }
        if ((button == 2 && MiniMenu::size > 0) || (MiniMenu::clickProcessingState == 1)) {
            ScriptRunner::layoutMiniMenu();
        }
        if ((button == 1 && MiniMenu::size > 0) || (MiniMenu::clickProcessingState == 2)) {
            MiniMenu::processClick();
        }
        return;
    }
    int menuX = 0;
    if (button != 1) {
        mouseY = Mouse::lastMouseY;
        menuX = Mouse::lastMouseX;
        if ((menuX < InterfaceList::menuX - 10) || (menuX > InterfaceList::menuWidth + InterfaceList::menuX + 10) || (InterfaceList::menuY - 10 > mouseY) || (mouseY > InterfaceList::menuHeight + InterfaceList::menuY + 10)) {
            Cs1ScriptRunner::isMenuOpen = false;
            InterfaceList::redrawScreen(InterfaceList::menuX, InterfaceList::menuWidth, InterfaceList::menuY, InterfaceList::menuHeight);
        }
    }
    if (button != 1) {
        return;
    }
    menuX = InterfaceList::menuX;
    mouseY = InterfaceList::menuY;
    menuW = InterfaceList::menuWidth;
    int clickX = Mouse::clickX;
    int clickY = Mouse::clickY;
    int selectedIdx = -1;
    for (int idx = 0; idx < MiniMenu::size; idx++) {
        int entryY = 0;
        if (InterfaceList::useStyledMenu) {
            entryY = (MiniMenu::size - idx - 1) * 15 + mouseY + 35;
        } else {
            entryY = (MiniMenu::size - idx - 1) * 15 + mouseY + 31;
        }
        if (clickX > menuX && menuX + menuW > clickX && entryY - 13 < clickY && entryY + 3 > clickY) {
            selectedIdx = idx;
        }
    }
    if (selectedIdx != -1) {
        MiniMenu::doAction(selectedIdx);
    }
    Cs1ScriptRunner::isMenuOpen = false;
    InterfaceList::redrawScreen(InterfaceList::menuX, InterfaceList::menuWidth, InterfaceList::menuY, InterfaceList::menuHeight);
}

void Protocol::clinit() {
    inboundBuffer = makeRef<Packet>(65536);
    outboundBuffer = makeRef<Packet>(5000);
}

} // namespace rt4
