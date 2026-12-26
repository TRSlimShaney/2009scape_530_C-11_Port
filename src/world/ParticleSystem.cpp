#include "world/ParticleSystem.h"

#include "core/Buffer.h"
#include "graphics/GlRenderer.h"
#include "world/ParticleNode.h"
#include "platform/OpenGL.h"

namespace rt4 {

void ParticleSystem::load() {
    if (platform::OpenGl::hasExtension("GL_ARB_point_parameters")) {
        const float coefficients[] = {1.0f, 0.0f, 5.0E-4f};
        glPointParameterfv(GL_POINT_DISTANCE_ATTENUATION, coefficients);
        float pointSizeMax = 0.0f;
        glGetFloatv(GL_POINT_SIZE_MAX, &pointSizeMax);
        if (pointSizeMax > 1024.0f) {
            pointSizeMax = 1024.0f;
        }
        glPointParameterf(GL_POINT_SIZE_MIN, 1.0f);
        glPointParameterf(GL_POINT_SIZE_MAX, pointSizeMax);
    }
}

void ParticleSystem::quit() {
}

void ParticleSystem::update() {
}

void ParticleSystem::clinit() {
    {
        makeRef<Buffer>(131056);
    }
}

} // namespace rt4
