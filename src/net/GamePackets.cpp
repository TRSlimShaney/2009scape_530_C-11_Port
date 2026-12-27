#include <cstdint>
#include <vector>

#include "cache/FileOnDisk.h"
#include "audio/MusicPlayer.h"
#include "audio/SoundPlayer.h"
#include "client/GameShell.h"
#include "client/Archives.h"
#include "client/Client.h"
#include "config/Inv.h"
#include "config/PlayerSkillXpTable.h"
#include "config/Preferences.h"
#include "config/VarpDomain.h"
#include "core/Array.h"
#include "core/Errors.h"
#include "core/LocalizedText.h"
#include "core/Packet.h"
#include "graphics/Sprites.h"
#include "net/HostName.h"
#include "net/LoginManager.h"
#include "net/Protocol.h"
#include "net/ReflectionCheck.h"
#include "net/ServerPackets.h"
#include "net/WebPage.h"
#include "script/ScriptRunner.h"
#include "ui/DisplayMode.h"
#include "ui/InterfaceList.h"
#include "ui/MiniMap.h"
#include "ui/MiniMenu.h"
#include "ui/StockMarketManager.h"
#include "world/Camera.h"
#include "world/Player.h"
#include "world/User.h"

namespace rt4 {

namespace {

// The client's variables

void setVarp(Client& client, Packet& in, int) {
    const int id = in.g2add(), value = in.g1bneg();
    client.varps.set(value, id);
}

void setVarpLarge(Client& client, Packet& in, int) {
    const int value = in.g4(), id = in.g2add();
    client.varps.set(value, id);
}

void setVarbit(Client& client, Packet& in, int) {
    const int value = in.g1add(), id = in.ig2();
    client.varps.setVarbit(value, id);
}

void setVarbitLarge(Client& client, Packet& in, int) {
    const int value = in.ig4(), id = in.ig2add();
    client.varps.setVarbit(value, id);
}

void resetVarps(Client& client, Packet&, int) {
    client.varps.reset();
    client.interfaces.redrawOlder();
    client.varps.updates.addAll();
}

void restoreVarps(Client& client, Packet&, int) { client.varps.restoreAll(); }

// About the user

void setSkill(Client& client, Packet& in, int) {
    client.interfaces.redrawOlder();
    const int level = in.g1add(), experience = in.img4(), skill = in.g1();
    client.skills.experience.at(skill) = experience;
    client.skills.boostedLevels.at(skill) = level;
    client.skills.baseLevels.at(skill) = PlayerSkillXpTable::levelAt(experience);
    client.skills.updates.add(skill);
}

void setRunEnergy(Client& client, Packet& in, int) {
    client.interfaces.redrawOlder();
    client.user.runEnergy = in.g1();
    client.interfaces.miscTransmitAt = client.interfaces.transmitTimer;
}

void setWeight(Client& client, Packet& in, int) {
    client.interfaces.redrawOlder();
    client.user.weight = in.g2b();
    client.interfaces.miscTransmitAt = client.interfaces.transmitTimer;
}

void setLastLogin(Client& client, Packet& in, int) { client.user.lastLogin = HostName::find(in.img4()); }

void setExchangeOffer(Client& client, Packet& in, int) {
    const int offer = in.g1();
    if (in.at(in.offset) == 0) client.stockMarket.offers.at(offer) = makeOwned<StockMarketOffer>();
    else client.stockMarket.offers.at(offer) = makeOwned<StockMarketOffer>(in);
    client.stockMarket.transmitAt = client.interfaces.transmitTimer;
}

void deleteInventory(Client& client, Packet& in, int) {
    const int id = in.ig2();
    client.inventories.remove(id);
    client.inventories.updates.add(id & 0x7FFF);
}

// The camera

void moveCamera(Client& client, Packet& in, int) {
    const int verifyId = in.g2(), x = in.g1(), y = in.g1(), height = in.g2(), step = in.g1(), speed = in.g1();
    client.protocol.setVerifyId(verifyId);
    client.camera.goTo({x, y, height, step, speed}, true);
}

void turnCamera(Client& client, Packet& in, int) {
    const int verifyId = in.g2(), x = in.g1(), y = in.g1(), height = in.g2(), step = in.g1(), speed = in.g1();
    client.protocol.setVerifyId(verifyId);
    client.camera.lookAt({x, y, height, step, speed});
}

void setCameraAngles(Client& client, Packet& in, int) {
    const int yaw = in.ig2(), verifyId = in.g2(), pitch = in.g2();
    client.protocol.setVerifyId(verifyId);
    client.camera.setAngles(pitch, yaw);
}

void shakeCamera(Client& client, Packet& in, int) {
    const int verifyId = in.g2(), what = in.g1(), random = in.g1(), amplitude = in.g1(), frequency = in.g1(), time = in.g2();
    client.protocol.setVerifyId(verifyId);
    client.camera.shakes.at(what) = {true, random, amplitude, frequency, time};
}

void releaseCamera(Client& client, Packet& in, int) {
    client.protocol.setVerifyId(in.g2());
    client.camera.release();
}

// Sound

void playSong(Client& client, Packet& in, int) { client.musicPlayer.playSong(idOrNone(in.ig2add())); }

void playJingle(Client& client, Packet& in, int) {
    in.ig3();  // how loud, which this version ignores
    client.musicPlayer.playJingle(idOrNone(in.ig2()));
}

void playSound(Client& client, Packet& in, int) {
    const int sound = in.g2(), loops = in.g1(), delay = in.g2();
    client.soundPlayer.play(loops, idOrNone(sound), delay);
}

// The minimap, and arrows that show where to go

void clearMapFlag(Client& client, Packet&, int) { client.miniMap.flagX = 0; }
void setMapState(Client& client, Packet& in, int) { client.miniMap.state = in.g1(); }

void setHintArrow(Client& client, Packet& in, int) {
    const int packed = in.g1();
    HintArrow arrow;
    arrow.kind = packed & 63;
    arrow.sprite = in.g1();
    if (arrow.sprite >= client.sprites.headhints.length()) return;
    if (arrow.kind == HintArrow::NPC || arrow.kind == HintArrow::PLAYER) {
        arrow.target = in.g2();
        in.offset += 3;
    } else if (arrow.kind >= 2 && arrow.kind <= 6) {  // on a tile: its middle, west, east, south or north
        static const int PLACES[5][2] = {{64, 64}, {0, 64}, {128, 64}, {64, 0}, {64, 128}};
        arrow.fineX = PLACES[arrow.kind - 2][0];
        arrow.fineY = PLACES[arrow.kind - 2][1];
        arrow.kind = HintArrow::TILE;
        arrow.x = in.g2();
        arrow.y = in.g2();
        arrow.height = in.g1();
    }
    arrow.model = idOrNone(in.g2());
    client.miniMap.arrows[packed >> 6] = arrow;
}

// The texts for what the mouse does

void setPlayerOption(Client& client, Packet& in, int) {
    const int cursor = in.ig2add();
    const bool isSecondary = in.g1() == 0;
    const int slot = in.g1() - 1;
    const Text option = in.gjstr();
    if (slot < 0 || slot >= 8) return;
    client.user.options.at(slot) = option.equalsIgnoreCase("null") ? Text() : option;
    client.user.cursors.at(slot) = idOrNone(cursor);
    client.user.secondaryOptions.at(slot) = isSecondary;
}

void setWalkText(Client& client, Packet& in, int length) { client.miniMenu.walkText = length == 0 ? LocalizedText::of(Phrase::WALKHERE) : in.gjstr(); }

// The client itself

void logOut(Client& client, Packet&, int) { client.login.processLogout(); }

void setRebootTimer(Client& client, Packet& in, int) {
    client.user.rebootTimer = in.g2() * 30;
    client.interfaces.miscTransmitAt = client.interfaces.transmitTimer;
}

void checkReflection(Client& client, Packet& in, int) { client.reflectionCheck.read(in); }

void setUserId(Client& client, Packet& in, int) {
    try {
        client.archives.keepComputerId(in.data.data());
    } catch (const Error&) {
    }
}

void setSettings(Client& client, Packet& in, int) { client.settings = in.gjstr(); }

void openUrl(Client& client, Packet& in, int length) {
    if (client.fullScreenWindow != nullptr) client.displayMode.setWindowMode(false, client.preferences.windowMode, -1, -1);
    const Array<int8_t> bytes(length);
    in.gBytesIsaac(bytes, length);
    WebPage::open(Text::fromBytes(bytes, 0, length));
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
