#include <cstring>
#include <memory>
#include <vector>

#include "core/Arithmetic.h"
#include "client/Client.h"
#include "graphics/GlRenderer.h"
#include "graphics/Material.h"
#include "graphics/ops/PerlinNoiseOp.h"

namespace rt4 {

namespace {

// Moves the texture's coordinates about by the noise, by where in the world the vertex is.
const char* const VERTEX_PROGRAM =
    "!!ARBvp1.0\n"
    "ATTRIB  iPos         = vertex.position;\n"
    "ATTRIB  iColour      = vertex.color;\n"
    "OUTPUT  oPos         = result.position;\n"
    "OUTPUT  oColour      = result.color;\n"
    "OUTPUT  oTexCoord0   = result.texcoord[0];\n"
    "OUTPUT  oTexCoord1   = result.texcoord[1];\n"
    "OUTPUT  oFogCoord    = result.fogcoord;\n"
    "PARAM   time         = program.local[65];\n"
    "PARAM   turbulence   = program.local[64];\n"
    "PARAM   lightAmbient = program.local[66]; \n"
    "PARAM   pMatrix[4]   = { state.matrix.projection };\n"
    "PARAM   mvMatrix[4]  = { state.matrix.modelview };\n"
    "PARAM   ivMatrix[4]  = { state.matrix.texture[1] };\n"
    "PARAM   fNoise[64]   = { program.local[0..63] };\n"
    "TEMP    noise, clipPos, viewPos, worldPos;\n"
    "ADDRESS noiseAddr;\n"
    "DP4   viewPos.x, mvMatrix[0], iPos;\n"
    "DP4   viewPos.y, mvMatrix[1], iPos;\n"
    "DP4   viewPos.z, mvMatrix[2], iPos;\n"
    "DP4   viewPos.w, mvMatrix[3], iPos;\n"
    "DP4   worldPos.x, ivMatrix[0], viewPos;\n"
    "DP4   worldPos.y, ivMatrix[1], viewPos;\n"
    "DP4   worldPos.z, ivMatrix[2], viewPos;\n"
    "DP4   worldPos.w, ivMatrix[3], viewPos;\n"
    "ADD   noise.x, worldPos.x, worldPos.z;SUB   noise.y, worldPos.z, worldPos.x;MUL   noise, noise, 0.0001220703125;\n"
    "FRC   noise, noise;\n"
    "MUL   noise, noise, 64;\n"
    "ARL   noiseAddr.x, noise.x;\n"
    "MOV   noise.x, fNoise[noiseAddr.x].x;\n"
    "ARL   noiseAddr.x, noise.y;\n"
    "MOV   noise.y, fNoise[noiseAddr.x].y;\n"
    "MUL   noise, noise, turbulence.x;\n"
    "MAD   oTexCoord0, worldPos.xzww, 0.0078125, noise;\n"
    "MOV   oTexCoord0.w, 1;\n"
    "MUL   oTexCoord1.xy, worldPos.xzww, 0.0009765625;\n"
    "MOV   oTexCoord1.zw, time.xxxw;\n"
    "DP4   clipPos.x, pMatrix[0], viewPos;\n"
    "DP4   clipPos.y, pMatrix[1], viewPos;\n"
    "DP4   clipPos.z, pMatrix[2], viewPos;\n"
    "DP4   clipPos.w, pMatrix[3], viewPos;\n"
    "MUL   oColour.xyz, iColour, lightAmbient;\n"
    "MOV   oColour.w, 1;\n"
    "MOV   oFogCoord.x, clipPos.z;\n"
    "MOV   oPos, clipPos; \n"
    "END";

// The program's parameters, after the 64 of noise
enum { TURBULENCE = 64, TIME, LIGHT };

void setParameter(int parameter, float x, float y, float z, float w) { glProgramLocalParameter4fARB(GL_VERTEX_PROGRAM_ARB, parameter, x, y, z, w); }

// Lava and the like: a texture that wobbles, with noise over it
class LiquidMaterial : public Material {
public:
    explicit LiquidMaterial(Client& client) : Material(client), program_(newProgram()), lists_([this] { beginList(); }, [this] { endList(client_); }) {
        makeNoise();
        glBindProgramARB(GL_VERTEX_PROGRAM_ARB, program_);
        glProgramStringARB(GL_VERTEX_PROGRAM_ARB, GL_PROGRAM_FORMAT_ASCII_ARB, (GLsizei)std::strlen(VERTEX_PROGRAM), VERTEX_PROGRAM);
    }

