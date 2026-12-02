// rt4/ParticleSystem.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/ParticleSystem.h"

#include "rt4/Buffer.h"
#include "rt4/GlRenderer.h"
#include "rt4/ParticleNode.h"
#include "rt4/SecondaryHashTable.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- ParticleSystem --------------------------------------------------------

ParticleSystem::ParticleSystem() {
}

ParticleSystem::~ParticleSystem() {
}

// client!ga.a ()V
void ParticleSystem::load() {
    RT4_NOT_PORTED("ParticleSystem.load()");
    /* Java:
    {
        GL2 gl = GlRenderer.gl;
        if (gl.isExtensionAvailable("GL_ARB_point_parameters")) {
            float[] coefficients = new float[]{1.0F, 0.0F, 5.0E-4F};
            gl.glPointParameterfv(GL2.GL_POINT_DISTANCE_ATTENUATION, coefficients, 0);
            FloatBuffer buffer = FloatBuffer.allocate(1);
            gl.glGetFloatv(GL2.GL_POINT_SIZE_MAX, buffer);
            float pointSizeMax = buffer.get(0);
            if (pointSizeMax > 1024.0F) {
                pointSizeMax = 1024.0F;
            }
            gl.glPointParameterf(GL2.GL_POINT_SIZE_MIN, 1.0F);
            gl.glPointParameterf(GL2.GL_POINT_SIZE_MAX, pointSizeMax);
        }
        if (gl.isExtensionAvailable("GL_ARB_point_sprite")) {
        }
    }
    */
}

// client!ga.b ()V
void ParticleSystem::quit() {
}

// client!ga.d ()V
void ParticleSystem::update() {
}

// static initializers, in Java's textual order
void ParticleSystem::clinit() {
    {
        jvm::jnew<SecondaryHashTable>(8);
        jvm::jnew<Buffer>(131056);
    }
}


} // namespace rt4
