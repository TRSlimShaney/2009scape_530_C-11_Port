#ifndef RT4_JS5_H
#define RT4_JS5_H

#include <cstdint>

#include "core/Array.h"
#include "core/Text.h"

namespace rt4 {

class Js5Index;
class Js5ResourceProvider;

class Js5 : public Object {
public:
    static constexpr bool RAISE_EXCEPTIONS = false;
    Array<Array<Array<int8_t>>> unpacked;
    Array<Array<int8_t>> packed;
    Ref<Js5Index> index;
    Ref<Js5ResourceProvider> provider;
    bool discardPacked{};
    bool discardUnpacked_{};

    Js5(Ref<Js5ResourceProvider> provider, bool discardPacked, bool discardUnpacked);
    virtual ~Js5();

    bool fetchAll();
    int getPercentageComplete(int group);
    void discardNames(bool groups);
    int getPercentageComplete(Text group);
    bool isGroupReady(int group);
    int getChecksum();
    int getGroupId(Text group);
    int capacity();
    bool isIndexReady();
    Array<int8_t> fetchFile(Text file, Text group);
    void prefetchGroup(Text group);
    bool isFileReady(Text file, Text group);
    Array<int8_t> fetchFile(int group, Array<int> key, int file);
    bool isGroupReady(Text group);
    void discardUnpacked(int group);
    bool isFileReady(int file, int group);
    bool isGroupValid(int group);
    void prefetchGroup(int group);
    bool unpackGroup(int group, Array<int> key);
    Array<int8_t> fetchFile(int group, int file);
    void fetchGroup(int group);
    bool isGroupNameValid(Text group);
    int getPercentageComplete();
    void discardUnpacked();
    Array<int8_t> fetchFile(int id);
    bool isFileValid(int group, int file);
    Array<int8_t> fetchFileNoDiscard(int file, int group);
    Array<int> getFileIds(int group);
    int getGroupCapacity(int group);
    bool isFileReady(int id);
};

} // namespace rt4

#endif
