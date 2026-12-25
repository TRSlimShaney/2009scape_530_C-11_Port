// rt4/GlobalJsonConfig.java -> C++11. Hand-ported.
#include "rt4/GlobalJsonConfig.h"

#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <string>
#include "rt4/GlobalConfig.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- GlobalJsonConfig ------------------------------------------------------

jvm::Ref<GlobalJsonConfig> GlobalJsonConfig::instance;

GlobalJsonConfig::GlobalJsonConfig() {
    this->mouseWheelZoom = GlobalConfig::MOUSEWHEEL_ZOOM;  // field initializer
}

GlobalJsonConfig::~GlobalJsonConfig() {
}

namespace {

// Just enough JSON for Gson.fromJson(reader, GlobalJsonConfig.class): an object whose members are
// strings, numbers, booleans or null. Unknown members (and nested values) are skipped, as Gson does.
class JsonReader {
public:
    explicit JsonReader(const std::string& s) : s_(s), i_(0) {}

    void parseObject(GlobalJsonConfig& c) {
        ws();
        expect('{');
        ws();
        if (peek() == '}') { ++i_; return; }
        for (;;) {
            ws();
            std::string key = str();
            ws();
            expect(':');
            ws();
            member(c, key);
            ws();
            if (peek() == ',') { ++i_; continue; }
            expect('}');
            return;
        }
    }

private:
    void member(GlobalJsonConfig& c, const std::string& key) {
        char ch = peek();
        if (ch == '"') {
            std::string v = str();
            if (key == "ip_management") c.ip_management = v;
            else if (key == "ip_address") c.ip_address = v;
            else if (key == "pluginsFolder") c.pluginsFolder = v;
            else if (key == "smaa") c.smaa = v;
            else if (key == "world" || key == "server_port" || key == "wl_port" || key == "js5_port") setInt(c, key, number(v));
            else if (key == "mouseWheelZoom") c.mouseWheelZoom = v == "true";
        } else if (ch == 't' || ch == 'f') {
            bool v = word() == "true";
            if (key == "mouseWheelZoom") c.mouseWheelZoom = v;
        } else if (ch == 'n') {
            word();
            if (key == "ip_management") c.ip_management = jvm::String();
            else if (key == "ip_address") c.ip_address = jvm::String();
        } else if (ch == '-' || (ch >= '0' && ch <= '9')) {
            size_t b = i_;
            while (i_ < s_.size() && (std::isdigit((unsigned char)s_[i_]) || s_[i_] == '-' || s_[i_] == '+' || s_[i_] == '.' || s_[i_] == 'e' || s_[i_] == 'E')) ++i_;
            setInt(c, key, number(s_.substr(b, i_ - b)));
        } else {
            skipValue();
        }
    }

    static jint number(const std::string& v) {
        double d = std::strtod(v.c_str(), nullptr);
        if ((double)(jint)d != d) throw jvm::NumberFormatException("Expected an int but was " + v);
        return (jint)d;
    }

    static void setInt(GlobalJsonConfig& c, const std::string& key, jint v) {
        if (key == "world") c.world = v;
        else if (key == "server_port") c.server_port = v;
        else if (key == "wl_port") c.wl_port = v;
        else if (key == "js5_port") c.js5_port = v;
    }

    void skipValue() {
        char ch = peek();
        if (ch == '"') { str(); return; }
        if (ch == '{' || ch == '[') {
            char open = ch, close = ch == '{' ? '}' : ']';
            int depth = 0;
            do {
                if (peek() == '"') { str(); continue; }
                if (s_[i_] == open) ++depth;
                else if (s_[i_] == close) --depth;
                ++i_;
            } while (depth > 0 && i_ < s_.size());
            return;
        }
        word();
    }

    std::string word() {
        size_t b = i_;
        while (i_ < s_.size() && std::isalnum((unsigned char)s_[i_])) ++i_;
        return s_.substr(b, i_ - b);
    }

    std::string str() {
        expect('"');
        std::string out;
        while (i_ < s_.size() && s_[i_] != '"') {
            char ch = s_[i_++];
            if (ch == '\\' && i_ < s_.size()) {
                char e = s_[i_++];
                switch (e) {
                    case 'n': out += '\n'; break;
                    case 't': out += '\t'; break;
                    case 'r': out += '\r'; break;
                    case 'b': out += '\b'; break;
                    case 'f': out += '\f'; break;
                    case 'u': {
                        unsigned cp = (unsigned)std::strtoul(s_.substr(i_, 4).c_str(), nullptr, 16);
                        i_ += 4;
                        if (cp < 0x80) out += (char)cp;
                        else if (cp < 0x800) { out += (char)(0xC0 | (cp >> 6)); out += (char)(0x80 | (cp & 0x3F)); }
                        else { out += (char)(0xE0 | (cp >> 12)); out += (char)(0x80 | ((cp >> 6) & 0x3F)); out += (char)(0x80 | (cp & 0x3F)); }
                        break;
                    }
                    default: out += e; break;
                }
            } else {
                out += ch;
            }
        }
        expect('"');
        return out;
    }

    void ws() { while (i_ < s_.size() && std::isspace((unsigned char)s_[i_])) ++i_; }
    char peek() const { return i_ < s_.size() ? s_[i_] : '\0'; }
    void expect(char c) {
        if (peek() != c) throw jvm::IOException(std::string("JSON: expected '") + c + "' at offset " + std::to_string(i_));
        ++i_;
    }

    const std::string& s_;
    size_t i_;
};

} // namespace

void GlobalJsonConfig::load(jvm::String path) {
    try {
        std::FILE* f = std::fopen(path.c_str(), "rb");
        if (!f) throw jvm::IOException("FileNotFoundException: " + path);
        std::string text;
        char buf[4096];
        size_t n;
        while ((n = std::fread(buf, 1, sizeof(buf), f)) > 0) text.append(buf, n);
        std::fclose(f);
        Ref<GlobalJsonConfig> config = jnew<GlobalJsonConfig>();
        JsonReader(text).parseObject(*config);
        instance = config;
    } catch (const jvm::Exception& ex) {
        jvm::eprintln("No config.json file, using defaults");
    }
}

} // namespace rt4
