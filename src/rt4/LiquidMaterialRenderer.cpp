#include "rt4/LiquidMaterialRenderer.h"

#include "rt4/Buffer.h"
#include "rt4/GlRenderer.h"
#include "rt4/MaterialManager.h"
#include "rt4/MaterialRenderer.h"
#include "rt4/Texture.h"
#include "rt4/TextureOpPerlinNoise.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

jvm::JArray<float> LiquidMaterialRenderer::ambientLightTemp;

LiquidMaterialRenderer::LiquidMaterialRenderer() {
    if (displayListId < 0 && (GlRenderer::arbVertexProgramSupported && GlRenderer::maxTextureUnits >= 2)) {
        jvm::JArray<int> programIds = jvm::JArray<int>(1);
        jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
        gl->glGenProgramsARB(1, programIds, 0);
        vertexProgramId = programIds[0];
        jvm::JArray<jvm::JArray<int> > noiseTableX = generateNoiseTable(0.4f);
        jvm::JArray<jvm::JArray<int> > noiseTableY = generateNoiseTable(0.4f);
        jvm::Ref<Buffer> buf = jvm::jnew<Buffer>(262144);
        for (int row = 0; row < 256; row++) {
            jvm::JArray<int> rowX = noiseTableX[row];
            jvm::JArray<int> rowY = noiseTableY[row];
            for (int col = 0; col < 64; col++) {
                if (GlRenderer::bigEndian) {
                    buf->pFloat((float)rowX[col] / 4096.0f);
                    buf->pFloat((float)rowY[col] / 4096.0f);
                    buf->pFloat(1.0f);
                    buf->pFloat(1.0f);
                } else {
                    buf->gFloat((float)rowX[col] / 4096.0f);
                    buf->gFloat((float)rowY[col] / 4096.0f);
                    buf->gFloat(1.0f);
                    buf->gFloat(1.0f);
                }
            }
        }
        jvm::Ref<jext::java_nio_ByteBuffer> byteBuf = [&]() -> jvm::Ref<jext::java_nio_ByteBuffer> { jvm::Ref<jext::java_nio_ByteBuffer> seq1 = jext::java_nio_ByteBuffer::allocateDirect(buf->offset); return seq1->order(jext::java_nio_ByteOrder::nativeOrder()); }();
        byteBuf->put(buf->data, 0, buf->offset);
        byteBuf->flip();
        noiseBuffer = byteBuf->asFloatBuffer()->asReadOnlyBuffer();
        initDisplayLists();
        uploadVertexProgram();
    }
}

LiquidMaterialRenderer::~LiquidMaterialRenderer() {
}

jvm::JArray<jvm::JArray<int> > LiquidMaterialRenderer::generateNoiseTable(float persistence) {
    jvm::JArray<jvm::JArray<int> > table = jvm::newArray2D<int>(256, 64);
    jvm::Ref<TextureOpPerlinNoise> perlinNoise = jvm::jnew<TextureOpPerlinNoise>();
    perlinNoise->persistence = jvm::f2i((persistence * 4096.0f));
    perlinNoise->octaveCount = 3;
    perlinNoise->frequencyY = 4;
    perlinNoise->normalizeOutput = false;
    perlinNoise->frequencyX = 8;
    perlinNoise->postDecode();
    Texture::setSize(256, 64);
    for (int row = 0; row < 256; row++) {
        perlinNoise->getNoiseRow(row, table[row]);
    }
    return table;
}

void LiquidMaterialRenderer::unbind() {
    if (displayListId >= 0) {
        jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
        gl->glCallList(displayListId + 1);
    }
}

int LiquidMaterialRenderer::getFlags() {
    return 0;
}

void LiquidMaterialRenderer::bind() {
    if (displayListId < 0) {
        return;
    }
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    gl->glCallList(displayListId);
    gl->glActiveTexture(33985);
    gl->glMatrixMode(5890);
    gl->glTranslatef((float)MaterialManager::cameraRenderX, (float)MaterialManager::cameraRenderZ, (float)MaterialManager::cameraRenderY);
    gl->glRotatef(-((float)MaterialManager::cameraYaw * 360.0f) / 2048.0f, 0.0f, 1.0f, 0.0f);
    gl->glRotatef(-((float)MaterialManager::cameraPitch * 360.0f) / 2048.0f, 1.0f, 0.0f, 0.0f);
    gl->glRotatef(-180.0f, 1.0f, 0.0f, 0.0f);
    gl->glMatrixMode(5888);
    if (!MaterialManager::allows3DTextureMapping) {
        gl->glBindTexture(3553, MaterialManager::noise2DTextures[jvm::f2i(((float)(GlRenderer::animationClock * 64) * 0.005f)) % 64]);
    }
    gl->glActiveTexture(33984);
    if (lastNoiseUpdateClock == GlRenderer::animationClock) {
        return;
    }
    int bufOffset = (GlRenderer::animationClock & 0xFF) * 256;
    for (int i = 0; i < 64; i++) {
        noiseBuffer->position(bufOffset);
        gl->glProgramLocalParameter4fvARB(34336, i, noiseBuffer);
        bufOffset += 4;
    }
    if (MaterialManager::allows3DTextureMapping) {
        gl->glProgramLocalParameter4fARB(34336, 65, (float)GlRenderer::animationClock * 0.005f, 0.0f, 0.0f, 1.0f);
    } else {
        gl->glProgramLocalParameter4fARB(34336, 65, 0.0f, 0.0f, 0.0f, 1.0f);
    }
    lastNoiseUpdateClock = GlRenderer::animationClock;
}

