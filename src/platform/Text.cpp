#include "platform/Text.h"

#include <cmath>
#include <cstdio>
#include <map>
#include <mutex>
#include <utility>

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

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

// The fonts the client asks for (Helvetica, SansSerif) are Arial on Windows, as in the original,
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

// One glyph: its box relative to the pen (y0 is the top row, negative above the baseline), its
// coverage and its advance in whole pixels.
struct Glyph {
    int advance = 0;
    int x0 = 0, y0 = 0, w = 0, h = 0;
    std::vector<uint8_t> coverage;
};

void stbGlyph(Face* f, int size, uint32_t cp, Glyph& out) {
    float sc = scaleOf(f, size);
    int adv, lsb, x1, y1;
    stbtt_GetCodepointHMetrics(&f->info, (int)cp, &adv, &lsb);
    out.advance = (int)std::floor(adv * sc + 0.5f);
    stbtt_GetCodepointBitmapBox(&f->info, (int)cp, sc, sc, &out.x0, &out.y0, &x1, &y1);
    out.w = x1 - out.x0;
    out.h = y1 - out.y0;
    if (out.w <= 0 || out.h <= 0) {
        out.w = out.h = 0;
        return;
    }
    out.coverage.assign((size_t)out.w * out.h, 0);
    stbtt_MakeCodepointBitmap(&f->info, out.coverage.data(), out.w, out.h, out.w, sc, sc, (int)cp);
}

#if defined(_WIN32)
// The original's text has the font's TrueType hinting. stb_truetype has no hinting; GDI's
// one-bit glyphs do.
HDC gdiFont(int style, int size) {
    static std::map<std::pair<int, int>, HDC> fonts;
    std::pair<int, int> key(style & 3, size);
    std::map<std::pair<int, int>, HDC>::iterator it = fonts.find(key);
    if (it != fonts.end()) return it->second;
    HDC dc = CreateCompatibleDC(nullptr);
    HFONT font = CreateFontW(-size, 0, 0, 0, (style & 1) ? FW_BOLD : FW_NORMAL, (style & 2) ? TRUE : FALSE, FALSE, FALSE,
                             DEFAULT_CHARSET, OUT_TT_ONLY_PRECIS, CLIP_DEFAULT_PRECIS, NONANTIALIASED_QUALITY, DEFAULT_PITCH, L"Arial");
    wchar_t got[LF_FACESIZE] = {0};
    bool ok = dc && font && SelectObject(dc, font) && GetTextFaceW(dc, LF_FACESIZE, got) > 0 && lstrcmpiW(got, L"Arial") == 0;
    if (!ok) {
        if (dc) DeleteDC(dc);
        if (font) DeleteObject(font);
        dc = nullptr;
    }
    fonts[key] = dc;
    return dc;
}

bool gdiGlyph(int style, int size, uint32_t cp, Glyph& out) {
    HDC dc = cp < 0x10000 ? gdiFont(style, size) : nullptr;
    if (!dc) return false;
    static const MAT2 identity = {{0, 1}, {0, 0}, {0, 0}, {0, 1}};
    GLYPHMETRICS gm;
    DWORD bytes = GetGlyphOutlineW(dc, (UINT)cp, GGO_BITMAP, &gm, 0, nullptr, &identity);
    if (bytes == GDI_ERROR) return false;
    out.advance = gm.gmCellIncX;
    if (bytes == 0) return true;  // a blank glyph
    std::vector<uint8_t> bits(bytes);
    if (GetGlyphOutlineW(dc, (UINT)cp, GGO_BITMAP, &gm, bytes, bits.data(), &identity) == GDI_ERROR) return false;
    out.x0 = gm.gmptGlyphOrigin.x;
    out.y0 = -gm.gmptGlyphOrigin.y;
    out.w = (int)gm.gmBlackBoxX;
    out.h = (int)gm.gmBlackBoxY;
    size_t stride = ((size_t)out.w + 31) / 32 * 4;
    if (stride * out.h > bits.size()) return false;
    out.coverage.assign((size_t)out.w * out.h, 0);
    for (int y = 0; y < out.h; ++y)
        for (int x = 0; x < out.w; ++x)
            if (bits[y * stride + x / 8] & (0x80 >> (x % 8))) out.coverage[(size_t)y * out.w + x] = 255;
    return true;
}
#endif

const Glyph& glyphOf(Face* f, int style, int size, uint32_t cp) {
    static std::map<std::pair<std::pair<int, int>, uint32_t>, Glyph> glyphs;
    std::pair<std::pair<int, int>, uint32_t> key(std::pair<int, int>(style & 3, size), cp);
    std::map<std::pair<std::pair<int, int>, uint32_t>, Glyph>::iterator it = glyphs.find(key);
    if (it != glyphs.end()) return it->second;
    Glyph& g = glyphs[key];
#if defined(_WIN32)
    if (gdiGlyph(style, size, cp, g)) return g;
    g = Glyph();
#endif
    stbGlyph(f, size, cp, g);
    return g;
}

