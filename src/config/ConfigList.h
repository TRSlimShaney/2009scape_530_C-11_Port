// Loads the entries of one kind of configuration by number and keeps the ones used last. A list derives
// from ConfigList<itself, its type>, says where its entries are, and adds what is special about them:
//   GROUP          every entry is a file of this group of the archive, or
//   FILE_BITS      the low bits of the number are the file, the rest the group
//   CACHE_SIZE     how many entries to keep
//   prepare        for what an entry has to know before it is read
//   fetch, create  replace these when that isn't enough
// Its .cpp file includes ConfigList.inl and instantiates the template.
#ifndef RT4_CONFIG_CONFIGLIST_H
#define RT4_CONFIG_CONFIGLIST_H

#include <cstdint>

#include "core/Array.h"
#include "core/ObjectCache.h"

namespace rt4 {

class Js5;

template <typename List, typename Type>
class ConfigList {
public:
    // The entry with that number: one with the default values if the archive doesn't have it.
    Ref<Type> get(int id);

    void clear();
    void clean();
    void removeOld();

protected:
    static constexpr int GROUP = 0;
    static constexpr int FILE_BITS = 0;
    static constexpr int CACHE_SIZE = 64;
    static constexpr int MAX_AGE = 5;

    Array<int8_t> fetch(int id);
    void prepare(Type&) {}
    Ref<Type> create(int id);

    Borrowed<Js5> archive;

private:
    ObjectCache<Ref<Type>> types{List::CACHE_SIZE};
    List& self() { return static_cast<List&>(*this); }
};

} // namespace rt4

#endif
