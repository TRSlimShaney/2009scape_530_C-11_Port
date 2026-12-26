#include "platform/Smaa.h"
#include "platform/OpenGL.h"

#include <SDL.h>
#include <cstdio>

#include "AreaTex.h"
#include "SearchTex.h"
#include "smaa_source.h"  // kSmaaSource: SMAA.hlsl's text (CMakeLists.txt)

namespace platform {

Smaa::Preset Smaa::preset_ = Smaa::OFF;

namespace {

const char* const kNames[5] = {"off", "low", "medium", "high", "ultra"};
const char* const kPresets[5] = {"", "SMAA_PRESET_LOW", "SMAA_PRESET_MEDIUM", "SMAA_PRESET_HIGH", "SMAA_PRESET_ULTRA"};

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
    int context = 0;  // OpenGl::contextNumber when they were made
    bool usable;
    Smaa::Preset built;  // the preset the programs are for (OFF: none)
    GLuint program[3];
    GLint metrics[3];
    GLuint texture[TEXTURES];
    GLuint framebuffer[2];  // EDGES, WEIGHTS
    GLuint vertexArray;
    int width, height;
} s;

GLuint shader(GLenum type, const char* prologue, const char* main) {
    GLuint sh = glCreateShader(type);
    const GLchar* parts[3] = {prologue, reinterpret_cast<const GLchar*>(kSmaaSource), main};
    glShaderSource(sh, 3, parts, nullptr);
    glCompileShader(sh);
    GLint ok = 0;
    glGetShaderiv(sh, GL_COMPILE_STATUS, &ok);
    if (ok) return sh;
    char log[1024] = "";
    glGetShaderInfoLog(sh, sizeof log, nullptr, log);
    std::fprintf(stderr, "platform: SMAA shader: %s\n", log);
    glDeleteShader(sh);
    return 0;
}

bool buildPrograms(Smaa::Preset preset) {
    for (int i = 0; i < 3; i++) {
        if (s.program[i]) glDeleteProgram(s.program[i]);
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
            if (v) glDeleteShader(v);
            return false;
        }
        GLuint p = s.program[i] = glCreateProgram();
        glAttachShader(p, v);
        glAttachShader(p, f);
        glLinkProgram(p);
        glDeleteShader(v);
        glDeleteShader(f);
        GLint ok = 0;
        glGetProgramiv(p, GL_LINK_STATUS, &ok);
        if (!ok) {
            char log[1024] = "";
            glGetProgramInfoLog(p, sizeof log, nullptr, log);
            std::fprintf(stderr, "platform: SMAA program: %s\n", log);
            return false;
        }
        glUseProgram(p);
        s.metrics[i] = glGetUniformLocation(p, "u_metrics");
        static const char* const units[3] = {"u_tex0", "u_tex1", "u_tex2"};
        for (int k = 0; k < 3; k++) {
            GLint at = glGetUniformLocation(p, units[k]);
            if (at != -1) glUniform1i(at, k);
        }
    }
    s.built = preset;
    return true;
}

void image(int texture, GLint internal, int width, int height, GLenum format, const void* pixels) {
    glBindTexture(GL_TEXTURE_2D, s.texture[texture]);
    glTexImage2D(GL_TEXTURE_2D, 0, internal, width, height, 0, format, GL_UNSIGNED_BYTE, pixels);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 0);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
}

// Meets a new context. False, for good in this context, when it can't have the passes.
bool prepare() {
    if (s.context != OpenGl::contextNumber()) {
        s = Objects();
        s.context = OpenGl::contextNumber();
        s.usable = OpenGl::version() >= 33;
        if (!s.usable) std::fprintf(stderr, "platform: no SMAA: it needs OpenGL 3.3\n");
    }
    return s.usable;
}

