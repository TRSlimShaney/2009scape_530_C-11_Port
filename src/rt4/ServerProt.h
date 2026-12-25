#ifndef RT4_SERVERPROT_H
#define RT4_SERVERPROT_H

#include "jvm/jvm.h"

namespace rt4 {

class ServerProt : public jvm::JObject {
public:
    static constexpr int REBUILD_NORMAL = 162;
    static constexpr int REBUILD_REGION = 214;
    static constexpr int UPDATE_ZONE_FULL_FOLLOWS = 112;
    static constexpr int UPDATE_ZONE_PARTIAL_FOLLOWS = 26;
    static constexpr int UPDATE_ZONE_PARTIAL_ENCLOSED = 230;
    static constexpr int OBJ_COUNT = 14;
    static constexpr int MAP_PROJANIM_2 = 16;
    static constexpr int SPOTANIM_SPECIFIC = 17;
    static constexpr int LOC_ANIM = 20;
    static constexpr int OBJ_REVEAL = 33;
    static constexpr int SOUND_AREA = 97;
    static constexpr int MAP_PROJANIM = 104;
    static constexpr int MAP_PROJANIM_3 = 121;
    static constexpr int OBJ_ADD = 135;
    static constexpr int LOC_ADD = 179;
    static constexpr int LOC_DEL = 195;
    static constexpr int LOC_ADD_CHANGE = 202;
    static constexpr int OBJ_DEL = 240;
    static constexpr int NPC_INFO = 32;
    static constexpr int PLAYER_INFO = 225;
    static constexpr int VARBIT_SMALL = 37;
    static constexpr int VARBIT_LARGE = 84;
    static constexpr int VARP_SMALL = 60;
    static constexpr int VARP_LARGE = 226;
    static constexpr int CLIENT_SETVARC_SMALL = 65;
    static constexpr int CLIENT_SETVARC_LARGE = 69;
    static constexpr int RESET_CLIENT_VARCACHE = 89;
    static constexpr int FORCE_VARP_REFRESH = 128;
    static constexpr int MESSAGE_GAME = 70;
    static constexpr int IF_SETCOLOUR = 2;
    static constexpr int CHAT_FILTER_SETTINGS = 232;
    static constexpr int MESSAGE_PRIVATE = 0;
    static constexpr int MESSAGE_QUICKCHAT_PRIVATE = 247;
    static constexpr int MESSAGE_PRIVATE_ECHO = 71;
    static constexpr int MESSAGE_QUICKCHAT_PRIVATE_ECHO = 141;
    static constexpr int MESSAGE_CLANCHANNEL = 54;
    static constexpr int CLAN_QUICK_CHAT = 81;
    static constexpr int JOIN_CLAN_CHAT = 55;
    static constexpr int FRIENDLIST_LOADED = 197;
    static constexpr int UPDATE_FRIENDLIST = 62;
    static constexpr int UPDATE_IGNORELIST = 126;
    static constexpr int IF_SETHIDE = 21;
    static constexpr int IF_SETANIM = 36;
    static constexpr int IF_SETOBJECT = 50;
    static constexpr int IF_SETPLAYERHEAD = 66;
    static constexpr int IF_SETNPCHEAD = 73;
    static constexpr int IF_SETMODEL = 130;
    static constexpr int IF_SETPOSITION = 119;
    static constexpr int IF_SETANGLE = 132;
    static constexpr int IF_OPENSUB = 145;
    static constexpr int IF_CLOSESUB = 149;
    static constexpr int IF_OPENTOP = 155;
    static constexpr int SET_INTERFACE_SETTINGS = 165;
    static constexpr int IF_SETSCROLLPOS = 220;
    static constexpr int IF_SETTEXT1 = 171;
    static constexpr int IF_SETTEXT2 = 48;
    static constexpr int IF_SETTEXT3 = 123;
    static constexpr int WIDGETSTRUCT_SETTING = 9;
    static constexpr int INTERFACE_ANIMATE_ROTATE = 207;
    static constexpr int GAME_FRAME_UNK = 209;
    static constexpr int DELETE_INVENTORY = 191;
    static constexpr int SWITCH_WIDGET = 176;
    static constexpr int GENERATE_CHAT_HEAD_FROM_BODY = 111;
    static constexpr int UPDATE_INV_CLEAR = 144;
    static constexpr int UPDATE_INV_PARTIAL = 22;
    static constexpr int UPDATE_INV_FULL = 105;
    static constexpr int LOGOUT = 86;
    static constexpr int UPDATE_RUNENERGY = 234;
    static constexpr int UPDATE_RUNWEIGHT = 159;
    static constexpr int UPDATE_REBOOT_TIMER = 85;
    static constexpr int UPDATE_STAT = 38;
    static constexpr int MIDI_SONG = 4;
    static constexpr int MIDI_JINGLE = 208;
    static constexpr int SYNTH_SOUND = 172;
    static constexpr int HINT_ARROW = 217;
    static constexpr int UPDATE_UID192 = 169;
    static constexpr int URL_OPEN = 42;
    static constexpr int CAM_RESET = 24;
    static constexpr int CAM_SHAKE = 27;
    static constexpr int SPOTANIM_ENTITY = 56;
    static constexpr int NPC_ANIM_SPECIFIC = 102;
    static constexpr int CAM_LOOKAT = 125;
    static constexpr int RESET_ANIMS = 131;
    static constexpr int LAST_LOGIN_INFO = 164;
    static constexpr int CAM_FORCEANGLE = 187;
    static constexpr int LOC_ANIM_SPECIFIC = 235;
    static constexpr int RUN_CS2 = 115;
    static constexpr int SET_INTERACTION = 44;
    static constexpr int GRAND_EXCHANGE_OFFERS = 116;
    static constexpr int CLEAR_MINIMAP_FLAG = 153;
    static constexpr int SET_MINIMAP_STATE = 192;
    static constexpr int REFLECTION_CHEAT_CHECK = 114;
    static constexpr int TELEPORT_LOCAL_PLAYER = 13;
    static constexpr int SET_SETTINGS_STRING = 142;
    static constexpr int SET_WALK_TEXT = 160;
    static constexpr int CAMERA_DETACH = 154;
    static constexpr int UPDATE_CLAN = 196;

    ServerProt();
    virtual ~ServerProt();

};

} // namespace rt4

#endif
