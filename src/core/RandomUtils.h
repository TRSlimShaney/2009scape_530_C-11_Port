#ifndef RT4_RANDOMUTILS_H
#define RT4_RANDOMUTILS_H

#include "core/Random.h"

namespace rt4 {

// A random number from 0 up to the bound, but by another method than Random::nextInt(bound): the
// cache's textures are made with this one.
int nextTextureInt(Random& random, int bound);

} // namespace rt4

#endif
