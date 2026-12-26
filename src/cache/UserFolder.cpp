#include "cache/UserFolder.h"

#include <cstdlib>

#include "core/Options.h"
#include "core/Errors.h"
#include "cache/FileOnDisk.h"
#include "core/Files.h"

namespace rt4 {

std::string UserFolder::path;

void UserFolder::find() {
    if (options::get("clientHomeOverride", path)) return;
    const auto fromSystem = [](const char* name, const std::string& otherwise) {
        const char* const value = std::getenv(name);
        return value != nullptr ? std::string(value) : otherwise;
    };
    const std::string home = fromSystem("HOME", ".");
#if defined(_WIN32)
    path = fromSystem("USERPROFILE", home) + "\\2009scape\\";
#elif defined(__APPLE__)
    path = home + "/Library/Application Support/2009scape/";
#else
    path = fromSystem("XDG_DATA_HOME", home + "/.local/share") + "/2009scape/";
#endif
}

Owned<FileOnDisk> UserFolder::openCacheFile(int cacheId, const std::string& folder, const std::string& name, int64_t maxLength) {
    const std::string places[] = {path, "c:/rscache/", "/rscache/", "c:/windows/", "c:/winnt/", "c:/", "/tmp/", ""};
    const std::string id = std::to_string(cacheId);
    const std::string caches[] = {"cache", ".runite_rs", ".530file_store_" + id, ".jagex_cache_" + id, ".file_store_" + id};
    for (bool isMade : {false, true}) {  // the second time
        for (const std::string& cache : caches) {
            for (const std::string& place : places) {
                const std::string inside = place + cache + "/" + (folder.empty() ? "" : folder + "/");
                if (!isMade && files::length(inside + name) < 0) continue;
                if (isMade && !place.empty() && !files::isFolder(place)) continue;
                files::makeFolder(place + cache);
                files::makeFolder(inside);
                try {
                    return makeOwned<FileOnDisk>(inside + name, FileOnDisk::READ_WRITE, maxLength);
                } catch (const IoError&) {
                    // perhaps in another place
                }
            }
        }
    }
    throw Error("No place for " + name);
}

Owned<FileOnDisk> UserFolder::openPreferences() {
    if (path.empty()) return nullptr;
    for (const std::string& place : {std::string("c:/rscache/"), std::string("/rscache/"), path, std::string("c:/windows/"), std::string("c:/winnt/"), std::string("c:/"), std::string("/tmp/"), std::string()}) {
        if (!place.empty() && !files::isFolder(place)) continue;
        try {
            return makeOwned<FileOnDisk>(place + "jagex_runescape_preferences.dat", FileOnDisk::READ_WRITE, 10000);
        } catch (const IoError&) {
        }
    }
    return nullptr;
}

} // namespace rt4
