#include "rt4/CollisionMap.h"

#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

CollisionMap::CollisionMap(int width, int length) {
    this->length = length;
    yOffset = 0;
    xOffset = 0;
    this->width = width;
    flags = jvm::newArray2D<int>(this->width, this->length);
    clear();
}

CollisionMap::~CollisionMap() {
}

void CollisionMap::unflagWall(int angle, bool blockProjectiles, int startY, int shape, int startX) {
    int x = startX - xOffset;
    int y = startY - yOffset;
    if (shape == 0) {
        if (angle == 0) {
            unflag(y, x, 128);
            unflag(y, x - 1, 8);
        }
        if (angle == 1) {
            unflag(y, x, 2);
            unflag(y + 1, x, 32);
        }
        if (angle == 2) {
            unflag(y, x, 8);
            unflag(y, x + 1, 128);
        }
        if (angle == 3) {
            unflag(y, x, 32);
            unflag(y - 1, x, 2);
        }
    }
    if ((shape == 1) || (shape == 3)) {
        if (angle == 0) {
            unflag(y, x, 1);
            unflag(y + 1, x + -1, 16);
        }
        if (angle == 1) {
            unflag(y, x, 4);
            unflag(y + 1, x + 1, 64);
        }
        if (angle == 2) {
            unflag(y, x, 16);
            unflag(y - 1, x - -1, 1);
        }
        if (angle == 3) {
            unflag(y, x, 64);
            unflag(y - 1, x + -1, 4);
        }
    }
    if (shape == 2) {
        if (angle == 0) {
            unflag(y, x, 130);
            unflag(y, x - 1, 8);
            unflag(y + 1, x, 32);
        }
        if (angle == 1) {
            unflag(y, x, 10);
            unflag(y + 1, x, 32);
            unflag(y, x + 1, 128);
        }
        if (angle == 2) {
            unflag(y, x, 40);
            unflag(y, x + 1, 128);
            unflag(y - 1, x, 2);
        }
        if (angle == 3) {
            unflag(y, x, 160);
            unflag(y - 1, x, 2);
            unflag(y, x - 1, 8);
        }
    }
    if (blockProjectiles) {
        if (shape == 0) {
            if (angle == 0) {
                unflag(y, x, 65536);
                unflag(y, x - 1, 4096);
            }
            if (angle == 1) {
                unflag(y, x, 1024);
                unflag(y + 1, x, 16384);
            }
            if (angle == 2) {
                unflag(y, x, 4096);
                unflag(y, x + 1, 65536);
            }
            if (angle == 3) {
                unflag(y, x, 16384);
                unflag(y - 1, x, 1024);
            }
        }
        if ((shape == 1) || (shape == 3)) {
            if (angle == 0) {
                unflag(y, x, 512);
                unflag(y + 1, x + -1, 8192);
            }
            if (angle == 1) {
                unflag(y, x, 2048);
                unflag(y + 1, x - -1, 32768);
            }
            if (angle == 2) {
                unflag(y, x, 8192);
                unflag(y - 1, x + 1, 512);
            }
            if (angle == 3) {
                unflag(y, x, 32768);
                unflag(y - 1, x + -1, 2048);
            }
        }
        if (shape == 2) {
            if (angle == 0) {
                unflag(y, x, 66560);
                unflag(y, x - 1, 4096);
                unflag(y + 1, x, 16384);
            }
            if (angle == 1) {
                unflag(y, x, 5120);
                unflag(y + 1, x, 16384);
                unflag(y, x + 1, 65536);
            }
            if (angle == 2) {
                unflag(y, x, 20480);
                unflag(y, x + 1, 65536);
                unflag(y - 1, x, 1024);
            }
            if (angle == 3) {
                unflag(y, x, 81920);
                unflag(y - 1, x, 1024);
                unflag(y, x - 1, 4096);
            }
        }
    }
}