    void begin() override {
        lists_.begin();
        glActiveTexture(GL_TEXTURE1);
        glMatrixMode(GL_TEXTURE);
        // The camera's view the other way round
        glTranslatef(client_.materialState.cameraX, client_.materialState.cameraHeight, client_.materialState.cameraY);
        glRotatef(-(client_.materialState.cameraYaw * 360.0f) / 2048.0f, 0.0f, 1.0f, 0.0f);
        glRotatef(-(client_.materialState.cameraPitch * 360.0f) / 2048.0f, 1.0f, 0.0f, 0.0f);
        glRotatef(-180.0f, 1.0f, 0.0f, 0.0f);
        glMatrixMode(GL_MODELVIEW);
        const int time = client_.gl.animationClock;
        if (!client_.materialState.hasNoiseDepth) glBindTexture(GL_TEXTURE_2D, client_.materialState.ridges.pictures[truncToInt((float)(time * 64) * 0.005f) % 64]);
        glActiveTexture(GL_TEXTURE0);
        if (time_ == time) return;
        time_ = time;
        const float* const row = &noise_[(time & 0xFF) * 64 * 4];
        for (int i = 0; i < 64; i++) glProgramLocalParameter4fvARB(GL_VERTEX_PROGRAM_ARB, i, row + i * 4);
        setParameter(TIME, client_.materialState.hasNoiseDepth ? (float)time * 0.005f : 0.0f, 0.0f, 0.0f, 1.0f);
    }

    void end() override { lists_.end(); }

    // 1, 2, 3: how much it wobbles; 0x40: bright whatever the light is; 0x80: no noise over it
    void setArgument(int argument) override {
        const GLenum target = client_.materialState.hasNoiseDepth ? GL_TEXTURE_3D : GL_TEXTURE_2D;
        glActiveTexture(GL_TEXTURE1);
        if ((argument & 0x80) == 0) glEnable(target);
        else glDisable(target);
        glActiveTexture(GL_TEXTURE0);
        GLfloat light[4] = {1.0f, 1.0f, 1.0f, 1.0f};
        if ((argument & 0x40) == 0) glGetFloatv(GL_LIGHT_MODEL_AMBIENT, light);
        glProgramLocalParameter4fvARB(GL_VERTEX_PROGRAM_ARB, LIGHT, light);
        const int turbulence = argument & 0x3;
        setParameter(TURBULENCE, turbulence == 2 ? 0.05f : turbulence == 3 ? 0.1f : 0.025f, 1.0f, 1.0f, 1.0f);
    }

private:
    static GLuint newProgram() {
        GLuint program = 0;
        glGenProgramsARB(1, &program);
        return program;
    }

    void beginList() const {
        glActiveTexture(GL_TEXTURE1);
        if (client_.materialState.hasNoiseDepth) glBindTexture(GL_TEXTURE_3D, client_.materialState.ridges.volume);
        texEnv(GL_COMBINE_RGB, GL_ADD);
        texEnv(GL_COMBINE_ALPHA, GL_REPLACE);
        texEnv(GL_SOURCE0_ALPHA, GL_PREVIOUS);
        glActiveTexture(GL_TEXTURE0);
        glBindProgramARB(GL_VERTEX_PROGRAM_ARB, program_);
        glEnable(GL_VERTEX_PROGRAM_ARB);
    }

    static void endList(Client& client) {
        glActiveTexture(GL_TEXTURE1);
        glMatrixMode(GL_TEXTURE);
        glLoadIdentity();
        glMatrixMode(GL_MODELVIEW);
        texEnv(GL_COMBINE_RGB, GL_MODULATE);
        texEnv(GL_COMBINE_ALPHA, GL_MODULATE);
        texEnv(GL_SOURCE0_ALPHA, GL_TEXTURE);
        glDisable(client.materialState.hasNoiseDepth ? GL_TEXTURE_3D : GL_TEXTURE_2D);
        glActiveTexture(GL_TEXTURE0);
        glBindProgramARB(GL_VERTEX_PROGRAM_ARB, 0);
        glDisable(GL_VERTEX_PROGRAM_ARB);
        glDisable(GL_FRAGMENT_PROGRAM_ARB);
    }

    void makeNoise() {
        PerlinNoiseOp noise;
        noise.persistence = truncToInt(0.4f * 4096.0f);
        noise.octaveCount = 3;
        noise.frequencyX = 8;
        noise.frequencyY = 4;
        noise.aroundMiddle = false;
        noise.prepare();
        const TextureSize size(64, 256);
        for (int y = 0; y < size.height; y++) {
            std::vector<int> row(size.width);
            noise.drawRow(size, y, row.data());
            for (int value : row) {
                const float scaled = (float)value / 4096.0f;
                noise_.insert(noise_.end(), {scaled, scaled, 1.0f, 1.0f});
            }
        }
    }

    const GLuint program_;
    const MaterialLists lists_;
    std::vector<float> noise_;  // for each of 256 moments, the program's 64
    int time_ = -1;             // of the noise the program has
};

// Without programs a liquid is an ordinary texture.
class PlainLiquidMaterial : public Material {
public:
    explicit PlainLiquidMaterial(Client& client) : Material(client) {}

    void begin() override {}
    void end() override {}
};

} // namespace

std::unique_ptr<Material> makeLiquidMaterial(Client& client) {
    if (!client.gl.arbVertexProgramSupported) return std::unique_ptr<Material>(new PlainLiquidMaterial(client));
    return std::unique_ptr<Material>(new LiquidMaterial(client));
}

} // namespace rt4
