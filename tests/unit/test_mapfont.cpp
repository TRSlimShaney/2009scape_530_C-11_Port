// WorldMap's eight WorldMapFonts against tools/java-oracle/FontOracle.java. The line metrics and the
// character index must match exactly. The glyphs come from another rasteriser (GDI; Java's is
// FreeType), and the two round a few pixels and advances differently: most glyphs must match
// exactly, and the rest may differ by one in the advance and by a few pixels.
//   test_mapfont <golden>
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "jvm/QuickExit.h"
#include "platform/jext.h"
#include "rt4/WorldMapFont.h"

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;
using rt4::WorldMapFont;

namespace {

// 12 pixels: an accent moved sideways by one at size 30 is 10
const size_t MAX_PIXELS = 12, MIN_SAME_PERCENT = 80;
const jint SIZES[] = {11, 12, 14, 17, 19, 22, 26, 30};

std::vector<std::string> dump() {
    std::vector<std::string> out;
    WorldMapFont::clinit();
    std::string indexes = "indexes";
    for (jint i = 0; i < WorldMapFont::CHAR_INDEXES.length(); i++) indexes += " " + std::to_string(WorldMapFont::CHAR_INDEXES[i]);
    out.push_back(indexes);
    Ref<jext::java_awt_Canvas> canvas = jnew<jext::java_awt_Canvas>();
    for (jint size : SIZES) {
        Ref<jext::java_awt_FontMetrics> m = canvas->getFontMetrics(jnew<jext::java_awt_Font>("Helvetica", 1, size));
        Ref<WorldMapFont> f = jnew<WorldMapFont>(size, true, canvas);
        JArray<jbyte> d = f->data;
        out.push_back("font " + std::to_string(size) + " ascent=" + std::to_string(m->getMaxAscent()) + " descent=" + std::to_string(m->getMaxDescent())
                      + " height=" + std::to_string(m->getHeight()) + " grayscale=" + (f->grayscale ? "true" : "false") + " bytes=" + std::to_string(d.length()));
        for (jint i = 0; i < WorldMapFont::ALPHABET_SIZE; i++) {
            jint at = i * 9, w = d[at + 3], h = d[at + 4];
            jint src = d[at] * 16384 + d[at + 1] * 128 + d[at + 2];
            std::string line = "glyph " + std::to_string(size) + " " + std::to_string((jint)jvm::charAt(WorldMapFont::ALPHABET, i)) + " w=" + std::to_string(w)
                               + " h=" + std::to_string(h) + " x=" + std::to_string(d[at + 5]) + " y=" + std::to_string(d[at + 6]) + " advance="
                               + std::to_string(d[at + 7]) + " line=" + std::to_string(d[at + 8]) + " ";
            for (jint y = 0; y < h; y++) {
                if (y > 0) line += "/";
                for (jint x = 0; x < w; x++) {
                    char hex[3];
                    std::snprintf(hex, sizeof(hex), "%02x", d[src++] & 0xFF);
                    line += hex;
                }
            }
            out.push_back(line);
        }
    }
    return out;
}

struct Glyph {
    jint w = 0, h = 0, x = 0, y = 0, advance = 0, line = 0;
    std::string key;                             // size and character
    std::set<std::pair<jint, jint> > pixels;     // set pixels, from the pen on the baseline
};

bool parse(const std::string& s, Glyph& g) {
    int size, ch, w, h, x, y, advance, line, at = 0;
    if (std::sscanf(s.c_str(), "glyph %d %d w=%d h=%d x=%d y=%d advance=%d line=%d %n", &size, &ch, &w, &h, &x, &y, &advance, &line, &at) != 8) return false;
    g.key = std::to_string(size) + " " + std::to_string(ch);
    g.w = w; g.h = h; g.x = x; g.y = y; g.advance = advance; g.line = line;
    if (s.size() - at != (size_t)h * (w * 2 + 1) - 1) return false;
    for (jint row = 0; row < h; row++)
        for (jint col = 0; col < w; col++)
            if (s[at + (size_t)row * (w * 2 + 1) + col * 2] == 'f') g.pixels.insert(std::make_pair(x + col, row - y));
    return true;
}

int run(const char* golden) {
    std::ifstream in(golden, std::ios::binary);
    if (!in) {
        std::printf("cannot read %s\n", golden);
        return 1;
    }
    std::vector<std::string> got = dump();
    std::string want;
    size_t line = 0, glyphs = 0, same = 0, advances = 0, worst = 0, bad = 0;
    for (; std::getline(in, want); line++) {
        std::string have = line < got.size() ? got[line] : "(nothing)";
        bool ok = have == want;
        Glyph a, b;
        if (want.compare(0, 6, "glyph ") == 0) {
            glyphs++;
            if (ok) {
                same++;
            } else if (parse(want, a) && parse(have, b) && a.key == b.key && a.line == b.line) {
                std::vector<std::pair<jint, jint> > diff;
                std::set_symmetric_difference(a.pixels.begin(), a.pixels.end(), b.pixels.begin(), b.pixels.end(), std::back_inserter(diff));
                if (a.advance != b.advance) advances++;
                worst = std::max(worst, diff.size());
                ok = std::abs(a.advance - b.advance) <= 1 && diff.size() <= MAX_PIXELS;
            }
        } else if (want.compare(0, 5, "font ") == 0) {
            // the byte count is the glyphs' total size
            ok = have.substr(0, have.find(" bytes=")) == want.substr(0, want.find(" bytes="));
        }
        if (!ok && bad++ < 20) std::printf("line %u\n  java %s\n  port %s\n", (unsigned)line + 1, want.c_str(), have.c_str());
    }
    std::printf("%u of %u glyphs match exactly; %u advances differ by one; at most %u pixels differ in a glyph\n", (unsigned)same,
                (unsigned)glyphs, (unsigned)advances, (unsigned)worst);
    bool ok = bad == 0 && line == got.size() && glyphs > 0 && same * 100 >= glyphs * MIN_SAME_PERCENT;
    std::printf("%s: %u lines out of bounds\n", ok ? "PASS" : "FAILED", (unsigned)bad);
    return ok ? 0 : 1;
}

} // namespace

int main(int argc, char** argv) {
    int code = 1;
    try {
        if (argc > 1) code = run(argv[1]);
    } catch (const jvm::Throwable& t) {
        std::printf("FATAL: %s\n", t.what());
    }
    std::fflush(stdout);
    jvm::runBeforeQuickExit();
    std::_Exit(code);
}