void CollisionMap::flagWall(int angle, int shape, bool blocksProjectiles, int startY, int startX) {
    int x = startX - xOffset;
    int y = startY - yOffset;
    if (shape == 0) {
        if (angle == 0) {
            flag(128, x, y);
            flag(8, x - 1, y);
        }
        if (angle == 1) {
            flag(2, x, y);
            flag(32, x, y + 1);
        }
        if (angle == 2) {
            flag(8, x, y);
            flag(128, x + 1, y);
        }
        if (angle == 3) {
            flag(32, x, y);
            flag(2, x, y - 1);
        }
    }
    if ((shape == 1) || (shape == 3)) {
        if (angle == 0) {
            flag(1, x, y);
            flag(16, x - 1, y + 1);
        }
        if (angle == 1) {
            flag(4, x, y);
            flag(64, x + 1, y + 1);
        }
        if (angle == 2) {
            flag(16, x, y);
            flag(1, x + 1, y + -1);
        }
        if (angle == 3) {
            flag(64, x, y);
            flag(4, x - 1, y + -1);
        }
    }
    if (shape == 2) {
        if (angle == 0) {
            flag(130, x, y);
            flag(8, x - 1, y);
            flag(32, x, y + 1);
        }
        if (angle == 1) {
            flag(10, x, y);
            flag(32, x, y + 1);
            flag(128, x + 1, y);
        }
        if (angle == 2) {
            flag(40, x, y);
            flag(128, x + 1, y);
            flag(2, x, y - 1);
        }
        if (angle == 3) {
            flag(160, x, y);
            flag(2, x, y - 1);
            flag(8, x - 1, y);
        }
    }
    if (blocksProjectiles) {
        if (shape == 0) {
            if (angle == 0) {
                flag(65536, x, y);
                flag(4096, x - 1, y);
            }
            if (angle == 1) {
                flag(1024, x, y);
                flag(16384, x, y + 1);
            }
            if (angle == 2) {
                flag(4096, x, y);
                flag(65536, x + 1, y);
            }
            if (angle == 3) {
                flag(16384, x, y);
                flag(1024, x, y - 1);
            }
        }
        if ((shape == 1) || (shape == 3)) {
            if (angle == 0) {
                flag(512, x, y);
                flag(8192, x - 1, y + 1);
            }
            if (angle == 1) {
                flag(2048, x, y);
                flag(32768, x + 1, y + 1);
            }
            if (angle == 2) {
                flag(8192, x, y);
                flag(512, x + 1, y + -1);
            }
            if (angle == 3) {
                flag(32768, x, y);
                flag(2048, x - 1, y - 1);
            }
        }
        if (shape == 2) {
            if (angle == 0) {
                flag(66560, x, y);
                flag(4096, x - 1, y);
                flag(16384, x, y + 1);
            }
            if (angle == 1) {
                flag(5120, x, y);
                flag(16384, x, y + 1);
                flag(65536, x + 1, y);
            }
            if (angle == 2) {
                flag(20480, x, y);
                flag(65536, x + 1, y);
                flag(1024, x, y - 1);
            }
            if (angle == 3) {
                flag(81920, x, y);
                flag(1024, x, y - 1);
                flag(4096, x - 1, y);
            }
        }
    }
}

bool CollisionMap::isInsideRect(int srcWidth, int destWidth, int destX, int destHeight, int srcY, int destY, int srcHeight, int srcX) {
    if (destWidth + destX > srcX && destX < srcWidth + srcX) {
        return destHeight + destY > srcY && srcHeight + srcY > destY;
    } else {
        return false;
    }
}

