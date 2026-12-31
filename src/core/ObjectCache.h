// A bounded cache of things loaded or built from the game's files: decoded types, models, sprites.
// The least recently used entry makes room for a new one when it is full. Once an entry has gone
// unused for a number of clean() calls it counts as old, and removeOld() (called when the client
// wants memory back) drops the old ones.
#ifndef RT4_CORE_OBJECTCACHE_H
#define RT4_CORE_OBJECTCACHE_H

#include <cstddef>
#include <cstdint>
#include <list>
#include <unordered_map>

namespace rt4 {

// Value is a reference type: a missing entry is a null one.
template <typename Value>
class ObjectCache {
public:
    explicit ObjectCache(int capacity) : capacity_((size_t)capacity) {}
    ObjectCache(const ObjectCache&) = delete;
    ObjectCache& operator=(const ObjectCache&) = delete;

    // The value put in for the key, which is now the most recently used, or null.
    Value get(int64_t key) {
        // Often it is the same as the last time, which needs no search (not in the original).
        if (!entries_.empty() && entries_.back().key == key && entries_.back().value) {
            Entry& last = entries_.back();
            last.age = 0;
            last.old = false;
            last.used = true;
            return last.value;
        }
        const typename Index::iterator found = index_.find(key);
        if (found == index_.end()) return Value();
        const typename Entries::iterator entry = found->second;
        if (!entry->value) {
            index_.erase(found);
            entries_.erase(entry);
            return Value();
        }
        entry->age = 0;
        entry->old = false;
        entry->used = true;
        entries_.splice(entries_.end(), entries_, entry);
        return entry->value;
    }

    void put(const Value& value, int64_t key) {
        remove(key);
        if (entries_.size() == capacity_) {
            index_.erase(entries_.front().key);
            entries_.pop_front();
        }
        index_[key] = entries_.insert(entries_.end(), Entry(key, value));
    }

    void remove(int64_t key) {
        const typename Index::iterator found = index_.find(key);
        if (found == index_.end()) return;
        entries_.erase(found->second);
        index_.erase(found);
    }

    // Counts one more round without use for every entry; those past maxAge rounds are now old.
    void clean(int maxAge) {
        for (Entry& entry : entries_) {
            if (!entry.old && ++entry.age > maxAge) entry.old = true;
        }
    }

    void removeOld() {
        for (typename Entries::iterator it = entries_.begin(); it != entries_.end();) {
            if (it->old) {
                index_.erase(it->key);
                it = entries_.erase(it);
            } else {
                ++it;
            }
        }
    }

    // Drops what nobody has got since the last time.
    void removeUnused() {
        for (typename Entries::iterator it = entries_.begin(); it != entries_.end();) {
            if (it->used) {
                it->used = false;
                ++it;
            } else {
                index_.erase(it->key);
                it = entries_.erase(it);
            }
        }
    }

    void clear() {
        index_.clear();
        entries_.clear();
    }

    template <typename Do>
    void forEach(const Do& action) {
        for (Entry& entry : entries_) action(entry.value);
    }

    // The entries that aren't old.
    int size() const {
        int count = 0;
        for (const Entry& entry : entries_) count += !entry.old;
        return count;
    }

private:
    struct Entry {
        Entry(int64_t key, const Value& value) : key(key), value(value), age(0), old(false), used(true) {}
        int64_t key;
        Value value;
        int age;
        bool old;
        bool used;
    };
    typedef std::list<Entry> Entries;  // least recently used first
    typedef std::unordered_map<int64_t, typename Entries::iterator> Index;

    size_t capacity_;
    Entries entries_;
    Index index_;
};

} // namespace rt4

#endif
