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
    static jvm::Ref<JagString> URL_PARAM_SETTINGS;
    static jvm::Ref<JagString> HTTP_PROTOCOL;
    static jvm::Ref<JagString> URL_PARAM_LANGUAGE;
    static jvm::Ref<JagString> EMPTY_STRING;
    static jvm::Ref<JagString> URL_PARAM_AFFILIATE;
    static jvm::Ref<JagString> URL_PARAM_JAVA_FLAG;
    static jvm::Ref<JagString> TRUE_STRING;
    static jvm::Ref<JagString> FALSE_STRING;
    static jvm::Ref<JagString> URL_PARAM_JAVASCRIPT;
    static jvm::Ref<JagString> URL_PARAM_ADVERT;
    static jvm::Ref<JagString> PORT_SEPARATOR;
    static jvm::Ref<JagString> NO_ACTIVITY;
    static int step;
    static int64_t openTime;
    static int64_t closeTime;
    static bool loaded;
    static int bufferLen;
    static jvm::JArray<int8_t> buffer;
    static int bufferOff;
    static jvm::JArray<jvm::Ref<World> > sorted;
    static int size;
    static int checksum;
    static jvm::JArray<jvm::Ref<WorldInfo> > countries;
    static int minId;
    static int maxId;
    static jvm::JArray<jvm::Ref<World> > worlds;
    static int errors;
    static int worldPos;

    WorldList();
    virtual ~WorldList();

    static int fetch();
    static int close(int errorCode);
    static void decodeWorlds(jvm::Ref<Buffer> buffer);
    static bool decode(jvm::JArray<int8_t> data);
    static void decodePlayers(jvm::Ref<Buffer> buf);
    static jvm::Ref<World> getNextWorld();
    static void sortWorldList(int primaryField, bool primaryReverse, int secondaryField, bool secondaryReverse);
    static void quicksort(int primaryField, int secondaryField, int high, bool secondaryReverse, int low, bool primaryReverse);
    static jvm::Ref<World> getFirstWorld();
    static bool hopWorld(int worldId);
    static int compareWorlds(jvm::Ref<World> a, jvm::Ref<World> b, int primaryField, int secondaryField, bool secondaryReverse, bool primaryReverse);
    static int compareWorldField(jvm::Ref<World> a, int field, jvm::Ref<World> b, bool reverse);

    static void clinit();
};

} // namespace rt4

#endif