bool CollisionMap::isAtWall(int srcY, int destX, int destY, int srcX, int destType, int size, int destAngle) {
    if (size == 1) {
        if (destX == srcX && destY == srcY) {
            return true;
        }
    } else if (destX <= srcX && destX + size - 1 >= srcX && srcY <= size + srcY - 1) {
        return true;
    }
    int endY = destY - yOffset;
    int startX = srcX - xOffset;
    int startY = srcY - yOffset;
    int endX = destX - xOffset;
    if (size == 1) {
        if (destType == 0) {
            if (destAngle == 0) {
                if (endX == startX - 1 && endY == startY) {
                    return true;
                }
                if (endX == startX && startY + 1 == endY && (flags[endX][endY] & 0x12C0120) == 0) {
                    return true;
                }
                if (startX == endX && startY - 1 == endY && (flags[endX][endY] & 0x12C0102) == 0) {
                    return true;
                }
            } else if (destAngle == 1) {
                if (startX == endX && endY == startY + 1) {
                    return true;
                }
                if (startX - 1 == endX && startY == endY && (flags[endX][endY] & 0x12C0108) == 0) {
                    return true;
                }
                if (endX == startX + 1 && endY == startY && (flags[endX][endY] & 0x12C0180) == 0) {
                    return true;
                }
            } else if (destAngle == 2) {
                if (startX + 1 == endX && endY == startY) {
                    return true;
                }
                if (startX == endX && endY == startY + 1 && (flags[endX][endY] & 0x12C0120) == 0) {
                    return true;
                }
                if (startX == endX && startY - 1 == endY && (flags[endX][endY] & 0x12C0102) == 0) {
                    return true;
                }
            } else if (destAngle == 3) {
                if (endX == startX && startY - 1 == endY) {
                    return true;
                }
                if (startX - 1 == endX && startY == endY && (flags[endX][endY] & 0x12C0108) == 0) {
                    return true;
                }
                if (startX + 1 == endX && endY == startY && (flags[endX][endY] & 0x12C0180) == 0) {
                    return true;
                }
            }
        }
        if (destType == 2) {
            if (destAngle == 0) {
                if (endX == startX - 1 && startY == endY) {
                    return true;
                }
                if (endX == startX && endY == startY + 1) {
                    return true;
                }
                if (endX == startX + 1 && endY == startY && (flags[endX][endY] & 0x12C0180) == 0) {
                    return true;
                }
                if (startX == endX && endY == startY - 1 && (flags[endX][endY] & 0x12C0102) == 0) {
                    return true;
                }
            } else if (destAngle == 1) {
                if (endX == startX - 1 && startY == endY && (flags[endX][endY] & 0x12C0108) == 0) {
                    return true;
                }
                if (startX == endX && startY + 1 == endY) {
                    return true;
                }
                if (endX == startX + 1 && startY == endY) {
                    return true;
                }
                if (startX == endX && endY == startY - 1 && (flags[endX][endY] & 0x12C0102) == 0) {
                    return true;
                }
            } else if (destAngle == 2) {
                if (endX == startX - 1 && startY == endY && (flags[endX][endY] & 0x12C0108) == 0) {
                    return true;
                }
                if (startX == endX && endY == startY + 1 && (flags[endX][endY] & 0x12C0120) == 0) {
                    return true;
                }
                if (startX + 1 == endX && startY == endY) {
                    return true;
                }
                if (endX == startX && startY - 1 == endY) {
                    return true;
                }
            } else if (destAngle == 3) {
                if (endX == startX - 1 && startY == endY) {
                    return true;
                }
                if (endX == startX && startY + 1 == endY && (flags[endX][endY] & 0x12C0120) == 0) {
                    return true;
                }
                if (endX == startX + 1 && startY == endY && (flags[endX][endY] & 0x12C0180) == 0) {
                    return true;
                }
                if (endX == startX && endY == startY - 1) {
                    return true;
                }
            }
        }
        if (destType == 9) {
            if (endX == startX && startY + 1 == endY && (flags[endX][endY] & 0x20) == 0) {
                return true;
            }
            if (endX == startX && endY == startY - 1 && (flags[endX][endY] & 0x2) == 0) {
                return true;
            }
            if (endX == startX - 1 && endY == startY && (flags[endX][endY] & 0x8) == 0) {
                return true;
            }
            return startX + 1 == endX && startY == endY && (flags[endX][endY] & 0x80) == 0;
        }
    } else {
        int x1 = size + endX - 1;
        int y1 = endY + size - 1;
        if (destType == 0) {
            if (destAngle == 0) {
                if (endX == startX - size && endY <= startY && startY <= y1) {
                    return true;
                }
                if (endX <= startX && x1 >= startX && startY + 1 == endY && (flags[startX][endY] & 0x12C0120) == 0) {
                    return true;
                }
                if (endX <= startX && x1 >= startX && startY - size == endY && (flags[startX][y1] & 0x12C0102) == 0) {
                    return true;
                }
            } else if (destAngle == 1) {
                if (startX >= endX && startX <= x1 && startY + 1 == endY) {
                    return true;
                }
                if (endX == startX - size && endY <= startY && y1 >= startY && (flags[x1][startY] & 0x12C0108) == 0) {
                    return true;
                }
                if (endX == startX + 1 && endY <= startY && y1 >= startY && (flags[endX][startY] & 0x12C0180) == 0) {
                    return true;
                }
            } else if (destAngle == 2) {
                if (startX + 1 == endX && endY <= startY && startY <= y1) {
                    return true;
                }
                if (startX >= endX && x1 >= startX && endY == startY + 1 && (flags[startX][endY] & 0x12C0120) == 0) {
                    return true;
                }
                if (startX >= endX && x1 >= startX && startY - size == endY && (flags[startX][y1] & 0x12C0102) == 0) {
                    return true;
                }
            } else if (destAngle == 3) {
                if (endX <= startX && x1 >= startX && startY - size == endY) {
                    return true;
                }
                if (endX == startX - size && startY >= endY && y1 >= startY && (flags[x1][startY] & 0x12C0108) == 0) {
                    return true;
                }
                if (startX + 1 == endX && endY <= startY && startY <= y1 && (flags[endX][startY] & 0x12C0180) == 0) {
                    return true;
                }
            }
        }
        if (destType == 2) {
            if (destAngle == 0) {
                if (endX == startX - size && startY >= endY && startY <= y1) {
                    return true;
                }
                if (endX <= startX && x1 >= startX && endY == startY + 1) {
                    return true;
                }
                if (startX + 1 == endX && startY >= endY && startY <= y1 && (flags[endX][startY] & 0x12C0180) == 0) {
                    return true;
                }
                if (startX >= endX && x1 >= startX && startY - size == endY && (flags[startX][y1] & 0x12C0102) == 0) {
                    return true;
                }
            } else if (destAngle == 1) {
                if (endX == startX - size && startY >= endY && startY <= y1 && (flags[x1][startY] & 0x12C0108) == 0) {
                    return true;
                }
                if (endX <= startX && x1 >= startX && endY == startY + 1) {
                    return true;
                }
                if (startX + 1 == endX && startY >= endY && startY <= y1) {
                    return true;
                }
                if (startX >= endX && startX <= x1 && endY == startY - size && (flags[startX][y1] & 0x12C0102) == 0) {
                    return true;
                }
            } else if (destAngle == 2) {
                if (startX - size == endX && endY <= startY && y1 >= startY && (flags[x1][startY] & 0x12C0108) == 0) {
                    return true;
                }
                if (endX <= startX && startX <= x1 && endY == startY + 1 && (flags[startX][endY] & 0x12C0120) == 0) {
                    return true;
                }
                if (endX == startX + 1 && endY <= startY && startY <= y1) {
                    return true;
                }
                if (endX <= startX && x1 >= startX && startY - size == endY) {
                    return true;
                }
            } else if (destAngle == 3) {
                if (startX - size == endX && startY >= endY && startY <= y1) {
                    return true;
                }
                if (endX <= startX && startX <= x1 && startY + 1 == endY && (flags[startX][endY] & 0x12C0120) == 0) {
                    return true;
                }
                if (endX == startX + 1 && startY >= endY && startY <= y1 && (flags[endX][startY] & 0x12C0180) == 0) {
                    return true;
                }
                if (endX <= startX && x1 >= startX && startY - size == endY) {
                    return true;
                }
            }
        }
        if (destType == 9) {
            if (endX <= startX && startX <= x1 && endY == startY + 1 && (flags[startX][endY] & 0x12C0120) == 0) {
                return true;
            }
            if (startX >= endX && startX <= x1 && endY == startY - size && (flags[startX][y1] & 0x12C0102) == 0) {
                return true;
            }
            if (startX - size == endX && startY >= endY && startY <= y1 && (flags[x1][startY] & 0x12C0108) == 0) {
                return true;
            }
            return endX == startX + 1 && startY >= endY && y1 >= startY && (flags[endX][startY] & 0x12C0180) == 0;
        }
    }
    return false;
}

