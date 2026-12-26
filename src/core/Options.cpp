#include "core/Options.h"

#include <map>
#include <mutex>

namespace rt4 {

namespace {

std::mutex s_lock;

std::map<std::string, std::string>& all() {
    static std::map<std::string, std::string> all;
    return all;
}

} // namespace

void options::set(const std::string& name, const std::string& value) {
    std::lock_guard<std::mutex> lock(s_lock);
    all()[name] = value;
}

bool options::get(const std::string& name, std::string& value) {
    std::lock_guard<std::mutex> lock(s_lock);
    const auto found = all().find(name);
    if (found == all().end()) return false;
    value = found->second;
    return true;
}

std::string options::get(const std::string& name) {
    std::string value;
    get(name, value);
    return value;
}

} // namespace rt4
