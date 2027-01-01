#include "graphics/SceneSaver.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

#include "client/Client.h"
#include "graphics/Rasteriser.h"
#include "graphics/SoftwareModel.h"
#include "graphics/Textures.h"

namespace rt4 {

namespace {

const float BIAS_UNIT = 1.0f / 9e6f;  // of Rasteriser::depthBias, as ChipFiller has it

} // namespace

SceneSaver::SceneSaver(Client& client, const std::string& path) : client_(client), path_(path) {}
SceneSaver::~SceneSaver() {}

int SceneSaver::textureOf(int, const Texels& texels, bool isOpaque) {
    for (size_t i = 0; i < textures_.size(); i++) {
        if (textures_[i].isSame(texels)) return (int)i;
    }
    textures_.push_back(texels);
    areOpaque_.push_back(isOpaque);
    return (int)textures_.size() - 1;
}

// Joined with the one before it if they are alike.
scene::Step& SceneSaver::step(const scene::Step& next) {
    if (!steps_.empty()) {
        scene::Step& last = steps_.back();
        if (last.kind == next.kind && last.texture == next.texture && last.isGround == next.isGround && last.isSeeThrough == next.isSeeThrough && last.first + last.count == next.first) {
            last.count += next.count;
            return last;
        }
    }
    steps_.push_back(next);
    return steps_.back();
}

int SceneSaver::shapeOf(const Ref<SoftwareModel>& model) {
    const auto known = shapeOf_.find(model.get());
    if (known != shapeOf_.end()) return known->second;
    Shape shape = {SceneShape(client_, *model, *this), {}};
    std::copy(shape.shape.lowest, shape.shape.lowest + 3, shape.head.lowest);
    std::copy(shape.shape.highest, shape.shape.highest + 3, shape.head.highest);
    shapes_.push_back(shape);
    kept_.push_back(model);
    return shapeOf_[model.get()] = (int)shapes_.size() - 1;
}

void SceneSaver::addModel(const Ref<SoftwareModel>& model, const ModelView& view, float bias, bool moves, bool seeThrough) {
    const uint32_t shape = (uint32_t)shapeOf(model);
    const std::vector<scene::Group>& groups = shapes_[shape].shape.groups;
    if (!std::any_of(groups.begin(), groups.end(), [&](const scene::Group& each) { return (each.isSeeThrough != 0) == seeThrough; })) return;
    scene::Placement placement = {};
    view.toMatrix(placement.toCamera);
    placement.bias = bias * BIAS_UNIT;
    placement.shape = shape;
    placement.moves = moves;
    step({seeThrough ? (uint32_t)scene::Step::SEE_THROUGH_PLACEMENTS : (uint32_t)scene::Step::PLACEMENTS, (uint32_t)placements_.size(), 1, -1, 0, 0});
    placements_.push_back(placement);
}

void SceneSaver::addTriangle(const TriangleList::Triangle& triangle, const std::vector<ChipFiller::Vertex>& outline, const Texels& texels, bool isOpaque) {
    if (outline.size() < 3) return;
    const int texture = texels != nullptr ? textureOf(-1, texels, isOpaque) : -1;
    const uint32_t first = (uint32_t)(corners_.size() / 3), count = (uint32_t)outline.size() - 2;
    const auto add = [&](const ChipFiller::Vertex& from) {
        scene::Corner to = {from.x, from.y, from.near, {(uint8_t)from.red, (uint8_t)from.green, (uint8_t)from.blue, (uint8_t)((256 - triangle.alpha) >> 1)}, from.s, from.t, from.q, 0};
        corners_.push_back(to);
    };
    for (size_t i = 2; i < outline.size(); i++) {
        add(outline[0]);
        add(outline[i - 1]);
        add(outline[i]);
    }
    step({scene::Step::TRIANGLES, first, count, texture, triangle.isGround, triangle.alpha != 0});
}

namespace {

std::vector<int16_t> packed(const posing::Body& body, int vertices) {
    std::vector<int16_t> all;
    for (int i = 0; i < vertices; i++) {
        all.push_back((int16_t)body.x[i]);
        all.push_back((int16_t)body.y[i]);
        all.push_back((int16_t)body.z[i]);
    }
    return all;
}

} // namespace

void SceneSaver::beginPose(const posing::Body& body, int vertices) {
    Pose pose;
    pose.before = packed(body, vertices);
    const int bones = body.bones[0];
    pose.bones.assign(body.bones, body.bones + 2 + bones + body.bones[1 + bones]);
    if (body.sources != nullptr) pose.sources.assign(body.sources, body.sources + vertices);
    poses_.push_back(pose);
}

void SceneSaver::addTransform(int type, ArrayView<const uint8_t> bones, int x, int y, int z, int mask, const int* matrix) {
    if (poses_.empty()) return;
    Pose::Change change = {{type, x, y, z, mask, 0, (uint32_t)bones.length(), 0}, std::vector<uint8_t>(bones.begin(), bones.end()), {}};
    if (matrix != nullptr) change.matrix.assign(matrix, matrix + 15);
    poses_.back().changes.push_back(change);
}

void SceneSaver::endPose(const posing::Body& body, int vertices) {
    if (!poses_.empty()) poses_.back().after = packed(body, vertices);
}

bool SceneSaver::writePicture(const int* pixels, int stride) const {
    std::FILE* const to = std::fopen((path_ + ".ppm").c_str(), "wb");
    if (to == nullptr) return false;
    const int width = client_.rasteriser.width, height = client_.rasteriser.height;
    std::fprintf(to, "P6 %d %d 255\n", width, height);
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            const int rgb = pixels[y * stride + x];
            const uint8_t bytes[] = {(uint8_t)(rgb >> 16), (uint8_t)(rgb >> 8), (uint8_t)rgb};
            std::fwrite(bytes, 1, 3, to);
        }
    }
    return std::fclose(to) == 0;
}