void CollisionMap::flagScenery(int startX, bool blocksProjectiles, int startY, int sizeX, int sizeY) {
    int y = startY - yOffset;
    int x = startX - xOffset;
    int flags = 256;
    if (blocksProjectiles) {
        flags = 131328;
    }
    for (int x0 = x; x0 < x + sizeX; x0++) {
        if (x0 >= 0 && x0 < width) {
            for (int y0 = y; y0 < sizeY + y; y0++) {
                if (y0 >= 0 && length > y0) {
                    flag(flags, x0, y0);
                }
            }
        }
    }
}

void CollisionMap::flag(int flags, int x, int y) {
    this->flags[x][y] |= flags;
}

bool CollisionMap::isAtWallDecor(int srcY, int destType, int srcX, int destY, int size, int destAngle, int destX) {
    if (size == 1) {
        if (srcX == destX && srcY == destY) {
            return true;
        }
    } else if (destX <= srcX && size + destX - 1 >= srcX && srcY + size - 1 >= srcY) {
        return true;
    }
    int endX = destX - xOffset;
    int startY = srcY - yOffset;
    int startX = srcX - xOffset;
    int endY = destY - yOffset;
    if (size == 1) {
        if ((destType == 6) || (destType == 7)) {
            if (destType == 7) {
                destAngle = (destAngle + 2) & 0x3;
            }
            if (destAngle == 0) {
                if (endX == startX + 1 && startY == endY && (flags[endX][endY] & 0x80) == 0) {
                    return true;
                }
                if (startX == endX && endY == startY - 1 && (flags[endX][endY] & 0x2) == 0) {
                    return true;
                }
            } else if (destAngle == 1) {
                if (endX == startX - 1 && startY == endY && (flags[endX][endY] & 0x8) == 0) {
                    return true;
                }
                if (startX == endX && endY == startY - 1 && (flags[endX][endY] & 0x2) == 0) {
                    return true;
                }
            } else if (destAngle == 2) {
                if (endX == startX - 1 && endY == startY && (flags[endX][endY] & 0x8) == 0) {
                    return true;
                }
                if (startX == endX && startY + 1 == endY && (flags[endX][endY] & 0x20) == 0) {
                    return true;
                }
            } else if (destAngle == 3) {
                if (endX == startX + 1 && endY == startY && (flags[endX][endY] & 0x80) == 0) {
                    return true;
                }
                if (startX == endX && endY == startY + 1 && (flags[endX][endY] & 0x20) == 0) {
                    return true;
                }
            }
        }
        if (destType == 8) {
            if (endX == startX && startY + 1 == endY && (flags[endX][endY] & 0x20) == 0) {
                return true;
            }
            if (endX == startX && startY - 1 == endY && (flags[endX][endY] & 0x2) == 0) {
                return true;
            }
            if (startX - 1 == endX && endY == startY && (flags[endX][endY] & 0x8) == 0) {
                return true;
            }
            return endX == startX + 1 && startY == endY && (flags[endX][endY] & 0x80) == 0;
        }
    } else {
        int x1 = endX + size - 1;
        int y1 = endY + size - 1;
        if ((destType == 6) || (destType == 7)) {
            if (destType == 7) {
                destAngle = (destAngle + 2) & 0x3;
            }
            if (destAngle == 0) {
                if (startX + 1 == endX && endY <= startY && startY <= y1 && (flags[endX][startY] & 0x80) == 0) {
                    return true;
                }
                if (startX >= endX && x1 >= startX && startY - size == endY && (flags[startX][y1] & 0x2) == 0) {
                    return true;
                }
            } else if (destAngle == 1) {
                if (startX - size == endX && startY >= endY && y1 >= startY && (flags[x1][startY] & 0x8) == 0) {
                    return true;
                }
                if (startX >= endX && x1 >= startX && startY - size == endY && (flags[startX][y1] & 0x2) == 0) {
                    return true;
                }
            } else if (destAngle == 2) {
                if (endX == startX - size && startY >= endY && startY <= y1 && (flags[x1][startY] & 0x8) == 0) {
                    return true;
                }
                if (endX <= startX && startX <= x1 && endY == startY + 1 && (flags[startX][endY] & 0x20) == 0) {
                    return true;
                }
            } else if (destAngle == 3) {
                if (startX + 1 == endX && endY <= startY && startY <= y1 && (flags[endX][startY] & 0x80) == 0) {
                    return true;
                }
                if (startX >= endX && startX <= x1 && endY == startY + 1 && (flags[startX][endY] & 0x20) == 0) {
                    return true;
                }
            }
        }
        if (destType == 8) {
            if (endX <= startX && x1 >= startX && endY == startY + 1 && (flags[startX][endY] & 0x20) == 0) {
                return true;
            }
            if (startX >= endX && x1 >= startX && endY == startY - size && (flags[startX][y1] & 0x2) == 0) {
                return true;
            }
            if (endX == startX - size && endY <= startY && y1 >= startY && (flags[x1][startY] & 0x8) == 0) {
                return true;
            }
            return endX == startX + 1 && startY >= endY && startY <= y1 && (flags[endX][startY] & 0x80) == 0;
        }
    }
    return false;
}