void LiquidMaterialRenderer::initDisplayLists() {
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    displayListId = gl->glGenLists(2);
    gl->glNewList(displayListId, 4864);
    gl->glActiveTexture(33985);
    if (MaterialManager::allows3DTextureMapping) {
        gl->glBindTexture(32879, MaterialManager::texture3D);
    }
    gl->glTexEnvi(8960, 34161, 260);
    gl->glTexEnvi(8960, 34162, 7681);
    gl->glTexEnvi(8960, 34184, 34168);
    gl->glActiveTexture(33984);
    gl->glBindProgramARB(34336, vertexProgramId);
    gl->glEnable(34336);
    gl->glEndList();
    gl->glNewList(displayListId + 1, 4864);
    gl->glActiveTexture(33985);
    gl->glMatrixMode(5890);
    gl->glLoadIdentity();
    gl->glMatrixMode(5888);
    gl->glTexEnvi(8960, 34161, 8448);
    gl->glTexEnvi(8960, 34162, 8448);
    gl->glTexEnvi(8960, 34184, 5890);
    gl->glDisable(MaterialManager::allows3DTextureMapping ? 32879 : 3553);
    gl->glActiveTexture(33984);
    gl->glBindProgramARB(34336, 0);
    gl->glDisable(34336);
    gl->glDisable(34820);
    gl->glEndList();
}

