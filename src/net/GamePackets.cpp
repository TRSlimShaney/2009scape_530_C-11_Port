#include "cache/FileOnDisk.h"
#include "audio/MusicPlayer.h"
#include "audio/SoundPlayer.h"
#include "client/GameShell.h"
#include "client/client.h"
#include "config/Inv.h"
#include "config/PlayerSkillXpTable.h"
#include "config/Preferences.h"
#include "config/VarpDomain.h"
#include "core/LocalizedText.h"
#include "core/Packet.h"
#include "graphics/Sprites.h"
#include "net/LoginManager.h"
#include "net/Protocol.h"
#include "net/PrivilegedRequest.h"
#include "net/ReflectionCheck.h"
#include "net/ServerPackets.h"
#include "net/SignLink.h"
#include "script/ScriptRunner.h"
#include "ui/DisplayMode.h"
#include "ui/InterfaceList.h"
#include "ui/MapMarker.h"
#include "ui/MiniMap.h"
#include "ui/MiniMenu.h"
#include "ui/StockMarketManager.h"
#include "ui/StockMarketOffer.h"
#include "world/Camera.h"
#include "world/Player.h"

namespace rt4 {

namespace {

// The client's variables

void setVarp(Packet& in, int) {
    const int id = in.g2add(), value = in.g1bneg();
    VarpDomain::set(value, id);
}

void setVarpLarge(Packet& in, int) {
    const int value = in.g4(), id = in.g2add();
    VarpDomain::set(value, id);
}

void setVarbit(Packet& in, int) {
    const int value = in.g1add(), id = in.ig2();
    VarpDomain::setVarbit(value, id);
}

void setVarbitLarge(Packet& in, int) {
    const int value = in.ig4(), id = in.ig2add();
    VarpDomain::setVarbit(value, id);
}

void resetVarps(Packet&, int) {
    VarpDomain::reset();
    InterfaceList::redrawActiveInterfaces();
    VarpDomain::updates.addAll();
}

void restoreVarps(Packet&, int) { VarpDomain::restoreAll(); }

// About the user

void setSkill(Packet& in, int) {
    InterfaceList::redrawActiveInterfaces();
    const int level = in.g1add(), experience = in.img4(), skill = in.g1();
    PlayerSkillXpTable::experience[skill] = experience;
    PlayerSkillXpTable::boostedLevels[skill] = level;
    PlayerSkillXpTable::baseLevels[skill] = PlayerSkillXpTable::levelAt(experience);
    PlayerSkillXpTable::updates.add(skill);
}

void setRunEnergy(Packet& in, int) {
    InterfaceList::redrawActiveInterfaces();
    Player::runEnergy = in.g1();
    InterfaceList::miscTransmitAt = InterfaceList::transmitTimer;
}

void setWeight(Packet& in, int) {
    InterfaceList::redrawActiveInterfaces();
    Player::weight = in.g2b();
    InterfaceList::miscTransmitAt = InterfaceList::transmitTimer;
}

void setLastLogin(Packet& in, int) { Player::lastLogAddress = GameShell::signLink->getReverseDns(in.img4()); }

void setExchangeOffer(Packet& in, int) {
    const int offer = in.g1();
    if (in.at(in.offset) == 0) StockMarketManager::offers[offer] = makeRef<StockMarketOffer>();
    else StockMarketManager::offers[offer] = makeRef<StockMarketOffer>(Protocol::inboundBuffer);
    StockMarketManager::transmitAt = InterfaceList::transmitTimer;
}

void deleteInventory(Packet& in, int) {
    const int id = in.ig2();
    Inv::delete_(id);
    Inv::updates.add(id & 0x7FFF);
}

// The camera

void moveCamera(Packet& in, int) {
    const int verifyId = in.g2(), x = in.g1(), y = in.g1(), height = in.g2(), step = in.g1(), speed = in.g1();
    Protocol::setVerifyId(verifyId);
    Camera::goTo({x, y, height, step, speed}, true);
}

void turnCamera(Packet& in, int) {
    const int verifyId = in.g2(), x = in.g1(), y = in.g1(), height = in.g2(), step = in.g1(), speed = in.g1();
    Protocol::setVerifyId(verifyId);
    Camera::lookAt({x, y, height, step, speed});
}

void setCameraAngles(Packet& in, int) {
    const int yaw = in.ig2(), verifyId = in.g2(), pitch = in.g2();
    Protocol::setVerifyId(verifyId);
    Camera::setAngles(pitch, yaw);
}

void shakeCamera(Packet& in, int) {
    const int verifyId = in.g2(), what = in.g1(), random = in.g1(), amplitude = in.g1(), frequency = in.g1(), time = in.g2();
    Protocol::setVerifyId(verifyId);
    Camera::shakes[what] = {true, random, amplitude, frequency, time};
}

void releaseCamera(Packet& in, int) {
    Protocol::setVerifyId(in.g2());
    Camera::release();
}

// Sound

void playSong(Packet& in, int) { MusicPlayer::playSong(idOrNone(in.ig2add())); }

void playJingle(Packet& in, int) {
    in.ig3();  // how loud, which this version ignores
    MusicPlayer::playJingle(idOrNone(in.ig2()));
}

void playSound(Packet& in, int) {
    const int sound = in.g2(), loops = in.g1(), delay = in.g2();
    SoundPlayer::play(loops, idOrNone(sound), delay);
}

// The minimap, and arrows that show where to go

void clearMapFlag(Packet&, int) { MiniMap::flagX = 0; }
void setMapState(Packet& in, int) { MiniMap::state = in.g1(); }

void setHintArrow(Packet& in, int) {
    const int packed = in.g1();
    const Ref<MapMarker> marker = makeRef<MapMarker>();
    marker->type = packed & 63;
    marker->arrowSpriteId = in.g1();
    if (marker->arrowSpriteId >= Sprites::headhints.length()) return;
    if (marker->type == 1 || marker->type == 10) {  // an NPC, a player
        marker->actorTargetId = in.g2();
        in.offset += 3;
    } else if (marker->type >= 2 && marker->type <= 6) {  // on a tile: its middle, west, east, south or north
        static const int PLACES[5][2] = {{64, 64}, {0, 64}, {128, 64}, {64, 0}, {64, 128}};
        marker->targetXFine = PLACES[marker->type - 2][0];
        marker->targetYFine = PLACES[marker->type - 2][1];
        marker->type = 2;
        marker->targetX = in.g2();
        marker->targetY = in.g2();
        marker->targetHeight = in.g1();
    }
    marker->playerModelId = idOrNone(in.g2());
    MiniMap::hintMapMarkers[packed >> 6] = marker;
}

// The texts for what the mouse does

void setPlayerOption(Packet& in, int) {
    const int cursor = in.ig2add();
    const bool isSecondary = in.g1() == 0;
    const int slot = in.g1() - 1;
    const Text option = in.gjstr();
    if (slot < 0 || slot >= 8) return;
    Player::options[slot] = option.equalsIgnoreCase("null") ? Text() : option;
    Player::cursors[slot] = idOrNone(cursor);
    Player::secondaryOptions[slot] = isSecondary;
}

void setWalkText(Packet& in, int length) { MiniMenu::walkText = length == 0 ? LocalizedText::WALKHERE : in.gjstr(); }

// The client itself

void logOut(Packet&, int) { LoginManager::processLogout(); }

void setRebootTimer(Packet& in, int) {
    Player::rebootTimer = in.g2() * 30;
    InterfaceList::miscTransmitAt = InterfaceList::transmitTimer;
}

void checkReflection(Packet&, int length) { ReflectionCheck::push(GameShell::signLink, Protocol::inboundBuffer, length); }

void setUserId(Packet& in, int) {
    if (client::uid == nullptr) return;
    try {
        client::uid->write(0, in.data.data(), 24);
    } catch (const jvm::Exception&) {
    }
}

void setSettings(Packet& in, int) { client::settings = in.gjstr(); }

void openUrl(Packet& in, int length) {
    if (GameShell::fullScreenFrame != nullptr) DisplayMode::setWindowMode(false, Preferences::favoriteWorlds, -1, -1);
    const Array<int8_t> bytes(length);
    in.gBytesIsaac(bytes, length);
    const Text url = Text::fromBytes(bytes, 0, length);
    if (GameShell::frame == nullptr && (SignLink::clientMode == 3 || !jvm::startsWith(SignLink::osName, jvm::String("win")) || client::haveIe6)) {
        ScriptRunner::openUrl(url, true);
    } else {
        ScriptRunner::url = url;
        Protocol::newTab = true;
        Protocol::openUrlRequest = GameShell::signLink->openUrl(jvm::newStringLatin1(url.toByteArray()));
    }
}

} // namespace

const std::vector<ServerPacket> GamePackets::all = {
    {60, 3, setVarp},
    {226, 6, setVarpLarge},
    {37, 3, setVarbit},
    {84, 6, setVarbitLarge},
    {89, 0, resetVarps},
    {128, 0, restoreVarps},
    {38, 6, setSkill},
    {234, 1, setRunEnergy},
    {159, 2, setWeight},
    {164, 4, setLastLogin},
    {116, 20, setExchangeOffer},
    {191, 2, deleteInventory},
    {154, 8, moveCamera},
    {125, 8, turnCamera},
    {187, 6, setCameraAngles},
    {27, 8, shakeCamera},
    {24, 2, releaseCamera},
    {4, 2, playSong},
    {208, 5, playJingle},
    {172, 5, playSound},
    {153, 0, clearMapFlag},
    {192, 1, setMapState},
    {217, 9, setHintArrow},
    {44, ServerPacket::BYTE, setPlayerOption},
    {160, ServerPacket::BYTE, setWalkText},
    {86, 0, logOut},
    {85, 2, setRebootTimer},
    {114, ServerPacket::SHORT, checkReflection},
    {169, 24, setUserId},
    {142, ServerPacket::BYTE, setSettings},
    {42, ServerPacket::BYTE, openUrl},
};

} // namespace rt4