bool CollisionMap::isOutsideRect(int destX, int destY, int destWidth, int destBlockedSides, int destHeight, int srcX, int srcY, int srcWidth, int srcHeight) {
    int srcRight = srcX + srcWidth;
    int srcTop = srcY + srcHeight;
    int destRight = destWidth + destX;
    int destTop = destY + destHeight;
    int i = 0;
    int limit = 0;
    if (srcX >= destX && srcX < destRight) {
        if (srcTop == destY && (destBlockedSides & 0x4) == 0) {
            i = srcX;
            limit = destRight >= srcRight ? srcRight : destRight;
            while (limit > i) {
                if ((flags[i - xOffset][srcTop - yOffset - 1] & 0x2) == 0) {
                    return true;
                }
                i++;
            }
        } else if (destTop == srcY && (destBlockedSides & 0x1) == 0) {
            i = srcX;
            limit = srcRight > destRight ? destRight : srcRight;
            while (limit > i) {
                if ((flags[i - xOffset][srcY - yOffset] & 0x20) == 0) {
                    return true;
                }
                i++;
            }
        }
    } else if (srcRight > destX && srcRight <= destRight) {
        if (destY == srcTop && (destBlockedSides & 0x4) == 0) {
            for (i = destX; i < srcRight; i++) {
                if ((flags[i - xOffset][srcTop - yOffset - 1] & 0x2) == 0) {
                    return true;
                }
            }
        } else if (srcY == destTop && (destBlockedSides & 0x1) == 0) {
            for (i = destX; i < srcRight; i++) {
                if ((flags[i - xOffset][srcY - yOffset] & 0x20) == 0) {
                    return true;
                }
            }
        }
    } else if (srcY >= destY && destTop > srcY) {
        if (srcRight == destX && (destBlockedSides & 0x8) == 0) {
            i = srcY;
            limit = destTop >= srcTop ? srcTop : destTop;
            while (i < limit) {
                if ((flags[srcRight - xOffset - 1][i - yOffset] & 0x8) == 0) {
                    return true;
                }
                i++;
            }
        } else if (srcX == destRight && (destBlockedSides & 0x2) == 0) {
            i = srcY;
            limit = destTop < srcTop ? destTop : srcTop;
            while (i < limit) {
                if ((flags[srcX - xOffset][i - yOffset] & 0x80) == 0) {
                    return true;
                }
                i++;
            }
        }
    } else if (destY < srcTop && destTop >= srcTop) {
        if (srcRight == destX && (destBlockedSides & 0x8) == 0) {
            for (i = destY; i < srcTop; i++) {
                if ((flags[srcRight - xOffset - 1][i - yOffset] & 0x8) == 0) {
                    return true;
                }
            }
        } else if (destRight == srcX && (destBlockedSides & 0x2) == 0) {
            for (i = destY; i < srcTop; i++) {
                if ((flags[srcX - xOffset][i - yOffset] & 0x80) == 0) {
                    return true;
                }
            }
        }
    }
    return false;
}

