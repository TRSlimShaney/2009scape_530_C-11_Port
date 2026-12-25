#include "rt4/ServerProt.h"

#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

constexpr int ServerProt::REBUILD_NORMAL;
constexpr int ServerProt::REBUILD_REGION;
constexpr int ServerProt::UPDATE_ZONE_FULL_FOLLOWS;
constexpr int ServerProt::UPDATE_ZONE_PARTIAL_FOLLOWS;
constexpr int ServerProt::UPDATE_ZONE_PARTIAL_ENCLOSED;
constexpr int ServerProt::OBJ_COUNT;
constexpr int ServerProt::MAP_PROJANIM_2;
constexpr int ServerProt::SPOTANIM_SPECIFIC;
constexpr int ServerProt::LOC_ANIM;
constexpr int ServerProt::OBJ_REVEAL;
constexpr int ServerProt::SOUND_AREA;
constexpr int ServerProt::MAP_PROJANIM;
constexpr int ServerProt::MAP_PROJANIM_3;
constexpr int ServerProt::OBJ_ADD;
constexpr int ServerProt::LOC_ADD;
constexpr int ServerProt::LOC_DEL;
constexpr int ServerProt::LOC_ADD_CHANGE;
constexpr int ServerProt::OBJ_DEL;
constexpr int ServerProt::NPC_INFO;
constexpr int ServerProt::PLAYER_INFO;
constexpr int ServerProt::VARBIT_SMALL;
constexpr int ServerProt::VARBIT_LARGE;
constexpr int ServerProt::VARP_SMALL;
constexpr int ServerProt::VARP_LARGE;
constexpr int ServerProt::CLIENT_SETVARC_SMALL;
constexpr int ServerProt::CLIENT_SETVARC_LARGE;
constexpr int ServerProt::RESET_CLIENT_VARCACHE;
constexpr int ServerProt::FORCE_VARP_REFRESH;
constexpr int ServerProt::MESSAGE_GAME;
constexpr int ServerProt::IF_SETCOLOUR;
constexpr int ServerProt::CHAT_FILTER_SETTINGS;
constexpr int ServerProt::MESSAGE_PRIVATE;
constexpr int ServerProt::MESSAGE_QUICKCHAT_PRIVATE;
constexpr int ServerProt::MESSAGE_PRIVATE_ECHO;
constexpr int ServerProt::MESSAGE_QUICKCHAT_PRIVATE_ECHO;
constexpr int ServerProt::MESSAGE_CLANCHANNEL;
constexpr int ServerProt::CLAN_QUICK_CHAT;
constexpr int ServerProt::JOIN_CLAN_CHAT;
constexpr int ServerProt::FRIENDLIST_LOADED;
constexpr int ServerProt::UPDATE_FRIENDLIST;
constexpr int ServerProt::UPDATE_IGNORELIST;
constexpr int ServerProt::IF_SETHIDE;
constexpr int ServerProt::IF_SETANIM;
constexpr int ServerProt::IF_SETOBJECT;
constexpr int ServerProt::IF_SETPLAYERHEAD;
constexpr int ServerProt::IF_SETNPCHEAD;
constexpr int ServerProt::IF_SETMODEL;
constexpr int ServerProt::IF_SETPOSITION;
constexpr int ServerProt::IF_SETANGLE;
constexpr int ServerProt::IF_OPENSUB;
constexpr int ServerProt::IF_CLOSESUB;
constexpr int ServerProt::IF_OPENTOP;
constexpr int ServerProt::SET_INTERFACE_SETTINGS;
constexpr int ServerProt::IF_SETSCROLLPOS;
constexpr int ServerProt::IF_SETTEXT1;
constexpr int ServerProt::IF_SETTEXT2;
constexpr int ServerProt::IF_SETTEXT3;
constexpr int ServerProt::WIDGETSTRUCT_SETTING;
constexpr int ServerProt::INTERFACE_ANIMATE_ROTATE;
constexpr int ServerProt::GAME_FRAME_UNK;
constexpr int ServerProt::DELETE_INVENTORY;
constexpr int ServerProt::SWITCH_WIDGET;
constexpr int ServerProt::GENERATE_CHAT_HEAD_FROM_BODY;
constexpr int ServerProt::UPDATE_INV_CLEAR;
constexpr int ServerProt::UPDATE_INV_PARTIAL;
constexpr int ServerProt::UPDATE_INV_FULL;
constexpr int ServerProt::LOGOUT;
constexpr int ServerProt::UPDATE_RUNENERGY;
constexpr int ServerProt::UPDATE_RUNWEIGHT;
constexpr int ServerProt::UPDATE_REBOOT_TIMER;
constexpr int ServerProt::UPDATE_STAT;
constexpr int ServerProt::MIDI_SONG;
constexpr int ServerProt::MIDI_JINGLE;
constexpr int ServerProt::SYNTH_SOUND;
constexpr int ServerProt::HINT_ARROW;
constexpr int ServerProt::UPDATE_UID192;
constexpr int ServerProt::URL_OPEN;
constexpr int ServerProt::CAM_RESET;
constexpr int ServerProt::CAM_SHAKE;
constexpr int ServerProt::SPOTANIM_ENTITY;
constexpr int ServerProt::NPC_ANIM_SPECIFIC;
constexpr int ServerProt::CAM_LOOKAT;
constexpr int ServerProt::RESET_ANIMS;
constexpr int ServerProt::LAST_LOGIN_INFO;
constexpr int ServerProt::CAM_FORCEANGLE;
constexpr int ServerProt::LOC_ANIM_SPECIFIC;
constexpr int ServerProt::RUN_CS2;
constexpr int ServerProt::SET_INTERACTION;
constexpr int ServerProt::GRAND_EXCHANGE_OFFERS;
constexpr int ServerProt::CLEAR_MINIMAP_FLAG;
constexpr int ServerProt::SET_MINIMAP_STATE;
constexpr int ServerProt::REFLECTION_CHEAT_CHECK;
constexpr int ServerProt::TELEPORT_LOCAL_PLAYER;
constexpr int ServerProt::SET_SETTINGS_STRING;
constexpr int ServerProt::SET_WALK_TEXT;
constexpr int ServerProt::CAMERA_DETACH;
constexpr int ServerProt::UPDATE_CLAN;

ServerProt::ServerProt() {
}

ServerProt::~ServerProt() {
}

} // namespace rt4
