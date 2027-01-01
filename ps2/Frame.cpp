#include "Frame.h"

#include <algorithm>
#include <cstring>

namespace ps2 {

namespace {

// Codes for the unit's input, VIF 1
const uint32_t NOTHING = 0, DOUBLE_BUFFER_BASE = 0x03000000, DOUBLE_BUFFER_OFFSET = 0x02000000, EVERY_ONE = 0x01000101, UNTIL_SENT = 0x11000000, PLAIN_UNPACK = 0x05000000;
uint32_t unpack(int kind, int count, int at, bool isUnsigned = false) { return (uint32_t)(kind << 24 | (count & 0xFF) << 16 | 0x8000 | (isUnsigned ? 0x4000 : 0) | at); }  // from TOP
uint32_t call(int program) { return 0x14000000u | (uint32_t)program; }
enum { V4_32 = 0x6C, V4_16 = 0x6D, V4_8 = 0x6E, V2_16 = 0x65 };

// The registers of the graphics chip
enum { PRIM = 0x00, RGBAQ = 0x01, XYZ2 = 0x05, TEX0 = 0x06, CLAMP = 0x08, TEX1 = 0x14, XYOFFSET = 0x18, PRMODECONT = 0x1A, SCANMSK = 0x22, DTHE = 0x45, PABE = 0x49, FBA = 0x4A, SCISSOR = 0x40, FRAME = 0x4C, ALPHA = 0x42, COLCLAMP = 0x46, TEST = 0x47, ZBUF = 0x4E, FINISH = 0x61 };
enum { AS_REGISTERS = 0xE, SMOOTH = 1 << 3, WITH_TEXTURE = 1 << 4, BLENDED = 1 << 6, A_TRIANGLE = 3, A_SPRITE = 6 };

// At a time, as vu1.vsm has room for them
const int SHARED_MOST = 44, SHARED_CORNERS = 64, SHARED_TEXTURED_MOST = 26, SHARED_TEXTURED_CORNERS = 44;
const int PLAIN_MOST = 33, TEXTURED_MOST = 22;
const int HALF = 477;  // from one of the unit's inputs to the other
const int VERTICES_AT = 9;
const float NEAREST = 50;               // what is closer is cut off, as in the game
const float DEPTH_SCALE = 32.0f * 16777215.0f;  // from 1 / z to 24 bits, as ChipFiller has it
const float CHIP_MIDDLE = 2048;
const float REACH = 1900;               // to each side of that; it has 2047

uint32_t* put64(uint32_t* to, uint64_t value) {
    *to++ = (uint32_t)value;
    *to++ = (uint32_t)(value >> 32);
    return to;
}

uint32_t* putFloats(uint32_t* to, float a, float b, float c, float d) {
    const float all[4] = {a, b, c, d};
    std::memcpy(to, all, sizeof all);
    return to + 4;
}

// For what follows it on the way to the chip
uint32_t* tag(uint32_t* to, int loops, bool isLast, int prim, int perLoop, uint32_t registers) {
    *to++ = (uint32_t)loops | (isLast ? 0x8000u : 0);
    *to++ = (prim >= 0 ? 1u << 14 | (uint32_t)prim << 15 : 0) | (uint32_t)perLoop << 28;
    *to++ = registers;
    *to++ = 0;
    return to;
}

// Of the DMA controller: "quadwords" of 16 bytes come right after it, or from an address. The two codes go ahead of them.
uint32_t* dmaTag(uint32_t* to, int id, int quadwords, uint32_t address, uint32_t first, uint32_t second) {
    *to++ = (uint32_t)id << 28 | (uint32_t)quadwords;
    *to++ = address;
    *to++ = first;
    *to++ = second;
    return to;
}
enum { FOLLOWING = 1, FROM = 3, LAST = 7 };

uint32_t* fill(uint32_t* to, const uint32_t* start) {  // to a whole number of quadwords
    while ((to - start) & 3) *to++ = NOTHING;
    return to;
}

typedef uint64_t __attribute__((may_alias)) Whole;  // a corner: four numbers

// Two of them to a multiple of 16
inline void putPair(Whole* to, uint64_t first, uint64_t second) {
#ifdef _EE
    __asm__("pcpyld $8, %1, %0\n\tsq $8, %2" : : "r"(first), "r"(second), "m"(*reinterpret_cast<Whole (*)[2]>(to)) : "$8", "memory");
#else
    to[0] = first;
    to[1] = second;
#endif
}

// How many there are is always even. "to" is at a multiple of 16 if there are four numbers of each.
uint32_t* putCorners(uint32_t* to, const int16_t* vertices, int step, const uint16_t* corners, int count) {
    if (step == 4) {
        const Whole* const from = reinterpret_cast<const Whole*>(vertices);
        Whole* whole = reinterpret_cast<Whole*>(to);
        const uint16_t* const end = corners + count;
        if ((count & 2) != 0) {
            putPair(whole, from[corners[0]], from[corners[1]]);
            corners += 2;
            whole += 2;
        }
        for (; corners < end; corners += 4, whole += 4) {
            const uint64_t first = from[corners[0]], second = from[corners[1]], third = from[corners[2]], fourth = from[corners[3]];
            putPair(whole, first, second);
            putPair(whole + 2, third, fourth);
        }
        return to + count * 2;
    }
    int16_t* place = reinterpret_cast<int16_t*>(to);
    for (int i = 0; i < count; i++) {
        const int16_t* const from = vertices + corners[i] * step;
        place[0] = from[0];
        place[1] = from[1];
        place[2] = from[2];
        place[3] = 0;
        place += 4;
    }
    return to + count * 2;
}

int toFixed(float value) { return (int)(value * 16); }

uint32_t rgba(uint32_t rgb, int alpha) { return (rgb >> 16 & 0xFF) | (rgb & 0xFF00) | (rgb & 0xFF) << 16 | (uint32_t)((256 - alpha) >> 1) << 24; }

} // namespace

void Room::take(const uint32_t* end) {
    used_ = (size_t)(reinterpret_cast<const uint8_t*>(end) - memory_);
}

void Pieces::look(int width, int height, int centerX, int centerY, const uint32_t* palette) {
    width_ = width;
    height_ = height;
    centerX_ = centerX;
    centerY_ = centerY;
    palette_ = palette;
    scaleX_ = (float)Target::WIDTH / (float)width;
    scaleY_ = (float)Target::HEIGHT / (float)height;
    middleX_ = CHIP_MIDDLE - Target::WIDTH / 2 + (float)centerX * scaleX_;
    middleY_ = CHIP_MIDDLE - Target::HEIGHT / 2 + (float)centerY * scaleY_;
}

void Pieces::lookAtPart(int left, int top, int width, int height, int centerX, int centerY, const uint32_t* palette) {
    look(width, height, centerX, centerY, palette);
    left_ = left;
    top_ = top;
    scaleX_ = scaleY_ = 1;
    middleX_ = CHIP_MIDDLE - Target::WIDTH / 2 + (float)(left + centerX);
    middleY_ = CHIP_MIDDLE - Target::HEIGHT / 2 + (float)(top + centerY);
}

void Pieces::setTexture(size_t number, uint64_t tex0) {
    if (number >= target_.textures.size()) target_.textures.resize(number + 1);
    target_.textures[number] = tex0;
}

Frame::Frame(const void* file, const Programs& programs, const Target& target, Room& kept)
    : Pieces(programs, target), file_(static_cast<const uint8_t*>(file)), header_(static_cast<const scene::Header*>(file)) {
    if (header_->magic != scene::Header::MAGIC || header_->version != scene::Header::VERSION || target.textures.size() != header_->textures.count) return;
    look(header_->width, header_->height, header_->centerX, header_->centerY, items<uint32_t>(header_->palette.at));
    built_.resize(header_->shapes.count);
    for (uint32_t i = 0; i < header_->shapes.count; i++) {
        const scene::Shape& from = items<scene::Shape>(header_->shapes.at)[i];
        Shape shape = {items<int16_t>(from.vertices.at), from.vertices.count, items<scene::Face>(from.faces.at), items<scene::FaceUv>(from.uvsAt), items<scene::Group>(from.groups.at), from.groups.count, {}, {}, 3};
        std::memcpy(shape.lowest, from.lowest, sizeof shape.lowest);
        std::memcpy(shape.highest, from.highest, sizeof shape.highest);
        shapes_.push_back(shape);
    }
    const scene::Placement* const placements = items<scene::Placement>(header_->placements.at);
    for (uint32_t i = 0; i < header_->placements.count; i++) {
        Built& built = built_[placements[i].shape];
        if (built.isMade) continue;
        built.isMade = true;
        const Shape& shape = shapes_[placements[i].shape];
        if (!buildShared(shape, placements[i].moves != 0, kept, built) || (placements[i].moves == 0 && !buildSeeThrough(shape, kept, built.seeThrough))) return;
    }
    isValid_ = true;
}

// Four quadwords: what the triangles after it need, and that they are triangles
uint32_t* Pieces::chipHeader(uint32_t* to, int triangles, int texture, bool isSeeThrough, bool leavesDepth) const {
    to = tag(to, 2, false, -1, 1, AS_REGISTERS);
    to = put64(put64(to, texture >= 0 ? target_.textures[(size_t)texture] : 0), TEX0);
    to = put64(put64(to, (uint64_t)target_.depthPage | 1u << 24 | (leavesDepth ? 0 : (uint64_t)1 << 32)), ZBUF);
    const int prim = A_TRIANGLE | SMOOTH | (texture >= 0 ? +WITH_TEXTURE : 0) | (isSeeThrough ? +BLENDED : 0);
    return texture >= 0 ? tag(to, triangles * 3, true, prim, 3, 0x412) : tag(to, triangles * 3, true, prim, 2, 0x41);  // place in the texture, color, place and depth
}

bool Pieces::buildShared(const Shape& shape, bool moves, Room& room, Built& to) const {
    const uint32_t* const palette = palette_;
    const int16_t* const vertices = shape.vertices;
    const scene::FaceUv* const uvs = shape.uvs;
    const scene::Group* const groups = shape.groups;
    std::vector<uint8_t> numbers(shape.vertexCount, 0);  // of the corners that the batch has, from 1 on
    for (uint32_t i = 0; i < shape.groupCount; i++) {
        const scene::Group& group = groups[i];
        if (group.isSeeThrough != 0) continue;
        const bool isTextured = group.texture >= 0;
        const int most = isTextured ? SHARED_TEXTURED_MOST : SHARED_MOST, mostCorners = isTextured ? SHARED_TEXTURED_CORNERS : SHARED_CORNERS;
        const scene::Face* const faces = shape.faces + group.firstFace;
        for (int done = 0, count = 0; done < (int)group.faces; done += count) {
            const size_t firstCorner = to.corners.size();
            for (count = 0; count < most && done + count < (int)group.faces; count++) {
                int added = 0;
                for (const uint16_t corner : faces[done + count].corners) added += numbers[corner] == 0;
                if ((int)(to.corners.size() - firstCorner) + added > mostCorners) break;
                for (const uint16_t corner : faces[done + count].corners) {
                    if (numbers[corner] != 0) continue;
                    to.corners.push_back(corner);
                    numbers[corner] = (uint8_t)(to.corners.size() - firstCorner);
                }
            }
            if (((to.corners.size() - firstCorner) & 1) != 0) to.corners.push_back(to.corners.back());  // the unit takes two at a time
            const int corners = (int)(to.corners.size() - firstCorner);
            if (!room.hasRoom(256 * 16)) return false;
            uint32_t* const start = room.next();
            uint32_t* at = start;
            *at++ = unpack(V4_32, 5, 4);
            *at++ = (uint32_t)count;
            *at++ = (uint32_t)corners / 2 + 2;
            *at++ = (uint32_t)corners;
            *at++ = isTextured;
            at = chipHeader(at, count, group.texture, false, true);
            *at++ = unpack(V4_8, count * 3, VERTICES_AT + corners, true);
            for (int k = done; k < done + count; k++) {
                for (int c = 0; c < 3; c++) {
                    const uint16_t color = faces[k].colors[c];
                    *at++ = (rgba(isTextured ? color * 0x10101u : palette[color], 0) & 0xFFFFFF) | (uint32_t)numbers[faces[k].corners[c]] << 24;
                }
            }
            for (size_t k = firstCorner; k < to.corners.size(); k++) numbers[to.corners[k]] = 0;
            if (isTextured) {
                *at++ = unpack(V2_16, count * 3, VERTICES_AT + corners + count * 3);
                std::memcpy(at, uvs + group.firstUv + done, (size_t)count * sizeof(scene::FaceUv));
                at += count * 3;
            }
            if (!moves) {
                *at++ = unpack(V4_16, corners, VERTICES_AT);
                at = putCorners(at, vertices, 3, &to.corners[firstCorner], corners);
            }
            *at++ = call(programs_.shared);
            at = fill(at, start);
            to.batches.push_back({room.addressOf(start), (int)(at - start) / 4, (uint32_t)firstCorner, moves ? corners : 0, i, group.firstFace + (uint32_t)done, count});
            room.take(at);
        }
    }
    return true;
}

// With an alpha of their own, and all corners of each triangle
bool Pieces::buildSeeThrough(const Shape& shape, Room& room, std::vector<Batch>& to) const {
    const uint32_t* const palette = palette_;
    const int16_t* const vertices = shape.vertices;
    const scene::Face* const faces = shape.faces;
    const scene::FaceUv* const uvs = shape.uvs;
    const scene::Group* const groups = shape.groups;
    for (uint32_t i = 0; i < shape.groupCount; i++) {
        const scene::Group& group = groups[i];
        if (group.isSeeThrough == 0) continue;
        const bool isTextured = group.texture >= 0;
        const int most = isTextured ? TEXTURED_MOST : PLAIN_MOST;
        for (int done = 0; done < (int)group.faces; done += most) {
            const int count = (int)group.faces - done < most ? (int)group.faces - done : most;
            if (!room.hasRoom(256 * 16)) return false;
            uint32_t* const start = room.next();
            uint32_t* at = start;
            *at++ = unpack(V4_32, 5, 4);
            *at++ = (uint32_t)count;
            *at++ = 0;
            *at++ = 0;
            *at++ = 0;
            at = chipHeader(at, count, group.texture, true, false);
            const scene::Face* const first = faces + group.firstFace + done;
            *at++ = unpack(V4_16, count * 3, VERTICES_AT);
            int16_t* place = reinterpret_cast<int16_t*>(at);
            if (shape.step == 4) {
                const Whole* const from = reinterpret_cast<const Whole*>(vertices);
                Whole* whole = reinterpret_cast<Whole*>(at);  // at a multiple of 8
                for (int k = 0; k < count; k++, whole += 3) {
                    const uint64_t one = from[first[k].corners[0]], two = from[first[k].corners[1]], three = from[first[k].corners[2]];
                    whole[0] = one;
                    whole[1] = two;
                    whole[2] = three;
                }
            } else for (int k = 0; k < count; k++) {
                for (const uint16_t corner : first[k].corners) {
                    const int16_t* const from = vertices + corner * shape.step;
                    place[0] = from[0];
                    place[1] = from[1];
                    place[2] = from[2];
                    place[3] = 0;
                    place += 4;
                }
            }
            at += count * 6;
            *at++ = unpack(V4_8, count * 3, VERTICES_AT + count * 3, true);
            for (int k = 0; k < count; k++) {
                const uint32_t alpha = rgba(0, first[k].alpha);
                for (const uint16_t color : first[k].colors) *at++ = alpha | (isTextured ? color * 0x10101u : rgba(palette[color], 256));
            }
            if (isTextured) {
                *at++ = unpack(V2_16, count * 3, VERTICES_AT + count * 6);
                std::memcpy(at, uvs + group.firstUv + done, (size_t)count * sizeof(scene::FaceUv));
                at += count * 3;
            }
            *at++ = call(isTextured ? programs_.textured : programs_.plain);
            at = fill(at, start);
            to.push_back({room.addressOf(start), (int)(at - start) / 4, 0, 0, i, group.firstFace + (uint32_t)done, count});
            room.take(at);
        }
    }
    return true;
}

Pieces::Reach Pieces::reachOf(const Shape& shape, const scene::Placement& placement) const {
    const float (&rows)[3][4] = placement.toCamera;
    float middle[3], half[3];
    for (int k = 0; k < 3; k++) {
        middle[k] = (float)(shape.lowest[k] + shape.highest[k]) * 0.5f;
        half[k] = (float)(shape.highest[k] - shape.lowest[k]) * 0.5f;
    }
    // Of sign * (x or y) - slope * z, where z is 0 or more on the picture: that of the box's middle, and how much less or more
    // the corner has where it is least or most
    float most, least;
    const auto measure = [&](const float* row, float sign, float slope) {
        const float a = sign * row[0] - slope * rows[2][0], b = sign * row[1] - slope * rows[2][1], c = sign * row[2] - slope * rows[2][2];
        const float at = a * middle[0] + b * middle[1] + c * middle[2] + (sign * row[3] - slope * rows[2][3]);
        const float around = (a < 0 ? -a : a) * half[0] + (b < 0 ? -b : b) * half[1] + (c < 0 ? -c : c) * half[2];
        most = at + around;
        least = at - around;
    };
    measure(rows[2], 1, 0);
    if (most < NEAREST) return BESIDE;
    bool isTooFar = least < NEAREST;
    const float slopes[4] = {(float)(width_ - centerX_) / 512, (float)centerX_ / 512, (float)(height_ - centerY_) / 512, (float)centerY_ / 512};  // to the right, left, below and above
    for (int side = 0; side < 4; side++) {
        measure(rows[side / 2], side % 2 == 0 ? 1.0f : -1.0f, slopes[side]);
        if (least > 1) return BESIDE;
        if (most <= 0 || isTooFar) continue;  // all of it is on the picture's side
        measure(rows[side / 2], side % 2 == 0 ? 1.0f : -1.0f, REACH / 512);
        isTooFar = most > 0;
    }
    return isTooFar ? TOO_FAR : WITHIN;
}

bool Pieces::place(Room& room, const Shape& shape, const Built& built, const scene::Placement& placement, Reach reach, bool seeThrough) {
    if (reach == BESIDE) return true;
    const bool isNear = reach == TOO_FAR;
    if (isNear) {
        if (!cutsOff_) return true;
        counts.near++;
        look(shape, placement);
    }
    const std::vector<Batch>* batches = seeThrough ? &built.seeThrough : &built.batches;
    if (isNear && seeThrough) {  // little, and in order
        for (uint32_t i = 0; i < shape.groupCount; i++) {
            const scene::Group& group = shape.groups[i];
            if (group.isSeeThrough == 0) continue;
            cut(shape, placement, group, group.firstFace, (int)group.faces);
            if (!copyCut(room, group.texture, true)) return false;
        }
        return true;
    }
    if (placement.moves && seeThrough) {
        anew_.clear();
        // They go right into the chain's memory: a tag leads past them.
        uint32_t* before;
        if (!jump(room, before)) return false;
        const bool isBuilt = buildSeeThrough(shape, room, anew_);
        land(room, before);  // in any case: what is there is sent, too
        if (!isBuilt) return false;
        batches = &anew_;
    }
    if (placement.moves) {
        for (uint32_t i = 0; i < shape.groupCount; i++) {
            const scene::Group& group = shape.groups[i];
            if ((group.isSeeThrough != 0) == seeThrough) counts.movingTriangles += (int)group.faces;
        }
    }
    // x * z, y * z and depth * z on the picture, and z
    float columns[4][4];
    for (int i = 0; i < 4; i++) {
        const float x = placement.toCamera[0][i], y = placement.toCamera[1][i], z = placement.toCamera[2][i];
        columns[i][0] = 512 * scaleX_ * x + middleX_ * z;
        columns[i][1] = 512 * scaleY_ * y + middleY_ * z;
        columns[i][2] = DEPTH_SCALE * placement.bias * z + (i == 3 ? DEPTH_SCALE : 0);
        columns[i][3] = z;
    }
    if (!room.hasRoom(batches->size() * (112 + SHARED_CORNERS * 8))) return false;
    uint32_t* at = room.next();
    const int16_t* const vertices = shape.vertices;
    int cutTexture = -1;
    for (const Batch& batch : *batches) {
        if (isNear) {  // only what does reach out is the processor's
            const scene::Group& group = shape.groups[batch.group];
            const int known = (int)built.corners.size(), last = &batch == &batches->back() ? known : (int)(&batch)[1].firstCorner;
            uint8_t tooFar = 0, beside = 0xFF;
            for (int i = (int)batch.firstCorner; i < last; i++) {
                const Seen& seen = seen_[built.corners[(size_t)i]];
                tooFar |= seen.tooFar;
                beside &= seen.beside;
            }
            if (beside != 0) {
                counts.leftOut += batch.faces;
                continue;
            }
            if (!cut_.empty() && (tooFar == 0 || group.texture != cutTexture)) {  // in the order of the batches
                room.take(at);
                if (!copyCut(room, cutTexture, false) || !room.hasRoom(batches->size() * (112 + SHARED_CORNERS * 8))) return false;
                at = room.next();
            }
            if (tooFar != 0) {
                cutTexture = group.texture;
                cut(shape, placement, group, batch.firstFace, batch.faces);
                continue;
            }
        }
        at = dmaTag(at, FOLLOWING, 4 + (batch.corners == 0 ? 0 : batch.corners / 2 + 1), 0, NOTHING, unpack(V4_32, 4, 0));
        std::memcpy(at, columns, sizeof columns);
        at += 16;
        if (batch.corners != 0) {
            *at++ = NOTHING;
            *at++ = NOTHING;
            *at++ = NOTHING;
            *at++ = unpack(V4_16, batch.corners, VERTICES_AT);
            at = putCorners(at, vertices, shape.step, &built.corners[batch.firstCorner], batch.corners);
            counts.corners += batch.corners;
        }
        at = dmaTag(at, FROM, batch.quadwords, batch.address, waits_ ? UNTIL_SENT : NOTHING, NOTHING);
        counts.batches++;
    }
    room.take(at);
    return cut_.empty() || copyCut(room, cutTexture, false);
}

// Triangles that are on the picture already. The chip gets them by way of the unit, too, so that all stays in order.
bool Pieces::copy(Room& room, const scene::Corner* corners, int triangles, int texture, bool isSeeThrough, bool leavesDepth) const {
    const int most = texture >= 0 ? TEXTURED_MOST : PLAIN_MOST;
    const float left = CHIP_MIDDLE - Target::WIDTH / 2 + (float)left_, top = CHIP_MIDDLE - Target::HEIGHT / 2 + (float)top_;
    for (int done = 0; done < triangles; done += most) {
        const int count = triangles - done < most ? triangles - done : most;
        if (!room.hasRoom(260 * 16)) return false;
        uint32_t* const start = room.next();
        const int fours = (4 + count * (texture >= 0 ? 9 : 6) + 3) / 4;
        uint32_t* at = dmaTag(start, FOLLOWING, 1 + fours * 4 + 1, 0, waits_ ? UNTIL_SENT : NOTHING, unpack(V4_32, 1 + fours * 4, 0));
        *at++ = (uint32_t)fours;
        *at++ = 0;
        *at++ = 0;
        *at++ = 0;
        const uint32_t* const end = at + fours * 16;
        at = chipHeader(at, count, texture, isSeeThrough, leavesDepth);
        for (int i = 0; i < count * 3; i++) {
            const scene::Corner& corner = corners[done * 3 + i];
            if (texture >= 0) at = putFloats(at, corner.s, corner.t, corner.q, 0);
            for (const uint8_t part : corner.rgba) *at++ = part;
            *at++ = (uint32_t)toFixed(left + corner.x * scaleX_);
            *at++ = (uint32_t)toFixed(top + corner.y * scaleY_);
            const float depth = corner.near * DEPTH_SCALE;
            *at++ = (uint32_t)(depth < 0 ? 0 : depth > 16777215 ? 16777215 : (int)depth) << 4;
            *at++ = 0;
        }
        while (at != end) *at++ = 0;
        *at++ = call(programs_.copied);
        *at++ = NOTHING;
        *at++ = NOTHING;
        *at++ = NOTHING;
        room.take(at);
    }
    return true;
}

// Where the vertices of a model are that reaches out of what the chip knows
void Pieces::look(const Shape& shape, const scene::Placement& placement) {
    const int16_t* from = shape.vertices;
    const float (&rows)[3][4] = placement.toCamera;
    const float reach = REACH / 512;
    const float left = (float)centerX_ / 512, right = (float)(width_ - centerX_) / 512;
    const float above = (float)centerY_ / 512, below = (float)(height_ - centerY_) / 512;
    seen_.resize(shape.vertexCount);
    cut_.clear();
    for (Seen& to : seen_) {
        const float x = (float)from[0], y = (float)from[1], z = (float)from[2];
        from += shape.step;
        to.x = rows[0][0] * x + rows[0][1] * y + rows[0][2] * z + rows[0][3];
        to.y = rows[1][0] * x + rows[1][1] * y + rows[1][2] * z + rows[1][3];
        to.z = rows[2][0] * x + rows[2][1] * y + rows[2][2] * z + rows[2][3];
        const float farthest = to.z * reach;
        const int isClose = to.z < NEAREST;
        to.tooFar = (uint8_t)(isClose | (to.x > farthest) << 1 | (to.x < -farthest) << 2 | (to.y > farthest) << 3 | (to.y < -farthest) << 4);
        to.beside = (uint8_t)(isClose | (to.x > to.z * right) << 1 | (to.x < -to.z * left) << 2 | (to.y > to.z * below) << 3 | (to.y < -to.z * above) << 4);
    }
}

// What the vector unit does, for triangles that may have to be cut off. They go to cut_.
void Pieces::cut(const Shape& shape, const scene::Placement& placement, const scene::Group& group, uint32_t firstFace, int faces) {
    const uint32_t* const palette = palette_;
    struct Corner {
        float x, y, z, color[4], u, v;
    };
    const auto between = [](const Corner& a, const Corner& b, float part) {
        Corner to;
        to.x = a.x + (b.x - a.x) * part;
        to.y = a.y + (b.y - a.y) * part;
        to.z = a.z + (b.z - a.z) * part;
        for (int k = 0; k < 4; k++) to.color[k] = a.color[k] + (b.color[k] - a.color[k]) * part;
        to.u = a.u + (b.u - a.u) * part;
        to.v = a.v + (b.v - a.v) * part;
        return to;
    };
    counts.turned += faces;
    for (uint32_t f = firstFace; f < firstFace + (uint32_t)faces; f++) {
        const scene::Face& face = shape.faces[f];
        const Seen &a = seen_[face.corners[0]], &b = seen_[face.corners[1]], &c = seen_[face.corners[2]];
        if ((a.beside & b.beside & c.beside) != 0) continue;
        // From behind?
        const float abX = a.x - b.x, abY = a.y - b.y, abZ = a.z - b.z, cbX = c.x - b.x, cbY = c.y - b.y, cbZ = c.z - b.z;
        if (b.x * (abY * cbZ - abZ * cbY) + b.y * (abZ * cbX - abX * cbZ) + b.z * (abX * cbY - abY * cbX) <= 0) continue;
        Corner corners[8], others[8];
        int count = 3;
        for (int k = 0; k < 3; k++) {
            const Seen& seen = seen_[face.corners[k]];
            Corner& to = corners[k];
            to.x = seen.x;
            to.y = seen.y;
            to.z = seen.z;
            const uint32_t color = rgba(group.texture >= 0 ? face.colors[k] * 0x10101u : palette[face.colors[k]], face.alpha);
            for (int part = 0; part < 4; part++) to.color[part] = (float)(color >> part * 8 & 0xFF);
            to.u = to.v = 0;
            if (group.texture < 0) continue;
            const scene::FaceUv& uv = shape.uvs[group.firstUv + f - group.firstFace];
            to.u = (float)uv.uv[k][0] / scene::FaceUv::ONE;
            to.v = (float)uv.uv[k][1] / scene::FaceUv::ONE;
        }
        const int tooFar = a.tooFar | b.tooFar | c.tooFar;
        for (int side = 0; side < 5 && count >= 3; side++) {
            if ((tooFar >> side & 1) == 0) continue;
            const auto inside = [side](const Corner& one) {
                const float reach = one.z * (REACH / 512);
                return side == 0 ? one.z - NEAREST : side == 1 ? reach - one.x : side == 2 ? reach + one.x : side == 3 ? reach - one.y : reach + one.y;
            };
            int kept = 0;
            for (int k = 0; k < count; k++) {
                const Corner &from = corners[k], &to = corners[k + 1 == count ? 0 : k + 1];
                const float here = inside(from), there = inside(to);
                if (here >= 0) others[kept++] = from;
                if ((here >= 0) != (there >= 0)) others[kept++] = between(from, to, here / (here - there));
            }
            count = kept;
            for (int k = 0; k < count; k++) corners[k] = others[k];
        }
        for (int last = 2; last < count; last++) {
            for (const int k : {0, last - 1, last}) {
                const Corner& from = corners[k];
                const float near = 1 / from.z;
                scene::Corner to;
                to.x = (float)centerX_ + from.x * 512 * near;
                to.y = (float)centerY_ + from.y * 512 * near;
                to.near = near + placement.bias;
                for (int part = 0; part < 4; part++) to.rgba[part] = (uint8_t)from.color[part];
                to.s = from.u * near;
                to.t = from.v * near;
                to.q = near;
                to.unused = 0;
                cut_.push_back(to);
            }
        }
    }
}

bool Pieces::copyCut(Room& room, int texture, bool seeThrough) {
    const bool isDone = cut_.empty() || copy(room, cut_.data(), (int)cut_.size() / 3, texture, seeThrough, !seeThrough);
    cut_.clear();
    return isDone;
}

// Up to 200 of them, each a value and its number
bool Pieces::copyRegisters(Room& room, const uint64_t (*registers)[2], int count) const {
    if (!room.hasRoom(260 * 16)) return false;
    uint32_t* const start = room.next();
    const int fours = (1 + count + 3) / 4;
    uint32_t* at = dmaTag(start, FOLLOWING, 1 + fours * 4 + 1, 0, NOTHING, unpack(V4_32, 1 + fours * 4, 0));
    *at++ = (uint32_t)fours;
    *at++ = 0;
    *at++ = 0;
    *at++ = 0;
    const uint32_t* const end = at + fours * 16;
    at = tag(at, count, true, -1, 1, AS_REGISTERS);
    for (int i = 0; i < count; i++) at = put64(put64(at, registers[i][0]), registers[i][1]);
    while (at != end) *at++ = 0;
    *at++ = call(programs_.copied);
    *at++ = NOTHING;
    *at++ = NOTHING;
    *at++ = NOTHING;
    room.take(at);
    return true;
}

bool Pieces::jump(Room& room, uint32_t*& from) {
    if (!room.hasRoom(16)) return false;
    from = room.next();
    room.take(from + 4);
    return true;
}

void Pieces::land(Room& room, uint32_t* from) { dmaTag(from, 2, 0, room.addressOf(room.next()), NOTHING, NOTHING); }

void Pieces::finish(Room& room) { room.take(dmaTag(room.next(), LAST, 0, 0, NOTHING, NOTHING)); }

bool Pieces::setUpUnit(Room& room) const {
    if (!room.hasRoom(64)) return false;
    uint32_t* at = dmaTag(room.next(), FOLLOWING, 1, 0, NOTHING, NOTHING);
    *at++ = DOUBLE_BUFFER_BASE;
    *at++ = DOUBLE_BUFFER_OFFSET | (uint32_t)HALF;
    *at++ = EVERY_ONE;
    *at++ = PLAIN_UNPACK;
    room.take(at);
    return true;
}

bool Pieces::setUpChip(Room& room, const Choice& choice) {
    waits_ = choice.waits;
    cutsOff_ = choice.cutsOff;
    const int left = (int)CHIP_MIDDLE - Target::WIDTH / 2, top = (int)CHIP_MIDDLE - Target::HEIGHT / 2;
    const auto place16 = [](int x, int y) { return (uint64_t)(x * 16) | (uint64_t)(y * 16) << 16; };
    const uint64_t depth = (uint64_t)target_.depthPage | 1u << 24;
    const bool isPart = scaleX_ == 1 && scaleY_ == 1;  // or it is as large as the television's picture
    const uint64_t right = (uint64_t)std::min<int>(isPart ? left_ + width_ : +Target::WIDTH, Target::WIDTH) - 1, bottom = (uint64_t)std::min<int>(isPart ? top_ + height_ : +Target::HEIGHT, Target::HEIGHT) - 1;
    const uint64_t before[][2] = {
        {(uint64_t)choice.picturePage | (uint64_t)(Target::WIDTH / 64) << 16, FRAME},
        {(uint64_t)(left * 16) | (uint64_t)(top * 16) << 32, XYOFFSET},
        {(uint64_t)(Target::WIDTH - 1) << 16 | (uint64_t)(Target::HEIGHT - 1) << 48, SCISSOR},
        {1u << 16 | 1u << 17, TEST},  // depths of all kinds
        {depth, ZBUF},
        // What another program may have left there
        {1, PRMODECONT},
        {0, SCANMSK},
        {0, DTHE},
        {0, PABE},
        {0, FBA},
        {1, COLCLAMP},
        {0, CLAMP},  // textures repeat
        {0, TEX1},   // and aren't smoothed
        {0x44, ALPHA},  // (new - old) * alpha / 128 + old
        {A_SPRITE, PRIM},
        {0x80000000, RGBAQ},
        {place16(left, top), XYZ2},
        {place16(left + Target::WIDTH, top + Target::HEIGHT), XYZ2},
        {(uint64_t)choice.picturePage | (uint64_t)(Target::WIDTH / 64) << 16 | (uint64_t)0xFF000000 << 32, FRAME},  // from now on the picture's alpha stays: colors may have a number there
        {1 | 7 << 1 | 1u << 16 | 2u << 17, TEST},  // no pixels with alpha 0; the nearest is seen
        {choice.fills ? (uint64_t)left_ | right << 16 | (uint64_t)top_ << 32 | bottom << 48 : 0, SCISSOR},  // the view may be smaller than the picture
    };
    return copyRegisters(room, before, (int)(sizeof before / sizeof *before));
}

uint32_t Frame::make(Room& room, const Choice& choice) {
    counts = Counts();
    if (!isValid_) return 0;
    const uint32_t start = room.addressOf(room.next());
    if (!setUpUnit(room) || !setUpChip(room, choice)) return 0;

    const scene::Step* const steps = items<scene::Step>(header_->steps.at);
    const scene::Placement* const placements = items<scene::Placement>(header_->placements.at);
    for (uint32_t i = 0; i < header_->steps.count; i++) {
        const scene::Step& step = steps[i];
        if (step.kind == scene::Step::TRIANGLES) {
            if (choice.onlyMoving) continue;
            if (!copy(room, items<scene::Corner>(header_->corners.at) + step.first * 3, (int)step.count, step.texture, step.isSeeThrough != 0, !step.isGround && !step.isSeeThrough)) return 0;
            counts.copied += (int)step.count;
            continue;
        }
        const bool seeThrough = step.kind == scene::Step::SEE_THROUGH_PLACEMENTS;
        for (uint32_t k = step.first; k < step.first + step.count; k++) {
            if (choice.onlyMoving && !placements[k].moves) continue;
            const Shape& shape = shapes_[placements[k].shape];
            if (!seeThrough) {
                counts.placements++;
                counts.moving += placements[k].moves != 0;
            }
            for (uint32_t g = 0; g < shape.groupCount; g++) {
                const scene::Group& group = shape.groups[g];
                if ((group.isSeeThrough != 0) == seeThrough) counts.triangles += (int)group.faces;
            }
            if (!place(room, shape, built_[placements[k].shape], placements[k], reachOf(shape, placements[k]), seeThrough)) return 0;
        }
    }
    const uint64_t after[][2] = {
        {(uint64_t)(Target::WIDTH - 1) << 16 | (uint64_t)(Target::HEIGHT - 1) << 48, SCISSOR},
        {1, FINISH},
    };
    if (!copyRegisters(room, after, 2) || !room.hasRoom(16)) return 0;
    finish(room);
    return start;
}

} // namespace ps2