void CollisionMap::clear() {
    for (int x = 0; x < width; x++) {
        for (int y = 0; y < length; y++) {
            if ((x == 0) || (y == 0) || (x >= width - 5) || (length - 5 <= y)) {
                flags[x][y] = 16777215;
            } else {
                flags[x][y] = 16777216;
            }
        }
    }
}

void CollisionMap::flagTile(int startY, int startX) {
    int y = startY - yOffset;
    int x = startX - xOffset;
    flags[x][y] |= 0x200000;
}

bool CollisionMap::isInsideOrOutsideRect(int destX, int y, int x, int size, int destWidth, int destBlockedSides, int destY, int destLength) {
    if (size > 1) {
        return isInsideRect(size, destWidth, destX, destLength, y, destY, size, x) || isOutsideRect(destX, destY, destWidth, destBlockedSides, destLength, x, y, size, size);
    }
    int destX1 = destWidth + destX - 1;
    int destY1 = destY + destLength - 1;
    if (destX <= x && destX1 >= x && destY <= y && y <= destY1) {
        return true;
    } else if (destX - 1 == x && y >= destY && y <= destY1 && (flags[x - xOffset][y - yOffset] & 0x8) == 0 && (destBlockedSides & 0x8) == 0) {
        return true;
    } else if (x == destX1 + 1 && destY <= y && destY1 >= y && (flags[x - xOffset][y - yOffset] & 0x80) == 0 && (destBlockedSides & 0x2) == 0) {
        return true;
    } else if (y == destY - 1 && destX <= x && destX1 >= x && (flags[x - xOffset][y - yOffset] & 0x2) == 0 && (destBlockedSides & 0x4) == 0) {
        return true;
    } else {
        return y == destY1 + 1 && x >= destX && destX1 >= x && (flags[x - xOffset][y - yOffset] & 0x20) == 0 && (destBlockedSides & 0x1) == 0;
    }
}