void LiquidMaterialRenderer::uploadVertexProgram() {
    if (displayListId < 0) {
        return;
    }
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    jvm::JArray<int> errorPos = jvm::JArray<int>(1);
    gl->glBindProgramARB(34336, vertexProgramId);
    gl->glProgramStringARB(34336, 34933, jvm::length(jvm::String("!!ARBvp1.0\nATTRIB  iPos         = vertex.position;\nATTRIB  iColour      = vertex.color;\nOUTPUT  oPos         = result.position;\nOUTPUT  oColour      = result.color;\nOUTPUT  oTexCoord0   = result.texcoord[0];\nOUTPUT  oTexCoord1   = result.texcoord[1];\nOUTPUT  oFogCoord    = result.fogcoord;\nPARAM   time         = program.local[65];\nPARAM   turbulence   = program.local[64];\nPARAM   lightAmbient = program.local[66]; \nPARAM   pMatrix[4]   = { state.matrix.projection };\nPARAM   mvMatrix[4]  = { state.matrix.modelview };\nPARAM   ivMatrix[4]  = { state.matrix.texture[1] };\nPARAM   fNoise[64]   = { program.local[0..63] };\nTEMP    noise, clipPos, viewPos, worldPos;\nADDRESS noiseAddr;\nDP4   viewPos.x, mvMatrix[0], iPos;\nDP4   viewPos.y, mvMatrix[1], iPos;\nDP4   viewPos.z, mvMatrix[2], iPos;\nDP4   viewPos.w, mvMatrix[3], iPos;\nDP4   worldPos.x, ivMatrix[0], viewPos;\nDP4   worldPos.y, ivMatrix[1], viewPos;\nDP4   worldPos.z, ivMatrix[2], viewPos;\nDP4   worldPos.w, ivMatrix[3], viewPos;\nADD   noise.x, worldPos.x, worldPos.z;SUB   noise.y, worldPos.z, worldPos.x;MUL   noise, noise, 0.0001220703125;\nFRC   noise, noise;\nMUL   noise, noise, 64;\nARL   noiseAddr.x, noise.x;\nMOV   noise.x, fNoise[noiseAddr.x].x;\nARL   noiseAddr.x, noise.y;\nMOV   noise.y, fNoise[noiseAddr.x].y;\nMUL   noise, noise, turbulence.x;\nMAD   oTexCoord0, worldPos.xzww, 0.0078125, noise;\nMOV   oTexCoord0.w, 1;\nMUL   oTexCoord1.xy, worldPos.xzww, 0.0009765625;\nMOV   oTexCoord1.zw, time.xxxw;\nDP4   clipPos.x, pMatrix[0], viewPos;\nDP4   clipPos.y, pMatrix[1], viewPos;\nDP4   clipPos.z, pMatrix[2], viewPos;\nDP4   clipPos.w, pMatrix[3], viewPos;\nMUL   oColour.xyz, iColour, lightAmbient;\nMOV   oColour.w, 1;\nMOV   oFogCoord.x, clipPos.z;\nMOV   oPos, clipPos; \nEND")), jvm::String("!!ARBvp1.0\nATTRIB  iPos         = vertex.position;\nATTRIB  iColour      = vertex.color;\nOUTPUT  oPos         = result.position;\nOUTPUT  oColour      = result.color;\nOUTPUT  oTexCoord0   = result.texcoord[0];\nOUTPUT  oTexCoord1   = result.texcoord[1];\nOUTPUT  oFogCoord    = result.fogcoord;\nPARAM   time         = program.local[65];\nPARAM   turbulence   = program.local[64];\nPARAM   lightAmbient = program.local[66]; \nPARAM   pMatrix[4]   = { state.matrix.projection };\nPARAM   mvMatrix[4]  = { state.matrix.modelview };\nPARAM   ivMatrix[4]  = { state.matrix.texture[1] };\nPARAM   fNoise[64]   = { program.local[0..63] };\nTEMP    noise, clipPos, viewPos, worldPos;\nADDRESS noiseAddr;\nDP4   viewPos.x, mvMatrix[0], iPos;\nDP4   viewPos.y, mvMatrix[1], iPos;\nDP4   viewPos.z, mvMatrix[2], iPos;\nDP4   viewPos.w, mvMatrix[3], iPos;\nDP4   worldPos.x, ivMatrix[0], viewPos;\nDP4   worldPos.y, ivMatrix[1], viewPos;\nDP4   worldPos.z, ivMatrix[2], viewPos;\nDP4   worldPos.w, ivMatrix[3], viewPos;\nADD   noise.x, worldPos.x, worldPos.z;SUB   noise.y, worldPos.z, worldPos.x;MUL   noise, noise, 0.0001220703125;\nFRC   noise, noise;\nMUL   noise, noise, 64;\nARL   noiseAddr.x, noise.x;\nMOV   noise.x, fNoise[noiseAddr.x].x;\nARL   noiseAddr.x, noise.y;\nMOV   noise.y, fNoise[noiseAddr.x].y;\nMUL   noise, noise, turbulence.x;\nMAD   oTexCoord0, worldPos.xzww, 0.0078125, noise;\nMOV   oTexCoord0.w, 1;\nMUL   oTexCoord1.xy, worldPos.xzww, 0.0009765625;\nMOV   oTexCoord1.zw, time.xxxw;\nDP4   clipPos.x, pMatrix[0], viewPos;\nDP4   clipPos.y, pMatrix[1], viewPos;\nDP4   clipPos.z, pMatrix[2], viewPos;\nDP4   clipPos.w, pMatrix[3], viewPos;\nMUL   oColour.xyz, iColour, lightAmbient;\nMOV   oColour.w, 1;\nMOV   oFogCoord.x, clipPos.z;\nMOV   oPos, clipPos; \nEND"));
    gl->glGetIntegerv(34379, errorPos, 0);
    if (errorPos[0] != -1) {
        return;
    }
}

void LiquidMaterialRenderer::setArgument(int flags) {
    if (displayListId < 0) {
        return;
    }
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    gl->glActiveTexture(33985);
    if ((flags & 0x80) == 0) {
        gl->glEnable(MaterialManager::allows3DTextureMapping ? 32879 : 3553);
    } else {
        gl->glDisable(MaterialManager::allows3DTextureMapping ? 32879 : 3553);
    }
    gl->glActiveTexture(33984);
    if ((flags & 0x40) == 0) {
        gl->glGetFloatv(2899, ambientLightTemp, 0);
        gl->glProgramLocalParameter4fvARB(34336, 66, ambientLightTemp, 0);
    } else {
        gl->glProgramLocalParameter4fARB(34336, 66, 1.0f, 1.0f, 1.0f, 1.0f);
    }
    int turbulence = flags & 0x3;
    if (turbulence == 2) {
        gl->glProgramLocalParameter4fARB(34336, 64, 0.05f, 1.0f, 1.0f, 1.0f);
    } else if (turbulence == 3) {
        gl->glProgramLocalParameter4fARB(34336, 64, 0.1f, 1.0f, 1.0f, 1.0f);
    } else {
        gl->glProgramLocalParameter4fARB(34336, 64, 0.025f, 1.0f, 1.0f, 1.0f);
    }
}

// static initializers, in Java's textual order
void LiquidMaterialRenderer::clinit() {
    ambientLightTemp = jvm::JArray<float>(4);
}

} // namespace rt4
