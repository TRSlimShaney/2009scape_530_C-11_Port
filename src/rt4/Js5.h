#ifndef RT4_JS5_H
#define RT4_JS5_H

#include "jvm/jvm.h"

namespace rt4 {

class JagString;
class Js5Index;
class Js5ResourceProvider;

class Js5 : public jvm::JObject {
public:
    static constexpr bool RAISE_EXCEPTIONS = false;
    JArray<JArray<Ref<jvm::JObject>>> unpacked;
    JArray<Ref<jvm::JObject>> packed;
    Ref<Js5Index> index;
    Ref<Js5ResourceProvider> provider;
    bool discardPacked{};
    bool discardUnpacked_{};

    Js5(Ref<Js5ResourceProvider> provider, bool discardPacked, bool discardUnpacked);
    virtual ~Js5();

    bool fetchAll();
    int getPercentageComplete(int group);
    void discardNames(bool groups);
    int getPercentageComplete(Ref<JagString> group);
    bool isGroupReady(int group);
    int getChecksum();
    int getGroupId(Ref<JagString> group);
    int capacity();
    bool isIndexReady();
    JArray<int8_t> fetchFile(Ref<JagString> file, Ref<JagString> group);
    void prefetchGroup(Ref<JagString> group);
    bool isFileReady(Ref<JagString> file, Ref<JagString> group);
    JArray<int8_t> fetchFile(int group, JArray<int> key, int file);
    bool isGroupReady(Ref<JagString> group);
    void discardUnpacked(int group);
    bool isFileReady(int file, int group);
    bool isGroupValid(int group);
    void prefetchGroup(int group);
    bool unpackGroup(int group, JArray<int> key);
    JArray<int8_t> fetchFile(int group, int file);
    void fetchGroup(int group);
    bool isGroupNameValid(Ref<JagString> group);
    int getPercentageComplete();
    void discardUnpacked();
    JArray<int8_t> fetchFile(int id);
    bool isFileValid(int group, int file);
    JArray<int8_t> fetchFileNoDiscard(int file, int group);
    JArray<int> getFileIds(int group);
    int getGroupCapacity(int group);
    bool isFileReady(int id);
};

} // namespace rt4

#endif
