// The texture detail setting (platform/Fsr.cpp, platform/TextureCache.cpp): a texture gets a larger
// image with the same picture and, below it, exactly the images it has without; what is kept on disk
// is what was made. The upload is left out where there is no OpenGL.
#include <SDL.h>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>
#include <vector>
#include "core/Array.h"
#include "core/Files.h"
#include "platform/Fsr.h"
#include "platform/TextureCache.h"
#include "platform/OpenGL.h"

using platform::Fsr;

namespace {

int failures = 0;

void check(bool ok, const char* what) {
    if (ok) return;
    failures++;
    std::printf("FAIL: %s\n", what);
}

typedef std::vector<unsigned char> Image;

Image level(int at, int size) {
    Image r((size_t)size * size * 4);
    glGetTexImage(GL_TEXTURE_2D, at, GL_RGBA, GL_UNSIGNED_BYTE, r.data());
    return r;
}

int parameter(GLenum what) {
    GLint v = -1;
    glGetTexParameteriv(GL_TEXTURE_2D, what, &v);
    return v;
}

GLuint newTexture() {
    GLuint t;
    glGenTextures(1, &t);
    glBindTexture(GL_TEXTURE_2D, t);
    return t;
}

// A slanted light band on dark, brighter to the right, whose alpha is a gradient.
rt4::Array<int8_t> picture(int size) {
    rt4::Array<int8_t> r(size * size * 4);
    for (int y = 0; y < size; y++) {
        for (int x = 0; x < size; x++) {
            const bool band = (x * 2 + y) % size < size / 3;
            const int i = (y * size + x) * 4;
            r[i] = (int8_t)(band ? 200 : 40);
            r[i + 1] = (int8_t)(band ? 180 : 30 + x * 40 / size);
            r[i + 2] = (int8_t)(band ? 90 : 60);
            r[i + 3] = (int8_t)(y * 255 / (size - 1));
        }
    }
    return r;
}

// The texture as uploaded.
void testUpload(int scale, int size) {
    const rt4::Array<int8_t> rgba = picture(size);
    // as GlTexture::bind does without it
    newTexture();
    glTexStorage2D(GL_TEXTURE_2D, 4, GL_RGBA8, size, size);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, size, size, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
    glGenerateMipmap(GL_TEXTURE_2D);
    Image plain[4];
    for (int i = 0; i < 4; i++) plain[i] = level(i, size >> i);

    const rt4::Array<int8_t> made = Fsr::enlarge(rgba, size, scale, true, true);
    const int own = scale == 4 ? 2 : 1;
    newTexture();
    Fsr::upload(rgba, size, 4, made, scale);
    for (int i = 0; i < 4; i++) check(level(own + i, size >> i) == plain[i], "the texture's own images are the same");
    check(std::memcmp(level(0, size * scale).data(), &made[0], made.length()) == 0, "the larger image is the one made");
    check(parameter(GL_TEXTURE_BASE_LEVEL) == 0, "and in use");
    check(glGetError() == GL_NO_ERROR, "no GL error");
}

void testImage(int scale, int size, bool wrap) {
    std::printf("%dx of %d, %s\n", scale, size, wrap ? "repeating" : "clamped");
    const rt4::Array<int8_t> rgba = picture(size), big = Fsr::enlarge(rgba, size, scale, wrap, wrap);
    const int large = size * scale;
    // Each block of the larger image shows its texel: exactly in flat places, and never beyond the
    // colours around it but for the sharpening
    long long off = 0;
    int worst = 0, alphaOff = 0;
    for (int y = 0; y < size; y++) {
        for (int x = 0; x < size; x++) {
            for (int c = 0; c < 4; c++) {
                int sum = 0;
                for (int j = 0; j < scale; j++)
                    for (int i = 0; i < scale; i++) sum += big[((y * scale + j) * large + x * scale + i) * 4 + c] & 255;
                const int d = std::abs(sum / (scale * scale) - (rgba[(y * size + x) * 4 + c] & 255));
                if (c == 3) {
                    // bilinear: exact inside, and past the edges only if it stops there
                    if (y > 0 && y < size - 1 && d > 1) alphaOff++;
                    continue;
                }
                off += d;
                if (d > worst) worst = d;
            }
        }
    }
    const double mean = (double)off / (size * size * 3);
    std::printf("  mean difference %.2f, most %d\n", mean, worst);
    check(mean < 6 && worst < 90, "the larger image is the same picture");
    check(alphaOff == 0, "alpha is bilinear");
    // and its band has harder edges than magnifying gives: fewer in-between pixels
    int between = 0, bilinear = 0;
    for (int y = scale; y < large - scale; y++) {
        for (int x = scale; x < large - scale; x++) {
            const int v = big[(y * large + x) * 4] & 255;
            if (v > 60 && v < 180) between++;
            const float fx = (x + 0.5f) / scale - 0.5f, fy = (y + 0.5f) / scale - 0.5f;
            const int x0 = (int)fx, y0 = (int)fy;
            const float tx = fx - x0, ty = fy - y0;
            auto at = [&](int px, int py) { return (float)(rgba[(py * size + px) * 4] & 255); };
            const float b = (at(x0, y0) * (1 - tx) + at(x0 + 1, y0) * tx) * (1 - ty) + (at(x0, y0 + 1) * (1 - tx) + at(x0 + 1, y0 + 1) * tx) * ty;
            if (b > 60 && b < 180) bilinear++;
        }
    }
    std::printf("  in-between pixels: %d, magnified %d\n", between, bilinear);
    check(between < bilinear, "edges are sharper than magnified");
}

// A picture that repeats has no seam; one that doesn't isn't blended with its other side.
void testEdges() {
    const int size = 64, large = size * 4;
    rt4::Array<int8_t> rgba(size * size * 4);
    for (int i = 0; i < size * size; i++)
        for (int c = 0; c < 4; c++) rgba[i * 4 + c] = (int8_t)(c == 3 || i % size < size / 2 ? 255 : 0);
    for (int wrap = 0; wrap < 2; wrap++) {
        const int first = Fsr::enlarge(rgba, size, 4, wrap != 0, wrap != 0)[(large / 2) * large * 4] & 255;
        std::printf("the left edge is %d, %s\n", first, wrap ? "repeating" : "clamped");
        check(wrap ? first < 250 : first == 255, "the edges follow the wrapping");
    }
}

// Textures made by the threads are read back from their files, and only for what they were made from.
void testCache() {
    using platform::TextureCache;
    const std::string folder = "test_fsr_textures/";
    TextureCache::setFolder(folder);
    const rt4::Array<int8_t> rgba = picture(64);
    const TextureCache::Key key = {7, 64, 2, 11, 22};
    const std::string file = folder + "7-64-2x.tex";
    rt4::files::remove(file);
    TextureCache::Images images;
    check(!TextureCache::has(key) && !TextureCache::load(key, images), "nothing kept yet");
    std::shared_ptr<TextureCache::Job> job = TextureCache::make(key, rgba, true, true, true);
    for (int i = 0; i < 500 && TextureCache::unfinished() > 0; i++) SDL_Delay(10);
    check(job->done && TextureCache::unfinished() == 0, "it is made");
    check(TextureCache::has(key) && TextureCache::load(key, images), "it is kept");
    const rt4::Array<int8_t> large = Fsr::enlarge(rgba, 64, 2, true, true);
    check(images.own.length() == rgba.length() && std::memcmp(&images.own[0], &rgba[0], rgba.length()) == 0, "its own image is the same");
    check(images.large.length() == large.length() && std::memcmp(&images.large[0], &large[0], large.length()) == 0, "so is the larger one");
    TextureCache::Key other = key;
    other.definitions = 12;
    check(!TextureCache::has(other), "not for another cache's textures");
    std::vector<char> kept(1 << 20);
    std::FILE* f = std::fopen(file.c_str(), "rb");
    kept.resize(f ? std::fread(kept.data(), 1, kept.size(), f) : 0);
    if (f) std::fclose(f);
    check(kept.size() > 1000 && kept.size() < (size_t)(rgba.length() + large.length()), "it is smaller than the images");
    // a damaged file is as good as none, wherever the damage is, and so is one that is cut off
    const auto loads = [&](const std::vector<char>& bytes) {
        std::FILE* to = std::fopen(file.c_str(), "wb");
        if (!to) return true;
        std::fwrite(bytes.data(), 1, bytes.size(), to);
        std::fclose(to);
        return TextureCache::load(key, images);
    };
    check(loads(kept), "the same bytes are used");
    int used = 0;
    for (size_t at = 0; at < kept.size(); at += at < 64 ? 1 : kept.size() / 50) {
        std::vector<char> damaged = kept;
        damaged[at] = (char)(damaged[at] ^ 0x5A);
        if (loads(damaged)) used++;
    }
    check(used == 0, "a damaged file isn't used");
    check(!loads(std::vector<char>(kept.begin(), kept.end() - 1)), "nor one that is cut off");
    rt4::files::remove(file);
    rt4::files::remove(folder);
    TextureCache::setFolder("");
    const Uint64 start = SDL_GetPerformanceCounter();
    for (int i = 0; i < 10; i++) Fsr::enlarge(picture(128), 128, 4, true, true);
    std::printf("4x of 128 takes a processor %.1f ms\n", (double)(SDL_GetPerformanceCounter() - start) * 100 / (double)SDL_GetPerformanceFrequency());
}

bool runContext() {
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, 0);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
    SDL_Window* window = SDL_CreateWindow("test_fsr", 0, 0, 64, 64, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
    SDL_GLContext context = window ? SDL_GL_CreateContext(window) : nullptr;
    if (!context) {
        std::printf("no OpenGL context: %s\n", SDL_GetError());
        if (window) SDL_DestroyWindow(window);
        return false;
    }
    platform::OpenGl::load();
    const bool usable = platform::OpenGl::version() >= 42;
    if (usable) {
        for (int scale = 2; scale <= 4; scale += 2)
            for (int size = 64; size <= 128; size += 64) testUpload(scale, size);
    }
    SDL_GL_DeleteContext(context);
    SDL_DestroyWindow(window);
    return usable;
}

} // namespace

int main(int, char**) {
    SDL_SetMainReady();
    for (int scale = 2; scale <= 4; scale += 2)
        for (int size = 64; size <= 128; size += 64)
            for (int wrap = 0; wrap < 2; wrap++) testImage(scale, size, wrap != 0);
    testEdges();
    testCache();
    if (SDL_Init(SDL_INIT_VIDEO) != 0 || !runContext()) std::printf("no OpenGL: textures not uploaded\n");
    std::printf(failures ? "%d failures\n" : "PASS\n", failures);
    return failures ? 1 : 0;
}
