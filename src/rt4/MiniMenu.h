#ifndef RT4_MINIMENU_H
#define RT4_MINIMENU_H

#include "jvm/jvm.h"

namespace rt4 {

class Component;
class JagString;
class NpcType;
class Player;

class MiniMenu : public jvm::JObject {
public:
    static jvm::Ref<JagString> COLOR_GREEN;
    static jvm::Ref<JagString> ARROW_ORANGE;
    static jvm::JArray<jvm::Ref<JagString> > ops;
    static jvm::JArray<jvm::Ref<JagString> > opBases;
    static jvm::JArray<int16_t> actions;
    static jvm::JArray<int> cursors;
    static jvm::JArray<int64_t> keys;
    static jvm::JArray<int> intArgs1;
    static jvm::JArray<int> intArgs2;
    static jvm::Ref<JagString> COLOR_RED;
    static jvm::Ref<JagString> COLOR_LIGHT_RED;
    static jvm::Ref<JagString> COLOR_ORANGE;
    static jvm::Ref<JagString> COLOR_LIGHT_ORANGE;
    static jvm::Ref<JagString> COLOR_LIGHT_GREEN;
    static jvm::Ref<JagString> COLOR_YELLOW_GREEN;
    static jvm::Ref<JagString> COLOR_YELLOW;
    static jvm::Ref<JagString> COLOR_BRIGHT_GREEN;
    static constexpr bool DEBUG_OPS = false;
    static jvm::Ref<JagString> ARROW_SUFFIX;
    static jvm::Ref<JagString> MORE_OPTIONS_PREFIX;
    static jvm::Ref<JagString> COLON_SEPARATOR;
    static jvm::Ref<JagString> ARROW_YELLOW;
    static jvm::Ref<JagString> ARROW_PLAIN;
    static jvm::Ref<JagString> COLOR_ITEM_ORANGE;
    static jvm::Ref<JagString> CLOSE_PARENTHESIS;
    static jvm::Ref<JagString> PLUS;
    static jvm::Ref<JagString> OPEN_PARENTHESIS;
    static jvm::Ref<JagString> COLOR_WHITE;
    static jvm::Ref<JagString> ARROW_CYAN;
    static jvm::Ref<JagString> QUANTITY_SEPARATOR;
    static jvm::Ref<JagString> NULL_;
    static jvm::Ref<JagString> ARROW_WHITE;
    static jvm::Ref<JagString> COLOR_CYAN;
    static jvm::Ref<JagString> NULL_TEXT;
    static jvm::JArray<int> tooltipBounds;
    static jvm::JArray<int16_t> PLAYER_OPTION_ACTION_CODES;
    static jvm::Ref<JagString> selectedObjText;
    static jvm::Ref<JagString> targetVerb;
    static int size;
    static jvm::Ref<Component> pressedInventoryComponent;
    static jvm::Ref<JagString> targetOpBase;
    static int itemTargetMode;
    static int targetMask;
    static int selectedObjId;
    static int targetChildId;
    static int itemInteractionTick;
    static int targetInterfaceId;
    static bool walkPending;
    static int walkDestPlane;
    static int walkDestTileX;
    static int walkDestTileY;
    static int clickTileX;
    static int clickTileY;
    static int clickOffsetY;
    static int targetCursorId;
    static int pressedSlotIndex;
    static jvm::Ref<JagString> walkText;
    static int minimapWalkState;
    static int pickResultCount;
    static int defaultCursorId;
    static int selectedObjSlot;
    static int targetParamId;
    static bool isTargeting;
    static int clickedInventoryIndex;
    static int gregorianDateSeed;
    static int clickProcessingState;
    static constexpr int WALK_HERE = 60;
    static constexpr int NPC_ACTION_1 = 17;
    static constexpr int NPC_ACTION_2 = 16;
    static constexpr int NPC_ACTION_3 = 4;
    static constexpr int NPC_ACTION_4 = 19;
    static constexpr int NPC_ACTION_5 = 2;
    static constexpr int NPC_EXAMINE = 1007;
    static constexpr int PLAYER_ACTION_1 = 30;
    static constexpr int PLAYER_ACTION_BLOCK = 34;
    static constexpr int PLAYER_ACTION_TRADE = 29;
    static constexpr int PLAYER_REQ_ASSIST_ACTION = 37;
    static constexpr int PLAYER_FOLLOW_ACTION = 31;
    static constexpr int PLAYER_ACTION_5 = 57;
    static constexpr int OBJ_ACTION_1 = 47;
    static constexpr int OBJ_EQUIP_ACTION = 5;
    static constexpr int OBJ_ACTION_4 = 35;
    static constexpr int OBJ_OPERATE_ACTION = 23;
    static constexpr int OBJ_ACTION_5 = 58;
    static constexpr int OBJ_EXAMINE = 1002;
    static constexpr int OBJ_PLAYER_ACTION = 1;
    static constexpr int OBJ_OBJSTACK_ACTION = 33;
    static constexpr int OBJ_NPC_ACTION = 26;
    static constexpr int OBJ_LOC_ACTION = 14;
    static constexpr int OBJ_OBJ_ACTION = 40;
    static constexpr int OBJSTACK_ACTION_1 = 18;
    static constexpr int OBJSTACK_ACTION_2 = 20;
    static constexpr int LOC_ACTION_1 = 42;
    static constexpr int LOC_ACTION_2 = 50;
    static constexpr int LOC_ACTION_3 = 49;
    static constexpr int LOC_ACTION_4 = 46;
    static constexpr int LOC_ACTION_5 = 1001;
    static constexpr int LOC_ACTION_EXAMINE = 1004;
    static constexpr int COMPONENT_ACTION_CLOSE = 28;
    static constexpr int COMPONENT_OBJSTACK_ACTION = 39;
    static constexpr int OBJ_IN_COMPONENT_ACTION_4 = 43;
    static constexpr int COMPONENT_LOC_ACTION = 38;
    static constexpr int LOGOUT_ACTION_2 = 59;
    static constexpr int LOGOUT_ACTION = 51;
    static constexpr int OBJ_IN_COMPONENT_ACTION_1 = 25;
    static constexpr int COMPONENT_PLAYER_ACTION = 15;
    static constexpr int COMPONENT_OBJ_ACTION = 3;
    static constexpr int COMPONENT_NPC_ACTION = 45;
    static constexpr int OBJ_EXAMINE_IN_COMPONENT = 1006;
    static constexpr int UNKNOWN_13 = 13;
    static constexpr int UNKNOWN_22 = 22;
    static constexpr int UNKNOWN_48 = 48;
    static constexpr int UNKNOWN_12 = 12;
    static constexpr int UNKNOWN_36 = 36;
    static constexpr int UNKNOWN_6 = 6;
    static constexpr int UNKNOWN_24 = 24;
    static constexpr int UNKNOWN_7 = 7;
    static constexpr int UNKNOWN_8 = 8;
    static constexpr int UNKNOWN_11 = 11;
    static constexpr int UNKNOWN_32 = 32;
    static constexpr int UNKNOWN_21 = 21;
    static constexpr int UNKNOWN_9 = 9;
    static constexpr int UNKNOWN_1003 = 1003;
    static constexpr int UNKNOWN_41 = 41;
    static constexpr int UNKNOWN_10 = 10;
    static constexpr int UNKNOWN_44 = 44;

