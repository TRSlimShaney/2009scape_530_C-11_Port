// See PadSettings.h.
#include "rt4/PadSettings.h"

#include <cstdlib>
#include <map>
#include "rt4/PortFile.h"

namespace rt4 {

namespace {

PadSettings::Values s_now;
const char* const FILE_NAME = "gamepad.txt";

} // namespace

PadSettings::Values& PadSettings::now() { return s_now; }

void PadSettings::load() { s_now = parse(PortFile::read(FILE_NAME)); }

void PadSettings::save() { PortFile::write(FILE_NAME, format(s_now)); }

std::string PadSettings::format(const Values& v) {
    std::string s;
    s += std::string("leftStick=") + (v.sky ? "sky" : "direct") + "\n";
    s += std::string("actionQueue=") + (v.queue ? "on" : "off") + "\n";
    return s;
}

PadSettings::Values PadSettings::parse(const std::string& text) {
    std::map<std::string, std::string> found;
    for (size_t at = 0; at < text.size();) {
        size_t end = text.find('\n', at);
        if (end == std::string::npos) end = text.size();
        std::string line = text.substr(at, end - at);
        at = end + 1;
        while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) line.pop_back();
        const size_t equals = line.find('=');
        if (equals != std::string::npos) found[line.substr(0, equals)] = line.substr(equals + 1);
    }
    Values v;
    v.sky = found["leftStick"] == "sky";
    v.queue = found["actionQueue"] != "off";
    return v;
}

} // namespace rt4
