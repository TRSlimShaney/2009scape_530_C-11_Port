#ifndef RT4_COMPONENT_H
#define RT4_COMPONENT_H

#include "core/Text.h"
#include "jvm/jvm.h"
#include "script/ScriptValue.h"
#include "core/ObjectCache.h"

namespace rt4 {

class Buffer;
class Font;
class IndexedSprite;
class Model;
class PlayerAppearance;
class SeqType;
class ServerActiveProperties;
class Sprite;

class Component : public jvm::JObject {
public:
    static ObjectCache<Ref<Sprite>> sprites;
    static ObjectCache<Ref<Model>> models;
    static ObjectCache<Ref<Font>> fonts;
    static bool loadFailed;
    ScriptCall onFriendTransmit;
    ScriptCall onStatTransmit;
    ScriptCall onLoad;
    ScriptCall onVarcTransmit;
    ScriptCall onClickRepeat;
    ScriptCall onDrag;
    JArray<Text> ops;
    JArray<Text> invOptions;
    ScriptCall onInvTransmit;
    JArray<int> inventoryTriggers;
    ScriptCall onWidgetsOpenClose;
    bool vFlip{};
    ScriptCall onHold;
    ScriptCall onScroll;
    JArray<int> varcstrTriggers;
    int type{};
    JArray<int> invSprite;
    bool hFlip{};
    int modelId{};
    ScriptCall onUse;
    ScriptCall onDialogAbort;
    JArray<int> clickMaskStart;
    JArray<int> varcTriggers;
    ScriptCall onMinimapUnlock;
    ScriptCall onKey;
    ScriptCall onVarcstrTransmit;
    ScriptCall onDragRelease;
    JArray<int8_t> keyModifiers;
    ScriptCall onResize;
    ScriptCall onRelease;
    ScriptCall onMouseOver;
    JArray<int> dragTargets;
    JArray<int> objTypes;
    ScriptCall onMsg;
    JArray<Ref<Component>> createdComponents;
    JArray<int8_t> keyCodes;
    ScriptCall onStockTransmit;
    ScriptCall onTimer;
    JArray<int> invOffsetX;
    JArray<int> statTriggers;
    JArray<int> cs1ComparisonOpcodes;
    ScriptCall onMouseRepeat;
    ScriptCall onMouseLeave;
    ScriptCall onVarpTransmit;
    JArray<int> varpTriggers;
    JArray<int> clickMaskWidth;
    ScriptCall onDragStart;
    JArray<JArray<int>> cs1Scripts;
    JArray<int> keyRepeatDelays;
    JArray<int> invOffsetY;
    ScriptCall onUseWith;
    JArray<int> cs1ComparisonOperands;
    JArray<int> keyRepeatTimers;
    ScriptCall onClanTransmit;
    ScriptCall onOptionClick;
    ScriptCall onMiscTransmit;
    JArray<int> objCounts;
    bool spriteTiling = false;
    int aspectHeight = 1;
    int height = 0;
    int halign = 0;
    int modelZoom = 100;
    int8_t xMode = (int8_t)0;
    int y = 0;
    int dragDeadzone = 0;
    int activeModelSeqId = -1;
    int16_t modelNearClip = (int16_t)3000;
    int modelXAngle = 0;
    int modelOriginY = 0;
    bool modelOrtho = false;
    bool filled = false;
    int dragDeadtime = 0;
    int scrollY = 0;
    int spriteId = -1;
    int vpadding = 0;
    bool hidden = false;
    int lineWidth = 1;
    int defaultTargetCursor = -1;
    int createdComponentId = -1;
    bool dragging = false;
    Text optionSuffix;
    bool mouseOver = false;
    int valign = 0;
    int hoverOverlayer = -1;
    bool lineFlipped = false;
    int targetCursor = -1;
    int8_t dynamicHeightValue = (int8_t)0;
    int scrollMaxV = 0;
    bool dragRenderBehavior = false;
    bool shadowed = false;
    int rectangleLoop = -1;
    int seqNextFrame = 1;
    int overColor = 0;
    bool if3 = false;
    static Ref<ServerActiveProperties> DEFAULT_SERVER_ACTIVE_PROPERTIES;
    Ref<ServerActiveProperties> properties;
    int activeColor = 0;
    Text text;
    int width = 0;
    int scrollX = 0;
    bool noClickThrough = false;
    int activeModelId = -1;
    int overlayer = -1;
    int aspectWidth = 1;
    int objId = -1;
    int activeOverColor = 0;
    int modelZOffset = 0;
    Text optionBase;
    int updatedVarcsReaderIndex = 0;
    int baseWidth = 0;
    int invMarginX = 0;
    int lastTransmitTimer = -1;
    bool hasAlpha = false;
    int modelViewportWidth = 0;
    int alpha = 0;
    int modelXOffset = 0;
    Text optionCircumfix;
    int modelRotationSpeed = 0;
    Text activeText;
    int outlineThickness = 0;
    int modelFrameCycle = -1;
    int updatedVarcstrsReaderIndex = 0;
    int modelOriginX = 0;
    int invMarginY = 0;
    int baseHeight = 0;
    int id = -1;
    int activeSpriteId = -1;
    int8_t yMode = (int8_t)0;
    int seqCycle = 0;
    int font = -1;
    int scrollMaxH = 0;
    int updatedInventoriesReaderIndex = 0;
    int16_t modelViewAngle = (int16_t)0;
    int angle2d = 0;
    int modelSeqId = -1;
    Text option;
    int modelYOffset = 0;
    int objCount = 0;
    int rectangle = -1;
    int clientCode = 0;
    int shadowColor = 0;
    Ref<Component> dragParent;
    int updatedStatsReaderIndex = 0;
    int modelType = 1;
    bool modelTransparent = false;
    int8_t dynamicWidthValue = (int8_t)0;
    int activeModelType = 1;
    int modelViewportHeight = 0;
    int modelYAngle = 0;
    bool hasEventHandlers = false;
    int baseX = 0;
    int x = 0;
    int baseY = 0;
    bool objDrawText = true;
    int seqFrame = 0;
    int updatedVarpsReaderIndex = 0;
    int color = 0;
    int buttonType = 0;

    Component();
    virtual ~Component();

    static void clean();
    static void clear();
    static void removeOld();
    void setDragTarget(int index, int target);
    bool buildClickMask();
    void setOp(Text op, int index);
    void decodeIf1(Ref<Buffer> buffer);
    Ref<Sprite> getInvSprite(int index);
    ScriptCall decodeEventHandler(Ref<Buffer> buffer);
    JArray<int> decodeTriggers(Ref<Buffer> buffer);
    void swapObjs(int oldIndex, int newIndex);
    Ref<Model> getModel(int frame, Ref<SeqType> seq, int nextFrame, int tweenDelta, bool active, Ref<PlayerAppearance> appearance);
    Ref<Sprite> getSprite(bool active);
    void decodeIf3(Ref<Buffer> buffer);
    Ref<Font> getFont(JArray<Ref<IndexedSprite>> nameIcons);

    static void clinit();
};

} // namespace rt4

#endif