    MiniMenu();
    virtual ~MiniMenu();

    static void addComponentEntries(int mouseY, int mouseX, jvm::Ref<Component> component);
    static void add(int cursor, int64_t key, jvm::Ref<JagString> opName, int intArg1, int16_t action, jvm::Ref<JagString> op, int intArg2);
    static void sort();
    static void remove(int i);
    static jvm::Ref<JagString> getOp(int i);
    static void doAction(int actionIndex);
    static jvm::Ref<JagString> getCombatLevelColor(int otherLevel, int selfLevel);
    static void addEntries(int screenY, int width, int height, int screenX, int mouseY, int mouseX);
    static jvm::Ref<JagString> getTooltipText();
    static jvm::JArray<jvm::Ref<JagString> > annotateOps(jvm::JArray<jvm::Ref<JagString> > ops);
    static void addNpcEntries(jvm::Ref<NpcType> npcType, int npcIndex, int key, int intArg2);
    static void addPlayerEntries(int playerIndex, int key, jvm::Ref<Player> other, int intArg2);
    static int getOpCursor(int opIndex, jvm::Ref<Component> component);
    static void setWalkDestination(int plane, int tileX, int tileY);
    static bool isComponentOptionAction(int index);
    static bool handleSpecialButtonAction(jvm::Ref<Component> component);
    static void cancelTargeting();
    static void startTargeting(int interfaceId, int childId, int mask, int paramId, int cursorId, int defaultCursor);
    static void renderTooltip(jvm::Ref<Component> component, int y, int x);
    static void processClick();
    static void sendComponentClickPacket(int slot, int componentId);
    static void drawA();
    static void drawB();

    static void clinit();
};

} // namespace rt4

#endif
