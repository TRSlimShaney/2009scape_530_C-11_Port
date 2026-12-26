#include "graphics/LiquidMaterialRenderer.h"

#include <cstring>

#include "graphics/GlRenderer.h"
#include "graphics/MaterialManager.h"
#include "graphics/MaterialRenderer.h"
#include "graphics/ops/PerlinNoiseOp.h"
#include "platform/OpenGL.h"

namespace rt4 {

// Moves the texture's coordinates about by the noise, by where in the world the vertex is.
static const char* const VERTEX_PROGRAM =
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

static Array<Array<int>> generateNoiseTable();

LiquidMaterialRenderer::LiquidMaterialRenderer() {
    if (!GlRenderer::arbVertexProgramSupported || GlRenderer::maxTextureUnits < 2) return;
    GLuint program = 0;
    glGenProgramsARB(1, &program);
    vertexProgramId = (int)program;
    const Array<Array<int>> tableX = generateNoiseTable(), tableY = generateNoiseTable();
    noise.reserve(256 * 64 * 4);
    for (int row = 0; row < 256; row++) {
        for (int column = 0; column < 64; column++) {
            for (float value : {(float)tableX[row][column] / 4096.0f, (float)tableY[row][column] / 4096.0f, 1.0f, 1.0f}) noise.push_back(value);
        }
    }
    initDisplayLists();
    glBindProgramARB(GL_VERTEX_PROGRAM_ARB, vertexProgramId);
    glProgramStringARB(GL_VERTEX_PROGRAM_ARB, GL_PROGRAM_FORMAT_ASCII_ARB, (GLsizei)std::strlen(VERTEX_PROGRAM), VERTEX_PROGRAM);
}

static Array<Array<int>> generateNoiseTable() {
    Array<Array<int>> table = newArray2D<int>(256, 64);
    PerlinNoiseOp noise;
    noise.persistence = truncToInt(0.4f * 4096.0f);
    noise.octaveCount = 3;
    noise.frequencyX = 8;
    noise.frequencyY = 4;
    noise.aroundMiddle = false;
    noise.prepare();
    const TextureSize size(64, 256);
    for (int row = 0; row < size.height; row++) noise.drawRow(size, row, table[row].data());
    return table;
}

void LiquidMaterialRenderer::unbind() {
    if (displayListId >= 0) {
        glCallList(displayListId + 1);
    }
}

int LiquidMaterialRenderer::getFlags() {
    return 0;
}

void LiquidMaterialRenderer::bind() {
    if (displayListId < 0) {
        return;
    }
    glCallList(displayListId);
    glActiveTexture(GL_TEXTURE1);
    glMatrixMode(GL_TEXTURE);
    glTranslatef((float)MaterialManager::cameraRenderX, (float)MaterialManager::cameraRenderZ, (float)MaterialManager::cameraRenderY);
    glRotatef(-((float)MaterialManager::cameraYaw * 360.0f) / 2048.0f, 0.0f, 1.0f, 0.0f);
    glRotatef(-((float)MaterialManager::cameraPitch * 360.0f) / 2048.0f, 1.0f, 0.0f, 0.0f);
    glRotatef(-180.0f, 1.0f, 0.0f, 0.0f);
    glMatrixMode(GL_MODELVIEW);
    if (!MaterialManager::allows3DTextureMapping) {
        glBindTexture(GL_TEXTURE_2D, MaterialManager::noise2DTextures[truncToInt((float)(GlRenderer::animationClock * 64) * 0.005f) % 64]);
    }
    glActiveTexture(GL_TEXTURE0);
    if (lastNoiseUpdateClock == GlRenderer::animationClock) {
        return;
    }
    const float* const row = noise.data() + (GlRenderer::animationClock & 0xFF) * 256;
    for (int i = 0; i < 64; i++) glProgramLocalParameter4fvARB(GL_VERTEX_PROGRAM_ARB, i, row + i * 4);
    if (MaterialManager::allows3DTextureMapping) {
        glProgramLocalParameter4fARB(GL_VERTEX_PROGRAM_ARB, 65, (float)GlRenderer::animationClock * 0.005f, 0.0f, 0.0f, 1.0f);
    } else {
        glProgramLocalParameter4fARB(GL_VERTEX_PROGRAM_ARB, 65, 0.0f, 0.0f, 0.0f, 1.0f);
    }
    lastNoiseUpdateClock = GlRenderer::animationClock;
}

void LiquidMaterialRenderer::initDisplayLists() {
    displayListId = glGenLists(2);
    glNewList(displayListId, GL_COMPILE);
    glActiveTexture(GL_TEXTURE1);
    if (MaterialManager::allows3DTextureMapping) {
        glBindTexture(GL_TEXTURE_3D, MaterialManager::texture3D);
    }
    glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_RGB, GL_ADD);
    glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_ALPHA, GL_REPLACE);
    glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE0_ALPHA, GL_PREVIOUS);
    glActiveTexture(GL_TEXTURE0);
    glBindProgramARB(GL_VERTEX_PROGRAM_ARB, vertexProgramId);
    glEnable(GL_VERTEX_PROGRAM_ARB);
    glEndList();
    glNewList(displayListId + 1, GL_COMPILE);
    glActiveTexture(GL_TEXTURE1);
    glMatrixMode(GL_TEXTURE);
    glLoadIdentity();
    glMatrixMode(GL_MODELVIEW);
    glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_RGB, GL_MODULATE);
    glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_ALPHA, GL_MODULATE);
    glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE0_ALPHA, GL_TEXTURE);
    glDisable(MaterialManager::allows3DTextureMapping ? GL_TEXTURE_3D : GL_TEXTURE_2D);
    glActiveTexture(GL_TEXTURE0);
    glBindProgramARB(GL_VERTEX_PROGRAM_ARB, 0);
    glDisable(GL_VERTEX_PROGRAM_ARB);
    glDisable(GL_FRAGMENT_PROGRAM_ARB);
    glEndList();
}

void LiquidMaterialRenderer::setArgument(int flags) {
    if (displayListId < 0) {
        return;
    }
    glActiveTexture(GL_TEXTURE1);
    if ((flags & 0x80) == 0) {
        glEnable(MaterialManager::allows3DTextureMapping ? GL_TEXTURE_3D : GL_TEXTURE_2D);
    } else {
        glDisable(MaterialManager::allows3DTextureMapping ? GL_TEXTURE_3D : GL_TEXTURE_2D);
    }
    glActiveTexture(GL_TEXTURE0);
    if ((flags & 0x40) == 0) {
        GLfloat ambient[4];
        glGetFloatv(GL_LIGHT_MODEL_AMBIENT, ambient);
        glProgramLocalParameter4fvARB(GL_VERTEX_PROGRAM_ARB, 66, ambient);
    } else {
        glProgramLocalParameter4fARB(GL_VERTEX_PROGRAM_ARB, 66, 1.0f, 1.0f, 1.0f, 1.0f);
    }
    int turbulence = flags & 0x3;
    if (turbulence == 2) {
        glProgramLocalParameter4fARB(GL_VERTEX_PROGRAM_ARB, 64, 0.05f, 1.0f, 1.0f, 1.0f);
    } else if (turbulence == 3) {
        glProgramLocalParameter4fARB(GL_VERTEX_PROGRAM_ARB, 64, 0.1f, 1.0f, 1.0f, 1.0f);
    } else {
        glProgramLocalParameter4fARB(GL_VERTEX_PROGRAM_ARB, 64, 0.025f, 1.0f, 1.0f, 1.0f);
    }
}

} // namespace rt4
