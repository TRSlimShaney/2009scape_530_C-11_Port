#ifndef RT4_VARPDOMAIN_H
#define RT4_VARPDOMAIN_H

#include "jvm/jvm.h"

namespace rt4 {

class HashTable;
class JagString;

class VarpDomain : public jvm::JObject {
public:
    static JArray<int> updatedVarps;
    static JArray<int> varp;
    static JArray<int> activeVarps;
    static Ref<JagString> NULL_STRING;
    static JArray<int> BIT_MASKS;
    static int updatedVarpsWriterIndex;
    static Ref<HashTable> pendingVarpTimers;
    static int chatEffectsDisabled;
    static int mouseButtons;
    static int inserting;

    VarpDomain();
    virtual ~VarpDomain();

    static void set(int value, int id);
    static void reset();
    static void setVarp(int id, int value);
    static int getVarbit(int id);
    static void setVarbitClient(int id, int value);
    static void setVarbit(int value, int id);
    static void refreshMagicVarp(int id);
    static int poll(bool first);

    static void clinit();
};

} // namespace rt4

#endif
