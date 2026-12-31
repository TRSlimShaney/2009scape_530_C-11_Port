#ifndef RT4_USERFOLDER_H
#define RT4_USERFOLDER_H

#include <cstdint>
#include <string>

#include "core/Object.h"
#include "core/Owned.h"

namespace rt4 {

class FileOnDisk;

// Where the client keeps its files. Those of the original client are used if they are there.
class UserFolder {
public:
    static std::string path;  // with a separator at its end; empty (in tests) for none

    static void find();
    // A file of the cache, in a folder of that name in the cache's, if it isn't empty. Made if there is none.
    static Owned<FileOnDisk> openCacheFile(int cacheId, const std::string& folder, const std::string& name, int64_t maxLength);
    static Owned<FileOnDisk> openPreferences(const std::string& name = "jagex_runescape_preferences.dat");  // null if it can't be
};

} // namespace rt4

#endif
