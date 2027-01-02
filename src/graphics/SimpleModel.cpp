#include "graphics/SimpleModel.h"

#include <algorithm>
#include <climits>
#include <cstdlib>
#include <cmath>
#include <map>
#include <queue>
#include <vector>

#include "graphics/RawModel.h"

namespace rt4 {

namespace {

struct Vector {
    float x, y, z;
    Vector operator-(const Vector& o) const { return {x - o.x, y - o.y, z - o.z}; }
    Vector operator*(float by) const { return {x * by, y * by, z * by}; }
};
float dot(const Vector& a, const Vector& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
Vector cross(const Vector& a, const Vector& b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }

// How far a point is from some planes: the sum of the squares, each with a weight. (Garland and Heckbert's quadric)
struct Planes {
    float xx = 0, xy = 0, xz = 0, xd = 0, yy = 0, yz = 0, yd = 0, zz = 0, zd = 0, dd = 0;

    void add(const Vector& n, float d, float weight) {
        xx += n.x * n.x * weight; xy += n.x * n.y * weight; xz += n.x * n.z * weight; xd += n.x * d * weight;
        yy += n.y * n.y * weight; yz += n.y * n.z * weight; yd += n.y * d * weight;
        zz += n.z * n.z * weight; zd += n.z * d * weight; dd += d * d * weight;
    }
    void add(const Planes& o) {
        xx += o.xx; xy += o.xy; xz += o.xz; xd += o.xd; yy += o.yy; yz += o.yz; yd += o.yd; zz += o.zz; zd += o.zd; dd += o.dd;
    }
    float at(const Vector& p) const {
        const float sum = xx * p.x * p.x + yy * p.y * p.y + zz * p.z * p.z + dd + 2 * (xy * p.x * p.y + xz * p.x * p.z + yz * p.y * p.z + xd * p.x + yd * p.y + zd * p.z);
        return std::max(sum, 0.0f);
    }
};

// Puts one vertex after another in the place of its neighbour, the ones first by which the surface moves least.
class Simplifier {
public:
    explicit Simplifier(const RawModel& model) : model_(model), planes_(model.vertexCount), trianglesOf_(model.vertexCount), best_(model.vertexCount), isFixed_(model.vertexCount), isMerged_(model.vertexCount) {
        for (int i = 0; i < model.triangleCount; i++) {
            corners_.push_back({{model.triangleA[i], model.triangleB[i], model.triangleC[i]}});
            if (isGone(i)) continue;  // some have two corners at the same place
            left_++;
            for (int v : corners_[i].at) trianglesOf_[v].push_back(i);
        }
        for (int i = 0; model.mappings && i < model.mappings.length(); i++) {
            const TextureMapping& mapping = model.mappings[i];
            if (mapping.type == TextureMapping::FLAT) for (int v : {mapping.p & 0xFFFF, mapping.m & 0xFFFF, mapping.n & 0xFFFF}) isFixed_[v] = true;
        }
        addPlanes();
        for (int v = 0; v < model.vertexCount; v++) choose(v, false);
    }

    // Merges at most that many; whether there is nothing left to do.
    // Leaves what has a color of its own as it is: where two colors meet, and small spots.
    // And no part of the surface may lose more of its area than this: the blade of a sword has little to lose.
    void looksClose(float mostLost, bool keepsEnds) {
        if (keepsEnds) for (int v : ends_) isFixed_[v] = true;
        mostLost_ = mostLost;
        areas_.resize(model_.vertexCount);
        for (int v = 0; v < model_.vertexCount; v++) for (int i : trianglesOf_[v]) areas_[v].all += areaOf(corners_[i]);
        const int count = model_.triangleCount, SPOT = 12;
        std::vector<int> spots(count), sizes(count, 1);
        for (int i = 0; i < count; i++) spots[i] = i;
        const auto spotOf = [&](int i) { while (spots[i] != i) i = spots[i] = spots[spots[i]]; return i; };
        for (int v = 0; v < model_.vertexCount; v++) {
            const std::vector<int>& around = trianglesOf_[v];
            for (size_t i = 1; i < around.size(); i++) {
                for (size_t j = 0; j < i; j++) {
                    if (looksDifferent(around[i], around[j])) { isFixed_[v] = true; continue; }
                    const int a = spotOf(around[i]), b = spotOf(around[j]);
                    if (a != b) spots[a] = b, sizes[b] += sizes[a];
                }
            }
        }
        for (int i = 0; i < count; i++) if (sizes[spotOf(i)] <= SPOT) for (int v : corners_[i].at) isFixed_[v] = true;
        next_ = std::priority_queue<Candidate>();
        for (int v = 0; v < model_.vertexCount; v++) choose(v, false);
    }

    // Blades of grass and other small things with two sides: each becomes a triangle, seen from both sides, that is as large as its
    // vertices allow. So it keeps its height. To merge them would leave stumps.
    void sharpenBlades() {
        const int count = model_.vertexCount, MOST = 12;
        std::vector<int> groups(count);
        for (int v = 0; v < count; v++) groups[v] = v;
        const auto groupOf = [&](int v) { while (groups[v] != v) v = groups[v] = groups[groups[v]]; return v; };
        for (size_t i = 0; i < corners_.size(); i++) if (!isGone((int)i)) for (int j : {1, 2}) groups[groupOf(corners_[i].at[j])] = groupOf(corners_[i].at[0]);
        std::map<int, std::vector<int>> vertices, triangles;
        for (int v = 0; v < count; v++) vertices[groupOf(v)].push_back(v);
        for (size_t i = 0; i < corners_.size(); i++) if (!isGone((int)i)) triangles[groupOf(corners_[i].at[0])].push_back((int)i);
        for (const auto& group : triangles) {
            const std::vector<int>& own = vertices[group.first];
            if ((int)own.size() > MOST || group.second.size() <= 2 || !hasTwoSides(group.second)) continue;
            Corners largest = corners_[group.second[0]];
            for (size_t a = 0; a < own.size(); a++)
                for (size_t b = a + 1; b < own.size(); b++)
                    for (size_t c = b + 1; c < own.size(); c++) {
                        const Corners one = {{own[a], own[b], own[c]}};
                        if (areaOf(one) > areaOf(largest)) largest = one;
                    }
            // The largest triangle of each side gives its color.
            const Vector front = normal(largest);
            int sides[2] = {-1, -1};
            for (int i : group.second) {
                int& side = sides[dot(normal(corners_[i]), front) < 0];
                if (side == -1 || areaOf(corners_[i]) > areaOf(corners_[side])) side = i;
            }
            if (sides[0] == -1 || sides[1] == -1) continue;
            for (int v : own) {
                trianglesOf_[v].clear();
                isMerged_[v] = !isFixed_[v] && std::find(largest.at, largest.at + 3, v) == largest.at + 3;
                isFixed_[v] = true;
                best_[v] = Merge();
            }
            for (int i : group.second) corners_[i] = {{largest.at[0], largest.at[0], largest.at[0]}};
            left_ -= (int)group.second.size() - 2;
            corners_[sides[0]] = largest;
            corners_[sides[1]] = {{largest.at[0], largest.at[2], largest.at[1]}};
            for (int v : largest.at) for (int i : sides) trianglesOf_[v].push_back(i);
        }
    }

    // It stops at that many triangles, or before anything that costs more.
    bool run(int target, float dearest, int most) {
        while (left_ > target && !next_.empty()) {
            if (most-- == 0) return false;
            const Candidate one = next_.top();
            if (one.cost > dearest) return true;
            next_.pop();
            if (one.to != best_[one.from].to || one.cost != best_[one.from].cost) continue;  // it has changed since
            // Whether it may be is only looked at now, as that takes longest and most are never merged.
            if (mayMerge(one.from, one.to)) merge(one.from, one.to);
            else if (!best_[one.from].isChecked) choose(one.from, true);
        }
        return true;
    }

    Ref<RawModel> result() const {
        const Ref<RawModel> simple = makeRef<RawModel>(model_);
        std::vector<int> numbers(model_.vertexCount, -1), vertices, triangles;
        const auto keep = [&](int v) { if (numbers[v] == -1) numbers[v] = (int)vertices.size(), vertices.push_back(v); };
        for (int i = 0; i < model_.triangleCount; i++) {
            if (isGone(i)) continue;
            triangles.push_back(i);
            for (int v : corners_[i].at) keep(v);
        }
        for (int v = 0; v < model_.vertexCount; v++) if (!isMerged_[v]) keep(v);  // the bones turn around the middle of theirs
        simple->vertexCount = (int)vertices.size();
        simple->triangleCount = (int)triangles.size();
        pick(simple->vertexX, vertices);
        pick(simple->vertexY, vertices);
        pick(simple->vertexZ, vertices);
        pick(simple->vertexBones, vertices);
        pick(simple->vertexSources, vertices);
        pick(simple->triangleTypes, triangles);
        pick(simple->trianglePriorities, triangles);
        pick(simple->triangleAlpha, triangles);
        pick(simple->triangleColors, triangles);
        pick(simple->triangleTextures, triangles);
        pick(simple->triangleMappings, triangles);
        pick(simple->triangleBones, triangles);
        pick(simple->triangleSources, triangles);
        simple->triangleA = Array<uint16_t>(simple->triangleCount);
        simple->triangleB = Array<uint16_t>(simple->triangleCount);
        simple->triangleC = Array<uint16_t>(simple->triangleCount);
        for (int i = 0; i < simple->triangleCount; i++) {
            const Corners& from = corners_[triangles[i]];
            simple->triangleA[i] = (uint16_t)numbers[from.at[0]];
            simple->triangleB[i] = (uint16_t)numbers[from.at[1]];
            simple->triangleC[i] = (uint16_t)numbers[from.at[2]];
        }
        if (simple->mappings) simple->mappings = simple->mappings.clone();
        for (int i = 0; simple->mappings && i < simple->mappings.length(); i++) {
            TextureMapping& mapping = simple->mappings[i];
            if (mapping.type == TextureMapping::FLAT) for (int16_t* const v : {&mapping.p, &mapping.m, &mapping.n}) *v = (int16_t)numbers[*v & 0xFFFF];
        }
        simple->verticesChanged();
        return simple;
    }

private:
    struct Corners { int at[3]; };
    struct Merge { int to = -1; float cost = 0; bool isChecked = false; };
    struct Candidate {
        int from, to;
        float cost;
        bool operator<(const Candidate& o) const { return cost != o.cost ? cost > o.cost : from > o.from; }  // the cheapest is on top
    };
    struct Edge {  // of a triangle; low, high: its vertices
        int low, high, triangle;
        bool isSame(const Edge& o) const { return low == o.low && high == o.high; }
        bool operator<(const Edge& o) const { return low != o.low ? low < o.low : high != o.high ? high < o.high : triangle < o.triangle; }
    };

    const RawModel& model_;
    std::vector<Corners> corners_;
    std::vector<Planes> planes_;                  // of each vertex: of the triangles that were around it
    std::vector<std::vector<int>> trianglesOf_;
    std::vector<Merge> best_;
    std::priority_queue<Candidate> next_;
    std::vector<int> ends_;                       // where the surface ends
    std::vector<int> changed_, lost_;             // while one is merged
    std::vector<bool> isFixed_;                   // the corners of textures
    std::vector<bool> isMerged_;                  // with another one
    struct Area { float all = 0, lost = 0; };
    std::vector<Area> areas_;                     // around each vertex and those merged with it; empty if it doesn't matter
    float mostLost_ = 0;
    int left_ = 0;                                // triangles

    template <typename T>
    static void pick(Array<T>& values, const std::vector<int>& kept) {
        if (!values) return;
        const Array<T> all = values;
        values = Array<T>((int)kept.size());
        for (int i = 0; i < (int)kept.size(); i++) values[i] = all[kept[i]];
    }

    // Whether these are a leaf that is seen from both sides: one side faces as much as the other, and there is hardly anything between.
    bool hasTwoSides(const std::vector<int>& triangles) const {
        Vector facing = {0, 0, 0};
        const Vector origin = place(corners_[triangles[0]].at[0]);
        float area = 0, volume = 0;
        for (int i : triangles) {
            const Vector n = normal(corners_[i]);
            facing = facing - n * -1;
            area += std::sqrt(dot(n, n));
            volume += dot(place(corners_[i].at[0]) - origin, n);
        }
        return dot(facing, facing) < 0.01f * area * area && std::abs(volume) < 0.02f * area * std::sqrt(area);
    }

    bool isGone(int triangle) const { const Corners& c = corners_[triangle]; return c.at[0] == c.at[1] || c.at[1] == c.at[2] || c.at[0] == c.at[2]; }
    Vector place(int v) const { return {(float)model_.vertexX[v], (float)model_.vertexY[v], (float)model_.vertexZ[v]}; }
    Vector normal(const Corners& c) const { return cross(place(c.at[1]) - place(c.at[0]), place(c.at[2]) - place(c.at[0])); }

    float areaOf(const Corners& c) const { const Vector n = normal(c); return std::sqrt(dot(n, n)); }

    // How much the surface around it gets smaller, or larger
    float areaLost(int from, int to) const {
        float change = 0;
        for (int i : trianglesOf_[from]) {
            Corners c = corners_[i];
            change += areaOf(c);
            std::replace(c.at, c.at + 3, from, to);
            change -= areaOf(c);
        }
        return std::abs(change);
    }

    void addPlanes() {
        // Where the surface or a color ends, there is a plane across it, too, so that the edge stays where it is.
        std::vector<Edge> edges;
        edges.reserve(3 * model_.triangleCount);
        for (int i = 0; i < model_.triangleCount; i++) {
            const Corners& c = corners_[i];
            const Vector n = normal(c);
            const float size = std::sqrt(dot(n, n));
            if (size == 0) continue;
            for (int v : c.at) planes_[v].add(n * (1 / size), -dot(n, place(c.at[0])) / size, size);
            for (int j = 0; j < 3; j++) edges.push_back({std::min(c.at[j], c.at[(j + 1) % 3]), std::max(c.at[j], c.at[(j + 1) % 3]), i});
        }
        std::sort(edges.begin(), edges.end());
        for (size_t first = 0, last; first < edges.size(); first = last) {
            const Edge& edge = edges[first];
            for (last = first + 1; last < edges.size() && edges[last].isSame(edge);) last++;
            const bool isBorder = last - first != 2 || model_.triangleColors[edge.triangle] != model_.triangleColors[edges[first + 1].triangle];
            if (last - first == 1) ends_.insert(ends_.end(), {edge.low, edge.high});
            if (!isBorder) continue;
            const Vector from = place(edge.low), along = place(edge.high) - from;
            for (size_t i = first; i < last; i++) {
                const Vector across = cross(normal(corners_[edges[i].triangle]), along);
                const float size = std::sqrt(dot(across, across));
                if (size == 0) continue;
                for (int v : {edge.low, edge.high}) planes_[v].add(across * (1 / size), -dot(across, from) / size, dot(along, along));
            }
        }
    }

    // Of colors as the game has them: 6 bits hue, 3 saturation, 7 lightness
    bool looksDifferent(int a, int b) const {
        const int one = model_.triangleColors[a] & 0xFFFF, other = model_.triangleColors[b] & 0xFFFF;
        const int hue = std::abs((one >> 10) - (other >> 10)), saturation = std::abs((one >> 7 & 7) - (other >> 7 & 7)), light = std::abs((one & 127) - (other & 127));
        const bool hasTextures = (bool)model_.triangleTextures;
        return light > 14 || std::min(hue, 64 - hue) > 4 || saturation > 3 || (hasTextures && model_.triangleTextures[a] != model_.triangleTextures[b]);
    }

    bool moveTogether(int a, int b) const {
        return (!model_.vertexBones || model_.vertexBones[a] == model_.vertexBones[b]) && (!model_.vertexSources || model_.vertexSources[a] == model_.vertexSources[b]);
    }

    bool mayMerge(int from, int to) const {
        if (!areas_.empty() && areas_[from].lost + areas_[to].lost + areaLost(from, to) > mostLost_ * (areas_[from].all + areas_[to].all)) return false;
        for (int i : trianglesOf_[from]) {
            Corners c = corners_[i];
            if (std::find(c.at, c.at + 3, to) != c.at + 3) continue;
            const Vector before = normal(c);
            std::replace(c.at, c.at + 3, from, to);
            const Vector after = normal(c);
            const float same = dot(before, after);  // it would turn over, or nearly: by more than 78 degrees
            if (same <= 0 || same * same <= 0.04f * dot(before, before) * dot(after, after)) return false;
        }
        return true;
    }

    float costOf(int from, int to) const {
        const Vector step = place(to) - place(from);
        return planes_[from].at(place(to)) + dot(step, step) * 0.01f;
    }

    void choose(int v, bool isChecked) {
        best_[v] = Merge();
        best_[v].isChecked = isChecked;
        if (isFixed_[v]) return;
        for (int i : trianglesOf_[v]) {
            for (int to : corners_[i].at) {
                if (to == v || to == best_[v].to || !moveTogether(v, to)) continue;
                const float cost = costOf(v, to);
                if ((best_[v].to == -1 || cost < best_[v].cost) && (!isChecked || mayMerge(v, to))) best_[v].to = to, best_[v].cost = cost;
            }
        }
        if (best_[v].to != -1) next_.push({v, best_[v].to, best_[v].cost});
    }

    void merge(int from, int to) {
        planes_[to].add(planes_[from]);
        if (!areas_.empty()) {
            areas_[to].lost += areas_[from].lost + areaLost(from, to);
            areas_[to].all += areas_[from].all;
        }
        lost_.clear();
        for (int i : trianglesOf_[from]) {
            if (isGone(i)) continue;
            Corners& c = corners_[i];
            std::replace(c.at, c.at + 3, from, to);
            if (!isGone(i)) {
                trianglesOf_[to].push_back(i);
                continue;
            }
            left_--;
            for (int v : c.at) if (v != to) lost_.push_back(v);
        }
        trianglesOf_[from].clear();
        isMerged_[from] = true;
        best_[from] = Merge();
        std::vector<int>& around = trianglesOf_[to];
        around.erase(std::remove_if(around.begin(), around.end(), [this](int i) { return isGone(i); }), around.end());
        changed_.clear();
        for (int i : around) changed_.insert(changed_.end(), corners_[i].at, corners_[i].at + 3);
        std::sort(changed_.begin(), changed_.end());
        changed_.erase(std::unique(changed_.begin(), changed_.end()), changed_.end());
        // The third corner of a triangle that went may have lost its only way to either of the two.
        for (int v : lost_) {
            std::vector<int>& own = trianglesOf_[v];
            own.erase(std::remove_if(own.begin(), own.end(), [this](int i) { return isGone(i); }), own.end());
            choose(v, false);
        }
        for (int v : changed_) {
            // Only what this one costs is new to its neighbours.
            Merge& best = best_[v];
            if (v == to || best.to == from || best.to == -1 || best.isChecked) {
                choose(v, false);
            } else if (best.to != to && !isFixed_[v] && moveTogether(v, to)) {
                const float cost = costOf(v, to);
                if (cost >= best.cost) continue;
                best.to = to;
                best.cost = cost;
                next_.push({v, to, cost});
            }
        }
    }
};

const float MOST_LOST = 0.06f;  // of the area, close by
const int DECORATION_LEFT = 40; // percent of its triangles

// What may be lost: about a pixel far away, over the surface around a vertex, which is larger on something large. There a
// pixel is some 3 units on a person. What is larger is only simple from farther away, where a pixel is more units.
float limitOf(const RawModel& model, SimpleModel::Detail detail) {
    if (detail == SimpleModel::DECORATION) return INFINITY;
    const float NEAR_LIMIT = 4000, FAR_LIMIT = 3000, PERSON = 160;
    float farthest = PERSON * PERSON;  // from the middle of its feet
    for (int v = 0; v < model.vertexCount; v++) farthest = std::max(farthest, (float)model.vertexX[v] * model.vertexX[v] + (float)model.vertexY[v] * model.vertexY[v] + (float)model.vertexZ[v] * model.vertexZ[v]);
    const float size = farthest / (PERSON * PERSON);
    return detail == SimpleModel::FAR_AWAY ? FAR_LIMIT * size * size : NEAR_LIMIT * size;
}

int targetOf(const RawModel& model, SimpleModel::Detail detail) { return detail == SimpleModel::DECORATION ? model.triangleCount * DECORATION_LEFT / 100 : 0; }
bool looksClose(SimpleModel::Detail detail) { return detail == SimpleModel::CLOSE_BY || detail == SimpleModel::SCENERY; }

} // namespace

Ref<RawModel> SimpleModel::make(const RawModel& model, int percent) {
    Simplifier simplifier(model);
    simplifier.run(model.triangleCount * percent / 100, INFINITY, INT_MAX);
    return simplifier.result();
}

Ref<RawModel> SimpleModel::make(const RawModel& model, Detail detail) {
    Simplifier simplifier(model);
    if (looksClose(detail)) simplifier.looksClose(MOST_LOST, detail == SCENERY);
    if (detail == DECORATION) simplifier.sharpenBlades();
    simplifier.run(targetOf(model, detail), limitOf(model, detail), INT_MAX);
    return simplifier.result();
}

struct SimpleModel::Maker::Hidden {
    Simplifier simplifier;
    const float limit;
    const int target;
    Hidden(const RawModel& model, Detail detail) : simplifier(model), limit(limitOf(model, detail)), target(targetOf(model, detail)) { if (looksClose(detail)) simplifier.looksClose(MOST_LOST, detail == SCENERY); if (detail == DECORATION) simplifier.sharpenBlades(); }
};

SimpleModel::Maker::Maker(const Ref<RawModel>& model, Detail detail) : model_(model), hidden_(new Hidden(*model, detail)) {}
SimpleModel::Maker::~Maker() = default;
bool SimpleModel::Maker::work(int most) { return hidden_->simplifier.run(hidden_->target, hidden_->limit, most); }
Ref<RawModel> SimpleModel::Maker::result() const { return hidden_->simplifier.result(); }

} // namespace rt4
