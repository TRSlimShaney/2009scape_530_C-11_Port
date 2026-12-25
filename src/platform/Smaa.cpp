#include "platform/Smaa.h"

#include <SDL.h>
#include <SDL_opengl.h>
#include <cstdio>

#include "AreaTex.h"
#include "SearchTex.h"
#include "smaa_source.h"  // kSmaaSource: SMAA.hlsl's text (CMakeLists.txt)

namespace platform {

Smaa::Preset Smaa::preset_ = Smaa::OFF;

namespace {

const char* const kNames[5] = {"off", "low", "medium", "high", "ultra"};
const char* const kPresets[5] = {"", "SMAA_PRESET_LOW", "SMAA_PRESET_MEDIUM", "SMAA_PRESET_HIGH", "SMAA_PRESET_ULTRA"};

// The entry points used here; jgl.h only has the ones the Java client calls.
#define SMAA_GL(X)                                                                                          \
    X(void, ActiveTexture, (GLenum))                                                                        \
    X(void, AttachShader, (GLuint, GLuint))                                                                 \
    X(void, BindBuffer, (GLenum, GLuint))                                                                   \
    X(void, BindFramebuffer, (GLenum, GLuint))                                                              \
    X(void, BindTexture, (GLenum, GLuint))                                                                  \
    X(void, BindVertexArray, (GLuint))                                                                      \
    X(GLenum, CheckFramebufferStatus, (GLenum))                                                             \
    X(void, Clear, (GLbitfield))                                                                            \
    X(void, ClearColor, (GLfloat, GLfloat, GLfloat, GLfloat))                                               \
    X(void, ColorMask, (GLboolean, GLboolean, GLboolean, GLboolean))                                        \
    X(void, CompileShader, (GLuint))                                                                        \
    X(void, CopyTexSubImage2D, (GLenum, GLint, GLint, GLint, GLint, GLint, GLsizei, GLsizei))               \
    X(GLuint, CreateProgram, (void))                                                                        \
    X(GLuint, CreateShader, (GLenum))                                                                       \
    X(void, DeleteProgram, (GLuint))                                                                        \
    X(void, DeleteShader, (GLuint))                                                                         \
    X(void, Disable, (GLenum))                                                                              \
    X(void, DrawArrays, (GLenum, GLint, GLsizei))                                                           \
    X(void, FramebufferTexture2D, (GLenum, GLenum, GLenum, GLuint, GLint))                                  \
    X(void, GenFramebuffers, (GLsizei, GLuint*))                                                            \
    X(void, GenTextures, (GLsizei, GLuint*))                                                                \
    X(void, GenVertexArrays, (GLsizei, GLuint*))                                                            \
    X(void, GetIntegerv, (GLenum, GLint*))                                                                  \
    X(void, GetProgramInfoLog, (GLuint, GLsizei, GLsizei*, GLchar*))                                        \
    X(void, GetProgramiv, (GLuint, GLenum, GLint*))                                                         \
    X(void, GetShaderInfoLog, (GLuint, GLsizei, GLsizei*, GLchar*))                                         \
    X(void, GetShaderiv, (GLuint, GLenum, GLint*))                                                          \
    X(GLint, GetUniformLocation, (GLuint, const GLchar*))                                                   \
    X(void, LinkProgram, (GLuint))                                                                          \
    X(void, PixelStorei, (GLenum, GLint))                                                                   \
    X(void, PolygonMode, (GLenum, GLenum))                                                                  \
    X(void, PopAttrib, (void))                                                                              \
    X(void, PopClientAttrib, (void))                                                                        \
    X(void, PushAttrib, (GLbitfield))                                                                       \
    X(void, PushClientAttrib, (GLbitfield))                                                                 \
    X(void, ShaderSource, (GLuint, GLsizei, const GLchar* const*, const GLint*))                            \
    X(void, TexImage2D, (GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const void*))       \
    X(void, TexParameteri, (GLenum, GLenum, GLint))                                                         \
    X(void, Uniform1i, (GLint, GLint))                                                                      \
    X(void, Uniform4f, (GLint, GLfloat, GLfloat, GLfloat, GLfloat))                                         \
    X(void, UseProgram, (GLuint))                                                                           \
    X(void, Viewport, (GLint, GLint, GLsizei, GLsizei))

struct Entries {
#define SMAA_GL_MEMBER(ret, name, args) ret(APIENTRY* name) args;
    SMAA_GL(SMAA_GL_MEMBER)
#undef SMAA_GL_MEMBER
} g;

bool loadEntries() {
    bool ok = true;
#define SMAA_GL_LOAD(ret, name, args)                                                  \
    g.name = reinterpret_cast<ret(APIENTRY*) args>(SDL_GL_GetProcAddress("gl" #name)); \
    if (!g.name) ok = false;
    SMAA_GL(SMAA_GL_LOAD)
#undef SMAA_GL_LOAD
    return ok;
}

// One triangle over the rectangle, with texture coordinates 0-1 across it. Each shader is a
// prologue (preset, SMAA_RT_METRICS as a uniform), SMAA.hlsl, and one of the mains below.
#define SMAA_CORNER                                                 \
    "out vec2 v_uv;\n"                                              \
    "void corner() {\n"                                             \
    "    vec2 p = vec2((gl_VertexID << 1) & 2, gl_VertexID & 2);\n" \
    "    v_uv = p;\n"                                               \
    "    gl_Position = vec4(p * 2.0 - 1.0, 0.0, 1.0);\n"            \
    "}\n"

const char* const kVertex[3] = {
    SMAA_CORNER
    "out vec4 v_offset[3];\n"
    "void main() {\n"
    "    vec4 o[3];\n"
    "    corner();\n"
    "    SMAAEdgeDetectionVS(v_uv, o);\n"
    "    v_offset = o;\n"
    "}\n",
    SMAA_CORNER
    "out vec2 v_pix;\n"
    "out vec4 v_offset[3];\n"
    "void main() {\n"
    "    vec4 o[3];\n"
    "    vec2 pix;\n"
    "    corner();\n"
    "    SMAABlendingWeightCalculationVS(v_uv, pix, o);\n"
    "    v_pix = pix;\n"
    "    v_offset = o;\n"
    "}\n",
    SMAA_CORNER
    "out vec4 v_offset;\n"
    "void main() {\n"
    "    vec4 o;\n"
    "    corner();\n"
    "    SMAANeighborhoodBlendingVS(v_uv, o);\n"
    "    v_offset = o;\n"
    "}\n",
};

const char* const kFragment[3] = {
    "in vec2 v_uv;\n"
    "in vec4 v_offset[3];\n"
    "uniform sampler2D u_tex0;\n"
    "out vec4 o_colour;\n"
    "void main() { o_colour = vec4(SMAALumaEdgeDetectionPS(v_uv, v_offset, u_tex0), 0.0, 0.0); }\n",
    "in vec2 v_uv;\n"
    "in vec2 v_pix;\n"
    "in vec4 v_offset[3];\n"
    "uniform sampler2D u_tex0, u_tex1, u_tex2;\n"
    "out vec4 o_colour;\n"
    "void main() { o_colour = SMAABlendingWeightCalculationPS(v_uv, v_pix, v_offset, u_tex0, u_tex1, u_tex2, vec4(0.0)); }\n",
    "in vec2 v_uv;\n"
    "in vec4 v_offset;\n"
    "uniform sampler2D u_tex0, u_tex1;\n"
    "out vec4 o_colour;\n"
    "void main() { o_colour = SMAANeighborhoodBlendingPS(v_uv, v_offset, u_tex0, u_tex1); }\n",
};

enum { COLOUR, EDGES, WEIGHTS, AREA, SEARCH, TEXTURES };

// The current context's objects. A new context (the canvas replaced, SD to HD) starts over: the old
// one's objects went with it. Holding its GL2 keeps the comparison by address safe.
struct Objects {
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl;
    bool usable;
    Smaa::Preset built;  // the preset the programs are for (OFF: none)
    GLuint program[3];
    GLint metrics[3];
    GLuint texture[TEXTURES];
    GLuint framebuffer[2];  // EDGES, WEIGHTS
    GLuint vertexArray;
    jint width, height;
} s;

GLuint shader(GLenum type, const char* prologue, const char* main) {
    GLuint sh = g.CreateShader(type);
    const GLchar* parts[3] = {prologue, reinterpret_cast<const GLchar*>(kSmaaSource), main};
    g.ShaderSource(sh, 3, parts, nullptr);
    g.CompileShader(sh);
    GLint ok = 0;
    g.GetShaderiv(sh, GL_COMPILE_STATUS, &ok);
    if (ok) return sh;
    char log[1024] = "";
    g.GetShaderInfoLog(sh, sizeof log, nullptr, log);
    std::fprintf(stderr, "platform: SMAA shader: %s\n", log);
    g.DeleteShader(sh);
    return 0;
}

bool buildPrograms(Smaa::Preset preset) {
    for (int i = 0; i < 3; i++) {
        if (s.program[i]) g.DeleteProgram(s.program[i]);
        s.program[i] = 0;
    }
    s.built = Smaa::OFF;
    const std::string head = std::string("#version 330\n#define SMAA_GLSL_3\n#define ") + kPresets[preset]
                             + "\n#define SMAA_RT_METRICS u_metrics\nuniform vec4 u_metrics;\n";
    const std::string vertexHead = head + "#define SMAA_INCLUDE_PS 0\n", fragmentHead = head + "#define SMAA_INCLUDE_VS 0\n";
    for (int i = 0; i < 3; i++) {
        GLuint v = shader(GL_VERTEX_SHADER, vertexHead.c_str(), kVertex[i]);
        GLuint f = v ? shader(GL_FRAGMENT_SHADER, fragmentHead.c_str(), kFragment[i]) : 0;
        if (!f) {
            if (v) g.DeleteShader(v);
            return false;
        }
        GLuint p = s.program[i] = g.CreateProgram();
        g.AttachShader(p, v);
        g.AttachShader(p, f);
        g.LinkProgram(p);
        g.DeleteShader(v);
        g.DeleteShader(f);
        GLint ok = 0;
        g.GetProgramiv(p, GL_LINK_STATUS, &ok);
        if (!ok) {
            char log[1024] = "";
            g.GetProgramInfoLog(p, sizeof log, nullptr, log);
            std::fprintf(stderr, "platform: SMAA program: %s\n", log);
            return false;
        }
        g.UseProgram(p);
        s.metrics[i] = g.GetUniformLocation(p, "u_metrics");
        static const char* const units[3] = {"u_tex0", "u_tex1", "u_tex2"};
        for (int k = 0; k < 3; k++) {
            GLint at = g.GetUniformLocation(p, units[k]);
            if (at != -1) g.Uniform1i(at, k);
        }
    }
    s.built = preset;
    return true;
}

void image(int texture, GLint internal, jint width, jint height, GLenum format, const void* pixels) {
    g.BindTexture(GL_TEXTURE_2D, s.texture[texture]);
    g.TexImage2D(GL_TEXTURE_2D, 0, internal, width, height, 0, format, GL_UNSIGNED_BYTE, pixels);
    g.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 0);
    g.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    g.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    g.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    g.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
}

// Meets a new context. False, for good in this context, when it can't have the passes.
bool prepare(const jvm::Ref<jext::com_jogamp_opengl_GL2>& gl) {
    if (s.gl != gl) {
        s = Objects();
        s.gl = gl;
        s.usable = loadEntries();
        if (!s.usable) std::fprintf(stderr, "platform: no SMAA: it needs OpenGL 3.3\n");
    }
    return s.usable;
}

// The programs, lookup textures and buffers for this preset and size.
bool build(Smaa::Preset preset, jint width, jint height) {
    if (s.built != preset && !buildPrograms(preset)) return false;
    if (!s.vertexArray) {
        g.GenVertexArrays(1, &s.vertexArray);
        g.GenTextures(TEXTURES, s.texture);
        g.GenFramebuffers(2, s.framebuffer);
        image(AREA, GL_RG8, AREATEX_WIDTH, AREATEX_HEIGHT, GL_RG, areaTexBytes);
        image(SEARCH, GL_R8, SEARCHTEX_WIDTH, SEARCHTEX_HEIGHT, GL_RED, searchTexBytes);
    }
    if (s.width == width && s.height == height) return true;
    image(COLOUR, GL_RGBA8, width, height, GL_RGBA, nullptr);
    image(EDGES, GL_RG8, width, height, GL_RG, nullptr);
    image(WEIGHTS, GL_RGBA8, width, height, GL_RGBA, nullptr);
    for (int i = 0; i < 2; i++) {
        g.BindFramebuffer(GL_DRAW_FRAMEBUFFER, s.framebuffer[i]);
        g.FramebufferTexture2D(GL_DRAW_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, s.texture[EDGES + i], 0);
        if (g.CheckFramebufferStatus(GL_DRAW_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
            std::fprintf(stderr, "platform: no SMAA: framebuffer incomplete\n");
            return false;
        }
    }
    s.width = width;
    s.height = height;
    return true;
}

void bind(int unit, int texture) {
    g.ActiveTexture(GL_TEXTURE0 + unit);
    g.BindTexture(GL_TEXTURE_2D, s.texture[texture]);
}

void pass(int program) {
    g.UseProgram(s.program[program]);
    g.Uniform4f(s.metrics[program], 1.0f / s.width, 1.0f / s.height, (GLfloat)s.width, (GLfloat)s.height);
    g.DrawArrays(GL_TRIANGLES, 0, 3);
}

GLint current(GLenum what) {
    GLint v = 0;
    g.GetIntegerv(what, &v);
    return v;
}

} // namespace

bool Smaa::parse(const std::string& name, Preset& preset) {
    if (name == "on") {
        preset = HIGH;
        return true;
    }
    for (int i = 0; i < 5; i++) {
        if (name != kNames[i]) continue;
        preset = (Preset)i;
        return true;
    }
    return false;
}

bool Smaa::supported(const jvm::Ref<jext::com_jogamp_opengl_GL2>& gl) { return prepare(gl); }

const char* Smaa::name(Preset preset) { return kNames[preset]; }

void Smaa::apply(const jvm::Ref<jext::com_jogamp_opengl_GL2>& gl, jint x, jint y, jint width, jint height) {
    if (preset_ == OFF || width <= 0 || height <= 0 || !prepare(gl)) return;
    if (gl->origin) {
        int32_t ox = 0, oy = 0;
        gl->origin(ox, oy);
        x += ox;
        y += oy;
    }

    const GLint program = current(GL_CURRENT_PROGRAM), vertexArray = current(GL_VERTEX_ARRAY_BINDING);
    const GLint drawTo = current(GL_DRAW_FRAMEBUFFER_BINDING), readFrom = current(GL_READ_FRAMEBUFFER_BINDING);
    const GLint unpack = current(GL_PIXEL_UNPACK_BUFFER_BINDING);
    g.PushAttrib(GL_ALL_ATTRIB_BITS);  // with every unit's texture bindings
    g.PushClientAttrib(GL_CLIENT_PIXEL_STORE_BIT);
    g.BindBuffer(GL_PIXEL_UNPACK_BUFFER, 0);
    g.PixelStorei(GL_UNPACK_ALIGNMENT, 1);
    g.PixelStorei(GL_UNPACK_ROW_LENGTH, 0);
    g.PixelStorei(GL_UNPACK_SKIP_ROWS, 0);
    g.PixelStorei(GL_UNPACK_SKIP_PIXELS, 0);
    g.ActiveTexture(GL_TEXTURE0);

    if (build(preset_, width, height)) {
        // the fixed function's tests still apply to a GLSL program's fragments
        static const GLenum off[] = {GL_ALPHA_TEST, GL_BLEND, GL_CULL_FACE, GL_DEPTH_TEST, GL_SCISSOR_TEST, GL_STENCIL_TEST,
                                     GL_COLOR_LOGIC_OP, GL_POLYGON_STIPPLE};
        for (GLenum cap : off) g.Disable(cap);
        for (int i = 0; i < 6; i++) g.Disable(GL_CLIP_PLANE0 + i);
        g.ColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
        g.PolygonMode(GL_FRONT_AND_BACK, GL_FILL);
        g.BindVertexArray(s.vertexArray);

        // the picture so far; a multisampled window's is resolved by the copy
        bind(0, COLOUR);
        g.CopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, x, y, width, height);

        // edges from the picture's luma, then blending weights; both discard, so clear first
        g.ClearColor(0.0f, 0.0f, 0.0f, 0.0f);
        g.Viewport(0, 0, width, height);
        g.BindFramebuffer(GL_DRAW_FRAMEBUFFER, s.framebuffer[0]);
        g.Clear(GL_COLOR_BUFFER_BIT);
        pass(0);
        bind(0, EDGES);
        bind(1, AREA);
        bind(2, SEARCH);
        g.BindFramebuffer(GL_DRAW_FRAMEBUFFER, s.framebuffer[1]);
        g.Clear(GL_COLOR_BUFFER_BIT);
        pass(1);

        // each pixel blended with its neighbours by the weights, over the rectangle it came from
        bind(0, COLOUR);
        bind(1, WEIGHTS);
        g.BindFramebuffer(GL_DRAW_FRAMEBUFFER, (GLuint)drawTo);
        g.Viewport(x, y, width, height);
        pass(2);
    } else {
        s.usable = false;
    }

    g.BindFramebuffer(GL_DRAW_FRAMEBUFFER, (GLuint)drawTo);
    g.BindFramebuffer(GL_READ_FRAMEBUFFER, (GLuint)readFrom);
    g.BindVertexArray((GLuint)vertexArray);
    g.UseProgram((GLuint)program);
    g.PopClientAttrib();
    g.BindBuffer(GL_PIXEL_UNPACK_BUFFER, (GLuint)unpack);
    g.PopAttrib();
}

} // namespace platform