// The programs, lookup textures and buffers for this preset and size.
bool build(Smaa::Preset preset, int width, int height) {
    if (s.built != preset && !buildPrograms(preset)) return false;
    if (!s.vertexArray) {
        glGenVertexArrays(1, &s.vertexArray);
        glGenTextures(TEXTURES, s.texture);
        glGenFramebuffers(2, s.framebuffer);
        image(AREA, GL_RG8, AREATEX_WIDTH, AREATEX_HEIGHT, GL_RG, areaTexBytes);
        image(SEARCH, GL_R8, SEARCHTEX_WIDTH, SEARCHTEX_HEIGHT, GL_RED, searchTexBytes);
    }
    if (s.width == width && s.height == height) return true;
    image(COLOUR, GL_RGBA8, width, height, GL_RGBA, nullptr);
    image(EDGES, GL_RG8, width, height, GL_RG, nullptr);
    image(WEIGHTS, GL_RGBA8, width, height, GL_RGBA, nullptr);
    for (int i = 0; i < 2; i++) {
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, s.framebuffer[i]);
        glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, s.texture[EDGES + i], 0);
        if (glCheckFramebufferStatus(GL_DRAW_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
            std::fprintf(stderr, "platform: no SMAA: framebuffer incomplete\n");
            return false;
        }
    }
    s.width = width;
    s.height = height;
    return true;
}

void bind(int unit, int texture) {
    glActiveTexture(GL_TEXTURE0 + unit);
    glBindTexture(GL_TEXTURE_2D, s.texture[texture]);
}

void pass(int program) {
    glUseProgram(s.program[program]);
    glUniform4f(s.metrics[program], 1.0f / s.width, 1.0f / s.height, (GLfloat)s.width, (GLfloat)s.height);
    glDrawArrays(GL_TRIANGLES, 0, 3);
}

GLint current(GLenum what) {
    GLint v = 0;
    glGetIntegerv(what, &v);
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

bool Smaa::supported() { return prepare(); }

const char* Smaa::name(Preset preset) { return kNames[preset]; }

void Smaa::apply(int x, int y, int width, int height) {
    if (preset_ == OFF || width <= 0 || height <= 0 || !prepare()) return;
    const GLint program = current(GL_CURRENT_PROGRAM), vertexArray = current(GL_VERTEX_ARRAY_BINDING);
    const GLint drawTo = current(GL_DRAW_FRAMEBUFFER_BINDING), readFrom = current(GL_READ_FRAMEBUFFER_BINDING);
    const GLint unpack = current(GL_PIXEL_UNPACK_BUFFER_BINDING);
    glPushAttrib(GL_ALL_ATTRIB_BITS);  // with every unit's texture bindings
    glPushClientAttrib(GL_CLIENT_PIXEL_STORE_BIT);
    glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
    glPixelStorei(GL_UNPACK_SKIP_ROWS, 0);
    glPixelStorei(GL_UNPACK_SKIP_PIXELS, 0);
    glActiveTexture(GL_TEXTURE0);

    if (build(preset_, width, height)) {
        // the fixed function's tests still apply to a GLSL program's fragments
        static const GLenum off[] = {GL_ALPHA_TEST, GL_BLEND, GL_CULL_FACE, GL_DEPTH_TEST, GL_SCISSOR_TEST, GL_STENCIL_TEST,
                                     GL_COLOR_LOGIC_OP, GL_POLYGON_STIPPLE};
        for (GLenum cap : off) glDisable(cap);
        for (int i = 0; i < 6; i++) glDisable(GL_CLIP_PLANE0 + i);
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
        glBindVertexArray(s.vertexArray);

        // the picture so far; a multisampled window's is resolved by the copy
        bind(0, COLOUR);
        glCopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, x, y, width, height);

        // edges from the picture's luma, then blending weights; both discard, so clear first
        glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
        glViewport(0, 0, width, height);
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, s.framebuffer[0]);
        glClear(GL_COLOR_BUFFER_BIT);
        pass(0);
        bind(0, EDGES);
        bind(1, AREA);
        bind(2, SEARCH);
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, s.framebuffer[1]);
        glClear(GL_COLOR_BUFFER_BIT);
        pass(1);

        // each pixel blended with its neighbours by the weights, over the rectangle it came from
        bind(0, COLOUR);
        bind(1, WEIGHTS);
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, (GLuint)drawTo);
        glViewport(x, y, width, height);
        pass(2);
    } else {
        s.usable = false;
    }

    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, (GLuint)drawTo);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, (GLuint)readFrom);
    glBindVertexArray((GLuint)vertexArray);
    glUseProgram((GLuint)program);
    glPopClientAttrib();
    glBindBuffer(GL_PIXEL_UNPACK_BUFFER, (GLuint)unpack);
    glPopAttrib();
}

} // namespace platform
