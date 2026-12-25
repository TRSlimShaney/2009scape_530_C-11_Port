// See SharpTexture.h.
#include "platform/SharpTexture.h"

#include <SDL.h>
#include <SDL_opengl.h>
#include <cstdio>

namespace platform {

namespace {

#define SHARP_GL(X)                                                              \
    X(void, AttachShader, (GLuint, GLuint))                                      \
    X(void, CompileShader, (GLuint))                                             \
    X(GLuint, CreateProgram, (void))                                             \
    X(GLuint, CreateShader, (GLenum))                                            \
    X(void, DeleteShader, (GLuint))                                              \
    X(void, GetProgramInfoLog, (GLuint, GLsizei, GLsizei*, GLchar*))             \
    X(void, GetProgramiv, (GLuint, GLenum, GLint*))                              \
    X(void, GetShaderInfoLog, (GLuint, GLsizei, GLsizei*, GLchar*))              \
    X(void, GetShaderiv, (GLuint, GLenum, GLint*))                               \
    X(GLint, GetUniformLocation, (GLuint, const GLchar*))                        \
    X(void, LinkProgram, (GLuint))                                               \
    X(void, ShaderSource, (GLuint, GLsizei, const GLchar* const*, const GLint*)) \
    X(void, Uniform1i, (GLint, GLint))                                           \
    X(void, Uniform4i, (GLint, GLint, GLint, GLint, GLint))                      \
    X(void, UseProgram, (GLuint))

struct Entries {
#define SHARP_GL_MEMBER(ret, name, args) ret(APIENTRY* name) args;
    SHARP_GL(SHARP_GL_MEMBER)
#undef SHARP_GL_MEMBER
} g;

// sharp(): the four texels around the place, weighed by how much of a window pixel each covers. Their
// colours count by their alpha, as a clear texel's is black.
const char* const kFragment =
    "#version 130\n"
    "uniform sampler2D u_image, u_mask;\n"
    "uniform ivec4 u_part;\n"
    "uniform int u_flags;\n"
    "vec4 texel(sampler2D t, ivec2 p, ivec4 part, bool tile) {\n"
    "    ivec2 q = p - part.xy;\n"
    "    q = tile ? q - part.zw * ivec2(floor((vec2(q) + 0.5) / vec2(part.zw))) : clamp(q, ivec2(0), part.zw - 1);\n"
    "    vec4 c = texelFetch(t, part.xy + q, 0);\n"
    "    return vec4(c.rgb * c.a, c.a);\n"
    "}\n"
    "vec4 sharp(sampler2D t, vec2 uv, ivec4 part, bool tile) {\n"
    "    vec2 p = uv * vec2(textureSize(t, 0));\n"
    "    vec2 dx = dFdx(p), dy = dFdy(p);\n"
    "    vec2 size = clamp(sqrt(dx * dx + dy * dy), 1.0 / 256.0, 1.0);\n"
    "    p -= 0.5;\n"
    "    vec2 base = floor(p);\n"
    "    vec2 f = clamp((p - base - 0.5) / size + 0.5, 0.0, 1.0);\n"
    "    ivec2 i = ivec2(base);\n"
    "    vec4 c = mix(mix(texel(t, i, part, tile), texel(t, i + ivec2(1, 0), part, tile), f.x),\n"
    "                 mix(texel(t, i + ivec2(0, 1), part, tile), texel(t, i + ivec2(1, 1), part, tile), f.x), f.y);\n"
    "    return c.a > 0.0 ? vec4(c.rgb / c.a, c.a) : vec4(0.0);\n"
    "}\n"
    "void main() {\n"
    "    vec4 c = sharp(u_image, gl_TexCoord[0].st, u_part, (u_flags & 4) != 0);\n"
    "    if ((u_flags & 1) != 0) c *= gl_Color;\n"
    "    if ((u_flags & 2) != 0) c.a *= sharp(u_mask, gl_TexCoord[1].st, ivec4(ivec2(0), textureSize(u_mask, 0)), false).a;\n"
    "    gl_FragColor = c;\n"
    "}\n";

struct Program {
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl;  // its context's
    GLuint id = 0;
    GLint part = -1, flags = -1;
} s;

bool load() {
    bool ok = true;
#define SHARP_GL_LOAD(ret, name, args)                                                 \
    g.name = reinterpret_cast<ret(APIENTRY*) args>(SDL_GL_GetProcAddress("gl" #name)); \
    if (!g.name) ok = false;
    SHARP_GL(SHARP_GL_LOAD)
#undef SHARP_GL_LOAD
    return ok;
}

void build() {
    if (!load()) {
        std::fprintf(stderr, "platform: no filter for the enlarged HUD: it needs OpenGL 3.0\n");
        return;
    }
    char log[1024] = "";
    GLint ok = 0;
    const GLuint sh = g.CreateShader(GL_FRAGMENT_SHADER);
    g.ShaderSource(sh, 1, &kFragment, nullptr);
    g.CompileShader(sh);
    g.GetShaderiv(sh, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        g.GetShaderInfoLog(sh, sizeof log, nullptr, log);
        std::fprintf(stderr, "platform: HUD shader: %s\n", log);
        g.DeleteShader(sh);
        return;
    }
    const GLuint p = g.CreateProgram();
    g.AttachShader(p, sh);
    g.LinkProgram(p);
    g.DeleteShader(sh);
    g.GetProgramiv(p, GL_LINK_STATUS, &ok);
    if (!ok) {
        g.GetProgramInfoLog(p, sizeof log, nullptr, log);
        std::fprintf(stderr, "platform: HUD program: %s\n", log);
        return;
    }
    s.id = p;
    s.part = g.GetUniformLocation(p, "u_part");
    s.flags = g.GetUniformLocation(p, "u_flags");
    g.UseProgram(p);
    g.Uniform1i(g.GetUniformLocation(p, "u_image"), 0);
    g.Uniform1i(g.GetUniformLocation(p, "u_mask"), 1);
    g.UseProgram(0);
}

} // namespace

bool SharpTexture::begin(const jvm::Ref<jext::com_jogamp_opengl_GL2>& gl, jint left, jint top, jint width, jint height, int flags) {
    if (s.gl != gl) {
        s = Program();
        s.gl = gl;
        build();
    }
    if (!s.id || width <= 0 || height <= 0) return false;
    g.UseProgram(s.id);
    g.Uniform4i(s.part, left, top, width, height);
    g.Uniform1i(s.flags, flags);
    return true;
}

void SharpTexture::end() { g.UseProgram(0); }

} // namespace platform
