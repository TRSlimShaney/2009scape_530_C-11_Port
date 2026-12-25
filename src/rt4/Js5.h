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
    jvm::JArray<jvm::JArray<jvm::Ref<jvm::JObject> > > unpacked;
    jvm::JArray<jvm::Ref<jvm::JObject> > packed;
    jvm::Ref<Js5Index> index;
    jvm::Ref<Js5ResourceProvider> provider;
    bool discardPacked{};
    bool discardUnpacked_{};

    Js5(jvm::Ref<Js5ResourceProvider> provider, bool discardPacked, bool discardUnpacked);
    virtual ~Js5();

    bool fetchAll();
    int getPercentageComplete(int group);
    void discardNames(bool groups);
    int getPercentageComplete(jvm::Ref<JagString> group);
    bool isGroupReady(int group);
    int getChecksum();
    int getGroupId(jvm::Ref<JagString> group);
    int capacity();
    bool isIndexReady();
    jvm::JArray<int8_t> fetchFile(jvm::Ref<JagString> file, jvm::Ref<JagString> group);
    void prefetchGroup(jvm::Ref<JagString> group);
    bool isFileReady(jvm::Ref<JagString> file, jvm::Ref<JagString> group);
    jvm::JArray<int8_t> fetchFile(int group, jvm::JArray<int> key, int file);
    bool isGroupReady(jvm::Ref<JagString> group);
    void discardUnpacked(int group);
    bool isFileReady(int file, int group);
    bool isGroupValid(int group);
    void prefetchGroup(int group);
    bool unpackGroup(int group, jvm::JArray<int> key);
    jvm::JArray<int8_t> fetchFile(int group, int file);
    void fetchGroup(int group);
    bool isGroupNameValid(jvm::Ref<JagString> group);
    int getPercentageComplete();
    void discardUnpacked();
    jvm::JArray<int8_t> fetchFile(int id);
    bool isFileValid(int group, int file);
    jvm::JArray<int8_t> fetchFileNoDiscard(int file, int group);
    jvm::JArray<int> getFileIds(int group);
    int getGroupCapacity(int group);
    bool isFileReady(int id);
};

} // namespace rt4

#endif
