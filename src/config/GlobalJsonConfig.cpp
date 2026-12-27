#include "config/GlobalJsonConfig.h"

#include "client/Client.h"

#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <map>

#include "core/Errors.h"

namespace rt4 {


namespace {

typedef std::map<std::string, std::string> Members;

// Just enough JSON for one object: its texts, and its numbers and words as they are written. Members that are
// null, objects or lists are left out.
class JsonReader {
public:
    explicit JsonReader(const std::string& text) : text_(text) {}

    Members readObject() {
        Members members;
        expect('{');
        if (next() == '}') return members;
        for (;;) {
            const std::string name = readText();
            expect(':');
            readValue(members, name);
            if (next() != ',') break;
            at_++;
        }
        expect('}');
        return members;
    }

private:
    char peek() const { return at_ < text_.size() ? text_[at_] : '\0'; }
    char next() {
        while (at_ < text_.size() && std::isspace((unsigned char)text_[at_])) at_++;
        return peek();
    }
    void expect(char wanted) {
        if (next() != wanted) throw IoError(std::string("expected '") + wanted + "' at " + std::to_string(at_));
        at_++;
    }

    void readValue(Members& members, const std::string& name) {
        const char first = next();
        if (first == '"') {
            members[name] = readText();
        } else if (first == '{' || first == '[') {
            skipNested();
        } else {
            const std::string word = readWord();
            if (word != "null") members[name] = word;
        }
    }

    std::string readWord() {
        const size_t from = at_;
        while (std::isalnum((unsigned char)peek()) || peek() == '-' || peek() == '+' || peek() == '.') at_++;
        return text_.substr(from, at_ - from);
    }

    void skipNested() {
        int depth = 0;
        do {
            const char c = next();
            if (c == '\0') return;
            if (c == '"') {
                readText();
                continue;
            }
            if (c == '{' || c == '[') depth++;
            if (c == '}' || c == ']') depth--;
            at_++;
        } while (depth > 0);
    }

    std::string readText() {
        expect('"');
        std::string text;
        while (at_ < text_.size() && peek() != '"') {
            const char c = text_[at_++];
            if (c == '\\') addEscaped(text);
            else text += c;
        }
        expect('"');
        return text;
    }

    void addEscaped(std::string& text) {
        const char c = peek();
        at_++;
        switch (c) {
            case 'n': text += '\n'; break;
            case 't': text += '\t'; break;
            case 'r': text += '\r'; break;
            case 'b': text += '\b'; break;
            case 'f': text += '\f'; break;
            case 'u': {
                const std::string digits = at_ < text_.size() ? text_.substr(at_, 4) : std::string();
                at_ += digits.size();
                addUtf8(text, (unsigned)std::strtoul(digits.c_str(), nullptr, 16));
                break;
            }
            default: text += c; break;
        }
    }

    static void addUtf8(std::string& text, unsigned code) {
        if (code < 0x80) {
            text += (char)code;
        } else if (code < 0x800) {
            text += (char)(0xC0 | code >> 6);
            text += (char)(0x80 | (code & 0x3F));
        } else {
            text += (char)(0xE0 | code >> 12);
            text += (char)(0x80 | (code >> 6 & 0x3F));
            text += (char)(0x80 | (code & 0x3F));
        }
    }

    const std::string& text_;
    size_t at_ = 0;
};

std::string textOf(const Members& members, const char* name) {
    const auto found = members.find(name);
    return found == members.end() ? std::string() : found->second;
}

int numberOf(const Members& members, const char* name) {
    const auto found = members.find(name);
    if (found == members.end()) return 0;
    const double number = std::strtod(found->second.c_str(), nullptr);
    if (!(number >= -2147483648.0 && number <= 2147483647.0) || number != (int)number) throw NumberError(std::string(name) + " isn't a whole number");
    return (int)number;
}

} // namespace

void GlobalJsonConfig::load(Client& client, const std::string& path) {
    std::ifstream file(path.c_str(), std::ios::binary);
    if (!file) {
        std::fprintf(stderr, "No config.json file, using defaults\n");
        return;
    }
    const std::string text((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    try {
        const Members members = JsonReader(text).readObject();
        Owned<GlobalJsonConfig> config = makeOwned<GlobalJsonConfig>();
        config->ip_management = textOf(members, "ip_management");
        config->ip_address = textOf(members, "ip_address");
        config->world = numberOf(members, "world");
        config->server_port = numberOf(members, "server_port");
        config->wl_port = numberOf(members, "wl_port");
        config->smaa = textOf(members, "smaa");
        client.jsonConfig = std::move(config);
    } catch (const Error& error) {
        std::fprintf(stderr, "config.json is wrong, using defaults: %s\n", error.what());
    }
}

} // namespace rt4
