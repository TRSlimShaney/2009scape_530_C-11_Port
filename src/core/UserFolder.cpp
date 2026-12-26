#include "core/UserFolder.h"

#include "cache/FileOnDisk.h"
#include "core/Files.h"
#include "jvm/jdk.h"

namespace rt4 {

std::string UserFolder::path;

void UserFolder::find() {
    if (jvm::getProperty("clientHomeOverride", path)) return;
    path = jvm::getPropertyOrEmpty("user.home") + jvm::getPropertyOrEmpty("file.separator");
#if defined(_WIN32)
    path += "2009scape\\";
#elif defined(__APPLE__)
    path += "Library/Application Support/2009scape/";
#else
    std::string dataHome;
    if (jvm::getEnv("XDG_DATA_HOME", dataHome)) path = dataHome + "/2009scape/";
    else path += ".local/share/2009scape/";
#endif
}

Ref<FileOnDisk> UserFolder::openCacheFile(int cacheId, const std::string& folder, const std::string& name, int64_t maxLength) {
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
                    return makeRef<FileOnDisk>(inside + name, FileOnDisk::READ_WRITE, maxLength);
                } catch (const jvm::IOException&) {
                    // perhaps in another place
                }
            }
        }
    }
    throw jvm::RuntimeException("No place for " + name);
}

Ref<FileOnDisk> UserFolder::openPreferences() {
    if (path.empty()) return nullptr;
    for (const std::string& place : {std::string("c:/rscache/"), std::string("/rscache/"), path, std::string("c:/windows/"), std::string("c:/winnt/"), std::string("c:/"), std::string("/tmp/"), std::string()}) {
        if (!place.empty() && !files::isFolder(place)) continue;
        try {
            return makeRef<FileOnDisk>(place + "jagex_runescape_preferences.dat", FileOnDisk::READ_WRITE, 10000);
        } catch (const jvm::IOException&) {
        }
    }
    return nullptr;
}

} // namespace rt4
