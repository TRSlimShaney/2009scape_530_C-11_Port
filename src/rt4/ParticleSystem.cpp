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

ParticleSystem::ParticleSystem() {
}

ParticleSystem::~ParticleSystem() {
}

void ParticleSystem::load() {
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    if (gl->isExtensionAvailable(jvm::String("GL_ARB_point_parameters"))) {
        jvm::JArray<float> coefficients = jvm::JArray<float>{1.0f, 0.0f, 5.0E-4f};
        gl->glPointParameterfv(33065, coefficients, 0);
        jvm::Ref<jext::java_nio_FloatBuffer> buffer = jext::java_nio_FloatBuffer::allocate(1);
        gl->glGetFloatv(33063, buffer);
        float pointSizeMax = buffer->get(0);
        if (pointSizeMax > 1024.0f) {
            pointSizeMax = 1024.0f;
        }
        gl->glPointParameterf(33062, 1.0f);
        gl->glPointParameterf(33063, pointSizeMax);
    }
    if (gl->isExtensionAvailable(jvm::String("GL_ARB_point_sprite"))) {
    }
}

void ParticleSystem::quit() {
}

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
