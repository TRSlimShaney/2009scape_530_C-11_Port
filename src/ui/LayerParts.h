#ifndef RT4_LAYERPARTS_H
#define RT4_LAYERPARTS_H

#include "core/Array.h"
#include "ui/Component.h"

namespace rt4 {

// The components of a list that are in a layer, or with -1 in none, in their order:
//   for (int i = parts.first(); i != -1; i = parts.after(i))
// Not in the original, which looks through all of an interface for each layer. Here each knows the next one in its layer.
// That may change on the way, as when a key closes the interface; then this looks for the next one, too.
class LayerParts {
public:
    typedef Array<Ref<Component>> Components;

    LayerParts(const Components& all, int layer) : all_(all), layer_(layer) {}

    static void link(const Components& all);  // of an interface that was loaded

    int first() const;
    int after(int index) const;

private:
    const Components all_;
    const int layer_;

    int find(int from) const;
    int check(int next, int from) const;
};

} // namespace rt4

#endif
