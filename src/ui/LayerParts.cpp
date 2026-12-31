#include "ui/LayerParts.h"

namespace rt4 {

void LayerParts::link(const Components& all) {
    const auto layerOf = [&all](const Component& c) -> Component* {
        const int index = c.layer & 0xFFFF;
        Component* const layer = c.layer != -1 && index < all.length() ? all[index].get() : nullptr;
        return layer != nullptr && layer->id == c.layer ? layer : nullptr;
    };
    for (const Ref<Component>& component : all) if (component != nullptr) component->firstInside = component->nextBeside = Component::NONE;
    for (int i = all.length() - 1; i >= 0; i--) {
        Component* const component = all[i].get();
        Component* const layer = component == nullptr ? nullptr : layerOf(*component);
        if (layer == nullptr) continue;
        component->nextBeside = layer->firstInside;
        layer->firstInside = (uint16_t)i;
    }
}

int LayerParts::first() const {
    const int index = layer_ & 0xFFFF;
    if (layer_ == -1 || index >= all_.length()) return find(0);
    const Component* const layer = all_[index].get();
    // Those that scripts made have the number of their layer, and are in a list of their own.
    if (layer == nullptr || layer->id != layer_ || layer->childId != -1) return find(0);
    return check(layer->firstInside, 0);
}

int LayerParts::after(int index) const {
    const Component* const component = index < all_.length() ? all_[index].get() : nullptr;
    if (layer_ == -1 || component == nullptr || component->layer != layer_ || component->childId != -1) return find(index + 1);
    return check(component->nextBeside, index + 1);
}

int LayerParts::find(int from) const {
    for (int i = from; i < all_.length(); i++) if (all_[i] != nullptr && all_[i]->layer == layer_) return i;
    return -1;
}

int LayerParts::check(int next, int from) const {
    if (next == Component::NONE) return -1;
    const bool isRight = next >= from && next < all_.length() && all_[next] != nullptr && all_[next]->layer == layer_;
    return isRight ? next : find(from);
}

} // namespace rt4
