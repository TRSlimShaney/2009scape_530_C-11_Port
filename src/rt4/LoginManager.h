#ifndef RT4_LOGINMANAGER_H
#define RT4_LOGINMANAGER_H

#include "jvm/jvm.h"

namespace rt4 {

class CollisionMap;
class Component;
class JagString;
class Map;
class MapElementList;
class Packet;
class Sprite;

class LoginManager : public jvm::JObject {
public:
    static Ref<Packet> buffer;
    static Ref<JagString> ZAP;
    static Ref<JagString> UNZAP;
    static Ref<JagString> UNDERWATER_LOC_PREFIX;
    static Ref<JagString> MAP_PREFIX;
    static Ref<JagString> LOC_PREFIX;
    static Ref<JagString> NPC_PREFIX;
    static Ref<JagString> UNDERWATER_MAP_PREFIX;
    static Ref<JagString> UNDERSCORE;
    static JArray<int> WALL_ROTATION_FLAGS;
    static JArray<int> decodedNpcRegions;
    static Ref<JagString> LABELS_SUFFIX;
    static Ref<JagString> COMPLETE_PERCENT;
    static int hopStep;
    static bool pingFailed;
    static int hopTime;
    static int reply;
    static int loops;
    static int step;
    static int disallowResult;
    static int errors;
    static int hopLoops;
    static int hopErrors;
    static int64_t serverKey;
    static int loginType;
    static int staffModLevel;
    static int blackmarks;
    static bool playerUnderage;
    static bool parentalChatConsent;
    static bool playerMember;
    static bool mapMembers;
    static bool mapQuickChat;
    static bool parentalAdvertConsent;
    static JArray<JArray<int8_t>> mapFilesBuffer;
    static JArray<JArray<int8_t>> locationMapFilesBuffer;
    static JArray<int> underWaterLocationsMapFileIds;
    static JArray<JArray<int8_t>> npcSpawnsFilesBuffer;
    static JArray<int> mapFileIds;
    static JArray<JArray<int8_t>> underWaterMapFilesBuffer;
    static JArray<JArray<int>> regionsXteaKeys;
    static JArray<int> regionBitPacked;
    static JArray<int> npcSpawnsFileIds;
    static JArray<int> underWaterMapFileIds;
    static JArray<int> locationsMapFileIds;
    static JArray<JArray<int8_t>> underWaterLocationsMapFilesBuffer;
    static Ref<Map> map;
    static Ref<MapElementList> mapElementList;
    static int mapFlagX;
    static int mapFlagY;
    static int ticksSinceLastPacket;
    static int mapFilesMissingCount;
    static int loadingScreenState;
    static bool glModelsInvalidated;
    static int decodedNpcRegionCount;
    static int loginScreenId;
    static Ref<Sprite> menuSideFillSprite;
    static Ref<Sprite> menuHeaderFillSprite;
    static Ref<Sprite> menuHeaderEdgeSprite;
    static Ref<Sprite> menuBottomEdgeSprite;
    static Ref<Sprite> menuBottomFillSprite;
    static Ref<Component> tooltipComponent;
    static int menuHighlightTextColor;
    static int menuTextColor;
    static int menuFillColor;
    static int menuFillTransparency;
    static int menuHighlightColor;
    static int menuHighlightTransparency;
    static int menuHeaderFillSpriteId;
    static int menuBottomFillSpriteId;
    static int menuHeaderEdgeSpriteId;
    static int menuSideFillSpriteId;
    static int menuBottomEdgeSpriteId;
    static int missingLocModelCount;

    LoginManager();
    virtual ~LoginManager();

    static void clear();
    static void loopAuto();
    static void loop();
    static void continueDelayedLogin();
    static void startLogin(Ref<JagString> username, Ref<JagString> password, int authType);
    static void setupLoadingScreenRegion();
    static void processLogout();
    static void loadRegion(int plane, int zoneY, int zoneX, int localTileY, bool fromLogin, int localTileX);
    static void reconnect();
    static void readStaticLocs(bool underwater);
    static void rebuildMap();
    static bool areLocModelsReady(int offsetX, int offsetY, JArray<int8_t> data);
    static void readDynamicLocs(bool underwater);
    static void readDynamicRegionLocs(JArray<Ref<CollisionMap>> collisionMaps, int destLevel, JArray<int8_t> data, int srcLevel, int chunkRotation, int destBaseX, int destBaseY, bool underwater, int srcBaseX, int srcBaseY);
    static int rotateLocX(int srcY, int chunkRotation, int locRotation, int locLength, int locWidth, int srcX);
    static int rotateLocY(int locWidth, int chunkRotation, int locLength, int srcX, int locRotation, int srcY);
    static void decodeNpcFiles();
    static void readDynamicTerrain(bool underwater);
    static void processInterface();
    static int getActiveCursorId();
    static void readStaticTerrain(bool underwater);
    static void clearLoginScreenSprites();

    static void clinit();
};

} // namespace rt4

#endif
