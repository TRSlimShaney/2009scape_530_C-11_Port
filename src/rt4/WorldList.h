#ifndef RT4_WORLDLIST_H
#define RT4_WORLDLIST_H

#include "jvm/jvm.h"

namespace rt4 {

class Buffer;
class JagString;
class World;
class WorldInfo;

class WorldList : public jvm::JObject {
public:
    static Ref<JagString> URL_PARAM_SETTINGS;
    static Ref<JagString> HTTP_PROTOCOL;
    static Ref<JagString> URL_PARAM_LANGUAGE;
    static Ref<JagString> EMPTY_STRING;
    static Ref<JagString> URL_PARAM_AFFILIATE;
    static Ref<JagString> URL_PARAM_JAVA_FLAG;
    static Ref<JagString> TRUE_STRING;
    static Ref<JagString> FALSE_STRING;
    static Ref<JagString> URL_PARAM_JAVASCRIPT;
    static Ref<JagString> URL_PARAM_ADVERT;
    static Ref<JagString> PORT_SEPARATOR;
    static Ref<JagString> NO_ACTIVITY;
    static int step;
    static int64_t openTime;
    static int64_t closeTime;
    static bool loaded;
    static int bufferLen;
    static JArray<int8_t> buffer;
    static int bufferOff;
    static JArray<Ref<World>> sorted;
    static int size;
    static int checksum;
    static JArray<Ref<WorldInfo>> countries;
    static int minId;
    static int maxId;
    static JArray<Ref<World>> worlds;
    static int errors;
    static int worldPos;

    WorldList();
    virtual ~WorldList();

    static int fetch();
    static int close(int errorCode);
    static void decodeWorlds(Ref<Buffer> buffer);
    static bool decode(JArray<int8_t> data);
    static void decodePlayers(Ref<Buffer> buf);
    static Ref<World> getNextWorld();
    static void sortWorldList(int primaryField, bool primaryReverse, int secondaryField, bool secondaryReverse);
    static void quicksort(int primaryField, int secondaryField, int high, bool secondaryReverse, int low, bool primaryReverse);
    static Ref<World> getFirstWorld();
    static bool hopWorld(int worldId);
    static int compareWorlds(Ref<World> a, Ref<World> b, int primaryField, int secondaryField, bool secondaryReverse, bool primaryReverse);
    static int compareWorldField(Ref<World> a, int field, Ref<World> b, bool reverse);

    static void clinit();
};

} // namespace rt4

#endif
