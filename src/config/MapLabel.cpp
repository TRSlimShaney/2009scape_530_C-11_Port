#include "config/MapLabel.h"

#include "cache/Js5.h"
#include "core/Buffer.h"

namespace rt4 {

std::vector<MapLabel> MapLabel::load(const Text& group, Js5& archive) {
    std::vector<MapLabel> labels;
    const int id = archive.getGroupId(group);
    if (id == -1) return labels;
    for (int file : archive.getFileIds(id)) {
        Buffer data(archive.fetchFile(id, file));
        MapLabel label;
        label.name = data.gjstr();
        label.flags = data.g1();
        label.x = data.g2();
        label.y = data.g2();
        label.color = data.g4();
        labels.push_back(label);
    }
    return labels;
}

} // namespace rt4
