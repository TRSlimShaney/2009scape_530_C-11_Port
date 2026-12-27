#include "config/BasType.h"

#include <algorithm>
#include <cstdint>
#include <iterator>

#include "core/Array.h"
#include "core/Buffer.h"
#include "core/MathUtils.h"
#include "graphics/RawModel.h"

namespace rt4 {

int BasType::partIndex(int index) {
    if (index < 0 || index >= PARTS) throwIndexOutOfBounds(index);
    return index;
}

bool BasType::placesParts() const {
    return std::any_of(std::begin(parts), std::end(parts), [](const Part& part) { return part.isPlaced; });
}

void BasType::Part::place(RawModel& model) const {
    if (!isPlaced) return;
    if (angleX != 0 || angleY != 0 || angleZ != 0) {
        model.rotateZ(angleZ);
        model.rotateX(angleX);
        model.rotateY(angleY);
    }
    if (x != 0 || y != 0 || z != 0) model.translate(x, y, z);
}

// Nine numbers that turn it back, where it is, and where that is once turned back
UniqueArray<int> BasType::Part::matrix() const {
    if (!isPlaced) return UniqueArray<int>();
    UniqueArray<int> matrix(15);
    matrix[9] = x;
    matrix[10] = y;
    matrix[11] = z;
    if (angleX == 0 && angleY == 0 && angleZ == 0) {
        matrix[0] = matrix[4] = matrix[8] = 32768;
        matrix[12] = -x;
        matrix[13] = -y;
        matrix[14] = -z;
        return matrix;
    }
    const auto round = [](int value) { return (value + 16384) >> 15; };
    const int sinX = MathUtils::sin.at(angleX) >> 1, cosX = MathUtils::cos.at(angleX) >> 1;
    const int sinY = MathUtils::sin.at(angleY) >> 1, cosY = MathUtils::cos.at(angleY) >> 1;
    const int sinZ = MathUtils::sin.at(angleZ) >> 1, cosZ = MathUtils::cos.at(angleZ) >> 1;
    const int sinXsinZ = round(sinX * sinZ), sinXcosZ = round(sinX * cosZ);
    matrix[0] = round(sinY * sinXsinZ + cosY * cosZ);
    matrix[1] = round(sinY * sinXcosZ - cosY * sinZ);
    matrix[2] = round(sinY * cosX);
    matrix[3] = round(cosX * sinZ);
    matrix[4] = round(cosX * cosZ);
    matrix[5] = -sinX;
    matrix[6] = round(cosY * sinXsinZ - sinY * cosZ);
    matrix[7] = round(cosY * sinXcosZ + sinY * sinZ);
    matrix[8] = round(cosX * cosY);
    for (int i = 0; i < 3; i++) matrix[12 + i] = round(-x * matrix[i] - y * matrix[3 + i] - z * matrix[6 + i]);
    return matrix;
}

void BasType::decodeField(int field, Buffer& buffer) {
    const auto readSeq = [&buffer] {
        const int seq = buffer.g2();
        return seq == 65535 ? -1 : seq;
    };
    switch (field) {
        case 1:
            idle = readSeq();
            walk.ahead = readSeq();
            break;
        case 2: crawl.ahead = buffer.g2(); break;
        case 3: crawl.back = buffer.g2(); break;
        case 4: crawl.left = buffer.g2(); break;
        case 5: crawl.right = buffer.g2(); break;
        case 6: run.ahead = buffer.g2(); break;
        case 7: run.back = buffer.g2(); break;
        case 8: run.left = buffer.g2(); break;
        case 9: run.right = buffer.g2(); break;
        case 26:
            groundWidth = (int16_t)(buffer.g1() * 4);
            groundLength = (int16_t)(buffer.g1() * 4);
            break;
        case 27: {
            Part& part = parts[partIndex(buffer.g1())];
            part.isPlaced = true;
            for (int* const value : {&part.x, &part.y, &part.z, &part.angleX, &part.angleY, &part.angleZ}) *value = buffer.g2b();
            break;
        }
        case 29: yaw.acceleration = buffer.g1(); break;
        case 30: yaw.maxSpeed = buffer.g2(); break;
        case 31: roll.acceleration = buffer.g1(); break;
        case 32: roll.maxSpeed = buffer.g2(); break;
        case 33: roll.angle = buffer.g2b(); break;
        case 34: pitch.acceleration = buffer.g1(); break;
        case 35: pitch.maxSpeed = buffer.g2(); break;
        case 36: pitch.angle = buffer.g2b(); break;
        case 37: acceleration = buffer.g1(); break;
        case 38: turnLeft = buffer.g2(); break;
        case 39: turnRight = buffer.g2(); break;
        case 40: walk.back = buffer.g2(); break;
        case 41: walk.left = buffer.g2(); break;
        case 42: walk.right = buffer.g2(); break;
        case 43: case 44: case 45: buffer.g2(); break;
    }
}

} // namespace rt4