void CollisionMap::unflagGroundDecor(int startY, int startX) {
    int x = startX - xOffset;
    int y = startY - yOffset;
    flags[x][y] &= -262145;
}

bool CollisionMap::isPathClear(int srcY, int destX, int destY, int srcX) {
    if (srcX == destX && srcY == destY) {
        return true;
    }
    int dy = destY - yOffset;
    int dx = destX - xOffset;
    if ((dx < 0) || (width <= dx) || (dy < 0) || (dy >= length)) {
        return false;
    }
    int sy = srcY - yOffset;
    int sx = srcX - xOffset;
    int absDx = 0;
    if (dx > sx) {
        absDx = dx - sx;
    } else {
        absDx = sx - dx;
    }
    int absDy = 0;
    if (dy <= sy) {
        absDy = sy - dy;
    } else {
        absDy = dy - sy;
    }
    int step = 0;
    int accumulator = 0;
    if (absDx <= absDy) {
        accumulator = 32768;
        step = jvm::idiv(absDx * 65536, absDy);
        while (sy != dy) {
            if (dy > sy) {
                if ((flags[sx][sy] & 0x12C0102) != 0) {
                    return false;
                }
                sy++;
            } else if (dy < sy) {
                if ((flags[sx][sy] & 0x12C0120) != 0) {
                    return false;
                }
                sy--;
            }
            accumulator += step;
            if (accumulator >= 65536) {
                accumulator -= 65536;
                if (sx < dx) {
                    if ((flags[sx][sy] & 0x12C0108) != 0) {
                        return false;
                    }
                    sx++;
                } else if (sx > dx) {
                    if ((flags[sx][sy] & 0x12C0180) != 0) {
                        return false;
                    }
                    sx--;
                }
            }
        }
    } else {
        step = jvm::idiv(absDy * 65536, absDx);
        accumulator = 32768;
        while (dx != sx) {
            if (sx < dx) {
                if ((flags[sx][sy] & 0x12C0108) != 0) {
                    return false;
                }
                sx++;
            } else if (dx < sx) {
                if ((flags[sx][sy] & 0x12C0180) != 0) {
                    return false;
                }
                sx--;
            }
            accumulator += step;
            if (accumulator >= 65536) {
                accumulator -= 65536;
                if (sy < dy) {
                    if ((flags[sx][sy] & 0x12C0102) != 0) {
                        return false;
                    }
                    sy++;
                } else if (dy < sy) {
                    if ((flags[sx][sy] & 0x12C0120) != 0) {
                        return false;
                    }
                    sy--;
                }
            }
        }
    }
    return (flags[dx][dy] & 0x1240100) == 0;
}

void CollisionMap::unflag(int y, int x, int flags) {
    this->flags[x][y] &= ~flags;
}

void CollisionMap::unflagScenery(int startX, int width, bool blockProjectiles, int angle, int length, int startY) {
    int x = startX - xOffset;
    int y = startY - yOffset;
    int flags = 256;
    if (blockProjectiles) {
        flags = 131328;
    }
    int temp = 0;
    if ((angle == 1) || (angle == 3)) {
        temp = width;
        width = length;
        length = temp;
    }
    for (int x0 = x; x0 < x + width; x0++) {
        if (x0 >= 0 && x0 < this->width) {
            for (int y0 = y; y0 < length + y; y0++) {
                if (y0 >= 0 && this->length > y0) {
                    unflag(y0, x0, flags);
                }
            }
        }
    }
}

void CollisionMap::flagGroundDecor(int startX, int startY) {
    int y = startY - yOffset;
    int x = startX - xOffset;
    flags[x][y] |= 0x40000;
}

} // namespace rt4
