// rt4/ServerProt.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/ServerProt.h"

#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- ServerProt ------------------------------------------------------------

constexpr jint ServerProt::REBUILD_NORMAL;
constexpr jint ServerProt::REBUILD_REGION;
constexpr jint ServerProt::UPDATE_ZONE_FULL_FOLLOWS;
constexpr jint ServerProt::UPDATE_ZONE_PARTIAL_FOLLOWS;
constexpr jint ServerProt::UPDATE_ZONE_PARTIAL_ENCLOSED;
constexpr jint ServerProt::OBJ_COUNT;
constexpr jint ServerProt::MAP_PROJANIM_2;
constexpr jint ServerProt::SPOTANIM_SPECIFIC;
constexpr jint ServerProt::LOC_ANIM;
constexpr jint ServerProt::OBJ_REVEAL;
constexpr jint ServerProt::SOUND_AREA;
constexpr jint ServerProt::MAP_PROJANIM;
constexpr jint ServerProt::MAP_PROJANIM_3;
constexpr jint ServerProt::OBJ_ADD;
constexpr jint ServerProt::LOC_ADD;
constexpr jint ServerProt::LOC_DEL;
constexpr jint ServerProt::LOC_ADD_CHANGE;
constexpr jint ServerProt::OBJ_DEL;
constexpr jint ServerProt::NPC_INFO;
constexpr jint ServerProt::PLAYER_INFO;
constexpr jint ServerProt::VARBIT_SMALL;
constexpr jint ServerProt::VARBIT_LARGE;
constexpr jint ServerProt::VARP_SMALL;
constexpr jint ServerProt::VARP_LARGE;
constexpr jint ServerProt::CLIENT_SETVARC_SMALL;
constexpr jint ServerProt::CLIENT_SETVARC_LARGE;
constexpr jint ServerProt::RESET_CLIENT_VARCACHE;
constexpr jint ServerProt::FORCE_VARP_REFRESH;
constexpr jint ServerProt::MESSAGE_GAME;
constexpr jint ServerProt::IF_SETCOLOUR;
constexpr jint ServerProt::CHAT_FILTER_SETTINGS;
constexpr jint ServerProt::MESSAGE_PRIVATE;
constexpr jint ServerProt::MESSAGE_QUICKCHAT_PRIVATE;
constexpr jint ServerProt::MESSAGE_PRIVATE_ECHO;
constexpr jint ServerProt::MESSAGE_QUICKCHAT_PRIVATE_ECHO;
constexpr jint ServerProt::MESSAGE_CLANCHANNEL;
constexpr jint ServerProt::CLAN_QUICK_CHAT;
constexpr jint ServerProt::JOIN_CLAN_CHAT;
constexpr jint ServerProt::FRIENDLIST_LOADED;
constexpr jint ServerProt::UPDATE_FRIENDLIST;
constexpr jint ServerProt::UPDATE_IGNORELIST;
constexpr jint ServerProt::IF_SETHIDE;
constexpr jint ServerProt::IF_SETANIM;
constexpr jint ServerProt::IF_SETOBJECT;
constexpr jint ServerProt::IF_SETPLAYERHEAD;
constexpr jint ServerProt::IF_SETNPCHEAD;
constexpr jint ServerProt::IF_SETMODEL;
constexpr jint ServerProt::IF_SETPOSITION;
constexpr jint ServerProt::IF_SETANGLE;
constexpr jint ServerProt::IF_OPENSUB;
constexpr jint ServerProt::IF_CLOSESUB;
constexpr jint ServerProt::IF_OPENTOP;
constexpr jint ServerProt::SET_INTERFACE_SETTINGS;
constexpr jint ServerProt::IF_SETSCROLLPOS;
constexpr jint ServerProt::IF_SETTEXT1;
constexpr jint ServerProt::IF_SETTEXT2;
constexpr jint ServerProt::IF_SETTEXT3;
constexpr jint ServerProt::WIDGETSTRUCT_SETTING;
constexpr jint ServerProt::INTERFACE_ANIMATE_ROTATE;
constexpr jint ServerProt::GAME_FRAME_UNK;
constexpr jint ServerProt::DELETE_INVENTORY;
constexpr jint ServerProt::SWITCH_WIDGET;
constexpr jint ServerProt::GENERATE_CHAT_HEAD_FROM_BODY;
constexpr jint ServerProt::UPDATE_INV_CLEAR;
constexpr jint ServerProt::UPDATE_INV_PARTIAL;
constexpr jint ServerProt::UPDATE_INV_FULL;
constexpr jint ServerProt::LOGOUT;
constexpr jint ServerProt::UPDATE_RUNENERGY;
constexpr jint ServerProt::UPDATE_RUNWEIGHT;
constexpr jint ServerProt::UPDATE_REBOOT_TIMER;
constexpr jint ServerProt::UPDATE_STAT;
constexpr jint ServerProt::MIDI_SONG;
constexpr jint ServerProt::MIDI_JINGLE;
constexpr jint ServerProt::SYNTH_SOUND;
constexpr jint ServerProt::HINT_ARROW;
constexpr jint ServerProt::UPDATE_UID192;
constexpr jint ServerProt::URL_OPEN;
constexpr jint ServerProt::CAM_RESET;
constexpr jint ServerProt::CAM_SHAKE;
constexpr jint ServerProt::SPOTANIM_ENTITY;
constexpr jint ServerProt::NPC_ANIM_SPECIFIC;
constexpr jint ServerProt::CAM_LOOKAT;
constexpr jint ServerProt::RESET_ANIMS;
constexpr jint ServerProt::LAST_LOGIN_INFO;
constexpr jint ServerProt::CAM_FORCEANGLE;
constexpr jint ServerProt::LOC_ANIM_SPECIFIC;
constexpr jint ServerProt::RUN_CS2;
constexpr jint ServerProt::SET_INTERACTION;
constexpr jint ServerProt::GRAND_EXCHANGE_OFFERS;
constexpr jint ServerProt::CLEAR_MINIMAP_FLAG;
constexpr jint ServerProt::SET_MINIMAP_STATE;
constexpr jint ServerProt::REFLECTION_CHEAT_CHECK;
constexpr jint ServerProt::TELEPORT_LOCAL_PLAYER;
constexpr jint ServerProt::SET_SETTINGS_STRING;
constexpr jint ServerProt::SET_WALK_TEXT;
constexpr jint ServerProt::CAMERA_DETACH;
constexpr jint ServerProt::UPDATE_CLAN;

ServerProt::ServerProt() {
}

ServerProt::~ServerProt() {
}


} // namespace rt4
