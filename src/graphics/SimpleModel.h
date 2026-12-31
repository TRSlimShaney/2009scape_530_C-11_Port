// Not in the original: a model with fewer triangles, for a player who is so far away on a console that the others are smaller
// than a pixel.
#ifndef RT4_SIMPLEMODEL_H
#define RT4_SIMPLEMODEL_H

#include "core/Object.h"

namespace rt4 {

class RawModel;

namespace SimpleModel {

// A copy with about this many of its triangles, or more if it would lose its shape. It moves as the model does: each vertex is
// one of the model's, and belongs to the same bone.
Ref<RawModel> make(const RawModel& model, int percent);

} // namespace SimpleModel
} // namespace rt4

#endif
