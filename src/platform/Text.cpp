#include "platform/Text.h"

#include <cmath>
#include <cstdio>
#include <map>
#include <mutex>

#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_STATIC
#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wunused-function"
#endif
#include "stb_truetype.h"
#if defined(__clang__)
#pragma clang diagnostic pop
#endif

namespace platform {

namespace {

struct Face {
    std::vector<unsigned char> data;
    stbtt_fontinfo info;
    bool ok = false;
};

std::mutex g_lock;
std::map<int, Face*> g_faces;  // by style (bold/italic bits)

bool readFile(const char* path, std::vector<unsigned char>& out) {
    std::FILE* f = std::fopen(path, "rb");
    if (!f) return false;
    unsigned char buf[65536];
    size_t n;
    out.clear();
    while ((n = std::fread(buf, 1, sizeof(buf), f)) > 0) out.insert(out.end(), buf, buf + n);
    std::fclose(f);
    return !out.empty();
}

// Java maps the logical/sans fonts the client asks for (Helvetica, SansSerif) to Arial on Windows
// and to a metric-compatible sans face elsewhere.
Face* face(int style) {
    style &= 3;
    std::map<int, Face*>::iterator it = g_faces.find(style);
    if (it != g_faces.end()) return it->second;
    Face* f = new Face();
    static const char* const candidates[4][6] = {
        {"C:/Windows/Fonts/arial.ttf", "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf",
         "/usr/share/fonts/liberation-sans/LiberationSans-Regular.ttf", "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
         "/Library/Fonts/Arial.ttf", "/System/Library/Fonts/Supplemental/Arial.ttf"},
        {"C:/Windows/Fonts/arialbd.ttf", "/usr/share/fonts/truetype/liberation/LiberationSans-Bold.ttf",
         "/usr/share/fonts/liberation-sans/LiberationSans-Bold.ttf", "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf",
         "/Library/Fonts/Arial Bold.ttf", "/System/Library/Fonts/Supplemental/Arial Bold.ttf"},
        {"C:/Windows/Fonts/ariali.ttf", "/usr/share/fonts/truetype/liberation/LiberationSans-Italic.ttf",
         "/usr/share/fonts/liberation-sans/LiberationSans-Italic.ttf", "/usr/share/fonts/truetype/dejavu/DejaVuSans-Oblique.ttf",
         "/Library/Fonts/Arial Italic.ttf", "/System/Library/Fonts/Supplemental/Arial Italic.ttf"},
        {"C:/Windows/Fonts/arialbi.ttf", "/usr/share/fonts/truetype/liberation/LiberationSans-BoldItalic.ttf",
         "/usr/share/fonts/liberation-sans/LiberationSans-BoldItalic.ttf", "/usr/share/fonts/truetype/dejavu/DejaVuSans-BoldOblique.ttf",
         "/Library/Fonts/Arial Bold Italic.ttf", "/System/Library/Fonts/Supplemental/Arial Bold Italic.ttf"},
    };
    for (int i = 0; i < 6 && !f->ok; ++i) {
        if (readFile(candidates[style][i], f->data) && stbtt_InitFont(&f->info, f->data.data(), stbtt_GetFontOffsetForIndex(f->data.data(), 0)))
            f->ok = true;
    }
    if (!f->ok && style != 0) {
        Face* plain = face(0);
        if (plain->ok) { f->data = plain->data; f->ok = stbtt_InitFont(&f->info, f->data.data(), 0) != 0; }
    }
    g_faces[style] = f;
    return f;
}

std::vector<uint32_t> decodeUtf8(const std::string& s) {
    std::vector<uint32_t> out;
    for (size_t i = 0; i < s.size();) {
        unsigned char c = (unsigned char)s[i];
        uint32_t cp;
        int n;
        if (c < 0x80) { cp = c; n = 1; }
        else if ((c & 0xE0) == 0xC0) { cp = c & 0x1F; n = 2; }
        else if ((c & 0xF0) == 0xE0) { cp = c & 0x0F; n = 3; }
        else { cp = c & 0x07; n = 4; }
        for (int k = 1; k < n && i + k < s.size(); ++k) cp = (cp << 6) | ((unsigned char)s[i + k] & 0x3F);
        out.push_back(cp);
        i += n;
    }
    return out;
}

float scaleOf(Face* f, int size) { return stbtt_ScaleForMappingEmToPixels(&f->info, (float)size); }

// AWT without fractional metrics: each glyph advance is rounded to whole pixels.
int advance(Face* f, float scale, uint32_t cp) {
    int adv, lsb;
    stbtt_GetCodepointHMetrics(&f->info, (int)cp, &adv, &lsb);
    return (int)std::floor(adv * scale + 0.5f);
}

} // namespace

int textWidth(const std::string& name, int style, int size, const std::string& s) {
    std::lock_guard<std::mutex> l(g_lock);
    Face* f = face(style);
    if (!f->ok) return 0;
    float sc = scaleOf(f, size);
    int w = 0;
    std::vector<uint32_t> cps = decodeUtf8(s);
    for (size_t i = 0; i < cps.size(); ++i) w += advance(f, sc, cps[i]);
    return w;
}

int textAscent(const std::string& name, int style, int size) {
    std::lock_guard<std::mutex> l(g_lock);
    Face* f = face(style);
    if (!f->ok) return 0;
    int a, d, g;
    stbtt_GetFontVMetrics(&f->info, &a, &d, &g);
    return (int)std::ceil(a * scaleOf(f, size));
}

int textDescent(const std::string& name, int style, int size) {
    std::lock_guard<std::mutex> l(g_lock);
    Face* f = face(style);
    if (!f->ok) return 0;
    int a, d, g;
    stbtt_GetFontVMetrics(&f->info, &a, &d, &g);
    return (int)std::ceil(-d * scaleOf(f, size));
}

bool renderText(const std::string& name, int style, int size, const std::string& s,
                std::vector<uint8_t>& mask, int& width, int& height, int& baseline) {
    std::lock_guard<std::mutex> l(g_lock);
    Face* f = face(style);
    if (!f->ok) return false;
    float sc = scaleOf(f, size);
    int a, d, g;
    stbtt_GetFontVMetrics(&f->info, &a, &d, &g);
    baseline = (int)std::ceil(a * sc);
    height = baseline + (int)std::ceil(-d * sc) + 1;
    std::vector<uint32_t> cps = decodeUtf8(s);
    width = 0;
    for (size_t i = 0; i < cps.size(); ++i) width += advance(f, sc, cps[i]);
    width += size;  // room for overhang of the last glyph
    mask.assign((size_t)width * height, 0);
    int pen = 0;
    for (size_t i = 0; i < cps.size(); ++i) {
        int x0, y0, x1, y1;
        stbtt_GetCodepointBitmapBox(&f->info, (int)cps[i], sc, sc, &x0, &y0, &x1, &y1);
        int gw = x1 - x0, gh = y1 - y0;
        if (gw > 0 && gh > 0) {
            std::vector<uint8_t> glyph((size_t)gw * gh, 0);
            stbtt_MakeCodepointBitmap(&f->info, glyph.data(), gw, gh, gw, sc, sc, (int)cps[i]);
            for (int y = 0; y < gh; ++y) {
                int my = baseline + y0 + y;
                if (my < 0 || my >= height) continue;
                for (int x = 0; x < gw; ++x) {
                    int mx = pen + x0 + x;
                    if (mx < 0 || mx >= width) continue;
                    uint8_t v = glyph[(size_t)y * gw + x];
                    uint8_t& m = mask[(size_t)my * width + mx];
                    if (v > m) m = v;
                }
            }
        }
        pen += advance(f, sc, cps[i]);
    }
    return true;
}

} // namespace platform