struct LineMetrics { float ascent, descent, leading; };  // per em, all positive

void mergeMetrics(const stbtt_fontinfo& info, LineMetrics& m) {
    int a, d, g;
    stbtt_GetFontVMetrics(&info, &a, &d, &g);
    float em = stbtt_ScaleForMappingEmToPixels(&info, 1.0f);
    m.ascent = std::fmax(m.ascent, a * em);
    m.descent = std::fmax(m.descent, -d * em);
    m.leading = std::fmax(m.leading, g * em);
}

// The original's Helvetica is made of several fonts on Windows: Arial, then Wingdings and Symbol for the
// characters it lacks. Its line metrics are the largest of the three.
const LineMetrics& metricsOf(Face* f, int style) {
    static std::map<int, LineMetrics> all;
    style &= 3;
    std::map<int, LineMetrics>::iterator it = all.find(style);
    if (it != all.end()) return it->second;
    LineMetrics& m = all[style];
    m.ascent = m.descent = m.leading = 0.0f;
    mergeMetrics(f->info, m);
#if defined(_WIN32)
    static const char* const fallbacks[] = {"C:/Windows/Fonts/wingding.ttf", "C:/Windows/Fonts/symbol.ttf"};
    for (const char* path : fallbacks) {
        std::vector<unsigned char> data;
        stbtt_fontinfo info;
        if (readFile(path, data) && stbtt_InitFont(&info, data.data(), stbtt_GetFontOffsetForIndex(data.data(), 0))) mergeMetrics(info, m);
    }
#endif
    return m;
}

// sun.font.FontDesignMetrics rounds up from .05
int roundUp(float v) { return (int)(0.95f + v); }

int ascentOf(Face* f, int style, int size) { return roundUp(metricsOf(f, style).ascent * size); }
int descentOf(Face* f, int style, int size) { return roundUp(metricsOf(f, style).descent * size); }

} // namespace

int textWidth(const std::string& name, int style, int size, const std::string& s) {
    std::lock_guard<std::mutex> l(g_lock);
    Face* f = face(style);
    if (!f->ok) return 0;
    int w = 0;
    std::vector<uint32_t> cps = decodeUtf8(s);
    for (size_t i = 0; i < cps.size(); ++i) w += glyphOf(f, style, size, cps[i]).advance;
    return w;
}

int textAscent(const std::string& name, int style, int size) {
    std::lock_guard<std::mutex> l(g_lock);
    Face* f = face(style);
    return f->ok ? ascentOf(f, style, size) : 0;
}

int textDescent(const std::string& name, int style, int size) {
    std::lock_guard<std::mutex> l(g_lock);
    Face* f = face(style);
    return f->ok ? descentOf(f, style, size) : 0;
}

int textLeading(const std::string& name, int style, int size) {
    std::lock_guard<std::mutex> l(g_lock);
    Face* f = face(style);
    if (!f->ok) return 0;
    const LineMetrics& m = metricsOf(f, style);
    return roundUp(m.descent * size + m.leading * size) - descentOf(f, style, size);
}

void forgetFonts() {
    std::lock_guard<std::mutex> l(g_lock);
    for (const std::pair<const int, Face*>& face : g_faces) delete face.second;
    g_faces.clear();
}

bool renderText(const std::string& name, int style, int size, const std::string& s,
                std::vector<uint8_t>& mask, int& width, int& height, int& baseline) {
    std::lock_guard<std::mutex> l(g_lock);
    Face* f = face(style);
    if (!f->ok) return false;
    baseline = ascentOf(f, style, size);
    height = baseline + descentOf(f, style, size) + 1;
    std::vector<uint32_t> cps = decodeUtf8(s);
    width = size;  // room for overhang of the last glyph
    for (size_t i = 0; i < cps.size(); ++i) width += glyphOf(f, style, size, cps[i]).advance;
    mask.assign((size_t)width * height, 0);
    int pen = 0;
    for (size_t i = 0; i < cps.size(); ++i) {
        const Glyph& g = glyphOf(f, style, size, cps[i]);
        for (int y = 0; y < g.h; ++y) {
            int my = baseline + g.y0 + y;
            if (my < 0 || my >= height) continue;
            for (int x = 0; x < g.w; ++x) {
                int mx = pen + g.x0 + x;
                if (mx < 0 || mx >= width) continue;
                uint8_t v = g.coverage[(size_t)y * g.w + x];
                uint8_t& m = mask[(size_t)my * width + mx];
                if (v > m) m = v;
            }
        }
        pen += g.advance;
    }
    return true;
}

} // namespace platform
