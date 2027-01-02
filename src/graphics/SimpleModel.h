// Not in the original: a model without the triangles that would hardly be missed, for a console (SimpleModels).
#ifndef RT4_SIMPLEMODEL_H
#define RT4_SIMPLEMODEL_H

#include <memory>

#include "core/Object.h"

namespace rt4 {

class RawModel;

namespace SimpleModel {

// A copy with about this many of its triangles, or more if it would lose its shape. It moves as the model does: each vertex is
// one of the model's, and belongs to the same bone.
Ref<RawModel> make(const RawModel& model, int percent);

// CLOSE_BY looks the same from close by: eyes, buttons and whatever else has a color of its own stay as they are. FAR_AWAY leaves
// out what is smaller than a pixel from where it is used (PathingEntity::isFarAway).
// SCENERY is as CLOSE_BY, and where its surface ends nothing moves, as something else may go on there.
// DECORATION is for what lies on the ground or grows there, a few pixels high: the blades of grass stay, but don't bend any more.
enum Detail { CLOSE_BY, FAR_AWAY, SCENERY, DECORATION };
Ref<RawModel> make(const RawModel& model, Detail detail);

// The same as the second, but a little at a time.
class Maker {
public:
    Maker(const Ref<RawModel>& model, Detail detail);
    ~Maker();

    bool work(int most);  // merges at most that many vertices; whether it is done
    const RawModel& whole() const { return *model_; }
    Ref<RawModel> result() const;

private:
    struct Hidden;
    const Ref<RawModel> model_;
    const std::unique_ptr<Hidden> hidden_;
};

} // namespace SimpleModel
} // namespace rt4

#endif