bool SceneSaver::write() {
    std::vector<uint8_t> file(sizeof(scene::Header));
    const auto put = [&](const void* data, size_t bytes) {
        file.resize((file.size() + 15) & ~(size_t)15);
        const uint32_t at = (uint32_t)file.size();
        file.resize(file.size() + bytes);
        if (bytes != 0) std::memcpy(&file[at], data, bytes);
        return at;
    };
    const auto putAll = [&](const void* data, size_t count, size_t each) { return scene::Part{put(data, count * each), (uint32_t)count}; };
    const Rasteriser& rasteriser = client_.rasteriser;
    scene::Header header = {};
    header.magic = scene::Header::MAGIC;
    header.version = scene::Header::VERSION;
    header.width = rasteriser.width;
    header.height = rasteriser.height;
    header.centerX = rasteriser.centerX;
    header.centerY = rasteriser.centerY;
    header.palette = putAll(rasteriser.palette.data(), 65536, 4);
    std::vector<scene::Texture> textures;
    for (size_t i = 0; i < textures_.size(); i++) {
        const Texels texels = textures_[i].places ? textures_[i] : Texels::ofPixels(textures_[i].colors);
        std::vector<uint32_t> colors(256);
        for (int k = 0; k < std::min(texels.colors.length(), 256); k++) colors[(size_t)k] = (uint32_t)texels.colors[k];
        const uint32_t colorsAt = put(colors.data(), 1024), placesAt = put(texels.places.data(), (size_t)texels.places.length());
        textures.push_back({texels.places.length() == 64 * 64 ? 64u : 128u, areOpaque_[i], colorsAt, placesAt});
    }
    header.textures = putAll(textures.data(), textures.size(), sizeof(scene::Texture));
    std::vector<scene::Shape> shapes;
    for (Shape& each : shapes_) {
        each.head.vertices = {put(each.shape.vertices.data(), each.shape.vertices.size() * 2), (uint32_t)each.shape.vertices.size() / 3};
        each.head.faces = putAll(each.shape.faces.data(), each.shape.faces.size(), sizeof(scene::Face));
        each.head.groups = putAll(each.shape.groups.data(), each.shape.groups.size(), sizeof(scene::Group));
        each.head.uvsAt = put(each.shape.uvs.data(), each.shape.uvs.size() * sizeof(scene::FaceUv));
        shapes.push_back(each.head);
    }
    header.shapes = putAll(shapes.data(), shapes.size(), sizeof(scene::Shape));
    header.placements = putAll(placements_.data(), placements_.size(), sizeof(scene::Placement));
    header.corners = putAll(corners_.data(), corners_.size(), sizeof(scene::Corner));
    header.steps = putAll(steps_.data(), steps_.size(), sizeof(scene::Step));
    std::vector<scene::Pose> poses;
    for (Pose& each : poses_) {
        std::vector<scene::Change> changes;
        for (Pose::Change& change : each.changes) {
            change.numbers.bonesAt = put(change.bones.data(), change.bones.size());
            change.numbers.matrixAt = change.matrix.empty() ? 0 : put(change.matrix.data(), change.matrix.size() * 4);
            changes.push_back(change.numbers);
        }
        scene::Pose pose = {(uint32_t)each.before.size() / 3, put(each.before.data(), each.before.size() * 2), put(each.after.data(), each.after.size() * 2), put(each.bones.data(), each.bones.size() * 2), 0, {}, 0};
        if (!each.sources.empty()) pose.sourcesAt = put(each.sources.data(), each.sources.size() * 2);
        pose.changes = putAll(changes.data(), changes.size(), sizeof(scene::Change));
        poses.push_back(pose);
    }
    header.poses = putAll(poses.data(), poses.size(), sizeof(scene::Pose));
    file.resize((file.size() + 15) & ~(size_t)15);
    header.bytes = (uint32_t)file.size();
    std::memcpy(file.data(), &header, sizeof header);
    std::FILE* const to = std::fopen(path_.c_str(), "wb");
    if (to == nullptr) return false;
    const bool isWritten = std::fwrite(file.data(), 1, file.size(), to) == file.size();
    return (std::fclose(to) == 0) && isWritten;
}

} // namespace rt4
