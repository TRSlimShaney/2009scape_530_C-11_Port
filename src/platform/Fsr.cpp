#include "platform/Fsr.h"

#include <SDL_opengl.h>
#include <algorithm>
#include <cmath>
#include <vector>

namespace platform {

namespace {

struct Texel { float r, g, b, a, luma; };

// An image with a border of the texels past its edges, so the passes needn't look out for them.
class Bordered {
public:
    enum { BORDER = 4 };
    Bordered(const int8_t* rgba, int size, bool wrapS, bool wrapT) : stride_(size + 2 * BORDER), texels_((size_t)stride_ * stride_) {
        auto at = [size](int v, bool wrap) { return wrap ? (v + size) % size : v < 0 ? 0 : v >= size ? size - 1 : v; };
        for (int y = -BORDER; y < size + BORDER; y++) {
            for (int x = -BORDER; x < size + BORDER; x++) {
                const unsigned char* p = (const unsigned char*)rgba + ((size_t)at(y, wrapT) * size + at(x, wrapS)) * 4;
                Texel& t = texels_[(size_t)(y + BORDER) * stride_ + x + BORDER];
                t.r = p[0] / 255.0f;
                t.g = p[1] / 255.0f;
                t.b = p[2] / 255.0f;
                t.a = p[3] / 255.0f;
                t.luma = t.b * 0.5f + (t.r * 0.5f + t.g);
            }
        }
    }
    const Texel* row(int y) const { return &texels_[(size_t)(y + BORDER) * stride_ + BORDER]; }
    int stride() const { return stride_; }

private:
    int stride_;
    std::vector<Texel> texels_;
};

inline int8_t toByte(float v) { return (int8_t)(int)((v < 0.0f ? 0.0f : v > 1.0f ? 1.0f : v) * 255.0f + 0.5f); }

inline float strength(float l, float c, float r) {
    const float m = std::max(std::fabs(r - c), std::fabs(c - l));
    const float s = m > 0.0f ? std::min(std::fabs(r - l) / m, 1.0f) : 0.0f;
    return s * s;
}

} // namespace

jvm::JArray<int8_t> Fsr::enlarge(const jvm::JArray<int8_t>& rgba, int size, int scale, bool wrapS, bool wrapT) {
    const int large = size * scale;
    jvm::JArray<int8_t> out(large * large * 4);
    int8_t* const o = &out[0];
    static const int taps[12][2] = {{0, -1}, {1, -1}, {-1, 0}, {0, 0}, {1, 0}, {2, 0}, {-1, 1}, {0, 1}, {1, 1}, {2, 1}, {0, 2}, {1, 2}};
    {
        const Bordered in(&rgba[0], size, wrapS, wrapT);
        const int st = in.stride();
        for (int y = 0; y < large; y++) {
            const float aty = (y + 0.5f) / scale - 0.5f;
            const int fy = (int)std::floor(aty);
            const float ty = aty - fy;
            for (int x = 0; x < large; x++) {
                const float atx = (x + 0.5f) / scale - 0.5f;
                const int fx = (int)std::floor(atx);
                const float tx = atx - fx;
                const Texel* const f = in.row(fy) + fx;
                float dx = 0.0f, dy = 0.0f, len = 0.0f;
                for (int i = 0; i < 4; i++) {
                    const Texel* q = f + (i & 1) + (i >> 1) * st;
                    const float weight = ((i & 1) ? tx : 1.0f - tx) * ((i >> 1) ? ty : 1.0f - ty);
                    const float c = q->luma, l = q[-1].luma, r = q[1].luma, u = q[-st].luma, d = q[st].luma;
                    dx += (r - l) * weight;
                    dy += (d - u) * weight;
                    len += (strength(l, c, r) + strength(u, c, d)) * weight;
                }
                const float d2 = dx * dx + dy * dy;
                if (d2 < 1.0f / 32768.0f) {
                    dx = 1.0f;
                    dy = 0.0f;
                } else {
                    const float inverse = 1.0f / std::sqrt(d2);
                    dx *= inverse;
                    dy *= inverse;
                }
                len *= 0.5f;
                len *= len;
                const float stretch = (dx * dx + dy * dy) / std::max(std::fabs(dx), std::fabs(dy));
                const float along = 1.0f + (stretch - 1.0f) * len, across = 1.0f - 0.5f * len;
                const float lobe = 0.5f + (0.25f - 0.04f - 0.5f) * len, reach = 1.0f / lobe;
                float r = 0.0f, g = 0.0f, b = 0.0f, weights = 0.0f;
                for (int i = 0; i < 12; i++) {
                    const Texel& c = f[taps[i][0] + taps[i][1] * st];
                    const float ox = taps[i][0] - tx, oy = taps[i][1] - ty;
                    const float vx = (ox * dx + oy * dy) * along, vy = (oy * dx - ox * dy) * across;
                    const float r2 = std::min(vx * vx + vy * vy, reach);
                    const float wb = 0.4f * r2 - 1.0f, wa = lobe * r2 - 1.0f;
                    const float w = (25.0f / 16.0f * wb * wb - 9.0f / 16.0f) * (wa * wa);
                    r += c.r * w;
                    g += c.g * w;
                    b += c.b * w;
                    weights += w;
                }
                const Texel &p = f[0], &q = f[1], &s = f[st], &t = f[st + 1];
                auto within = [](float v, float a, float b, float c, float d) {
                    return std::max(std::min(std::min(a, b), std::min(c, d)), std::min(std::max(std::max(a, b), std::max(c, d)), v));
                };
                const float inverse = weights != 0.0f ? 1.0f / weights : 0.0f;
                int8_t* to = o + ((size_t)y * large + x) * 4;
                to[0] = toByte(within(r * inverse, p.r, q.r, s.r, t.r));
                to[1] = toByte(within(g * inverse, p.g, q.g, s.g, t.g));
                to[2] = toByte(within(b * inverse, p.b, q.b, s.b, t.b));
                to[3] = toByte((p.a * (1.0f - tx) + q.a * tx) * (1.0f - ty) + (s.a * (1.0f - tx) + t.a * tx) * ty);
            }
        }
    }
    const Bordered in(o, large, wrapS, wrapT);
    const int st = in.stride();
    for (int y = 0; y < large; y++) {
        const Texel* e = in.row(y);
        for (int x = 0; x < large; x++, e++) {
            const Texel &b = e[-st], &d = e[-1], &f = e[1], &h = e[st];
            float lobe = -0.1875f;
            auto limit = [&lobe](float b, float d, float e, float f, float h) {
                const float low = std::min(std::min(b, d), std::min(f, h)), high = std::max(std::max(b, d), std::max(f, h));
                const float hitLow = std::min(low, e) / std::max(4.0f * high, 1.0f / 4096.0f);
                const float hitHigh = (1.0f - std::max(high, e)) / std::min(4.0f * low - 4.0f, -1.0f / 4096.0f);
                lobe = std::max(lobe, std::max(-hitLow, hitHigh));
            };
            limit(b.r, d.r, e->r, f.r, h.r);
            limit(b.g, d.g, e->g, f.g, h.g);
            limit(b.b, d.b, e->b, f.b, h.b);
            lobe = std::min(lobe, 0.0f) * 0.70710678f;
            const float inverse = 1.0f / (4.0f * lobe + 1.0f);
            int8_t* to = o + ((size_t)y * large + x) * 4;
            to[0] = toByte((lobe * (b.r + d.r + f.r + h.r) + e->r) * inverse);
            to[1] = toByte((lobe * (b.g + d.g + f.g + h.g) + e->g) * inverse);
            to[2] = toByte((lobe * (b.b + d.b + f.b + h.b) + e->b) * inverse);
        }
    }
    return out;
}

void Fsr::upload(const jvm::Ref<jext::com_jogamp_opengl_GL2>& gl, const jvm::JArray<int8_t>& rgba, int size, int levels,
                 const jvm::JArray<int8_t>& large, int scale) {
    auto pixels = [](const jvm::JArray<int8_t>& a) { return jvm::Ref<jext::java_nio_Buffer>(jext::java_nio_ByteBuffer::wrap(a)); };
    const int own = scale == 4 ? 2 : 1;
    gl->glTexStorage2D(GL_TEXTURE_2D, own + levels, GL_RGBA8, size * scale, size * scale);
    gl->glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, size * scale, size * scale, GL_RGBA, GL_UNSIGNED_BYTE, pixels(large));
    gl->glGenerateMipmap(GL_TEXTURE_2D);
    gl->glTexSubImage2D(GL_TEXTURE_2D, own, 0, 0, size, size, GL_RGBA, GL_UNSIGNED_BYTE, pixels(rgba));
    gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_BASE_LEVEL, own);
    gl->glGenerateMipmap(GL_TEXTURE_2D);
    gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_BASE_LEVEL, 0);
}

} // namespace platform
