// rt4/CollisionMap.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/CollisionMap.h"

#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- CollisionMap ----------------------------------------------------------

// client!mj.<init> (II)V
CollisionMap::CollisionMap(jint width, jint length) {
    this->length = length;
    this->yOffset = 0;
    this->xOffset = 0;
    this->width = width;
    this->flags = jvm::newArray2D<jint>(this->width, this->length);
    this->clear();
}

CollisionMap::~CollisionMap() {
}

// client!mj.a (IZIIII)V
void CollisionMap::unflagWall(jint angle, jboolean blockProjectiles, jint startY, jint shape, jint startX) {
    jint x = startX - this->xOffset;
    jint y = startY - this->yOffset;
    if (shape == 0) {
        if (angle == 0) {
            this->unflag(y, x, 128);
            this->unflag(y, x - 1, 8);
        }
        if (angle == 1) {
            this->unflag(y, x, 2);
            this->unflag(y + 1, x, 32);
        }
        if (angle == 2) {
            this->unflag(y, x, 8);
            this->unflag(y, x + 1, 128);
        }
        if (angle == 3) {
            this->unflag(y, x, 32);
            this->unflag(y - 1, x, 2);
        }
    }
    if ((shape == 1) || (shape == 3)) {
        if (angle == 0) {
            this->unflag(y, x, 1);
            this->unflag(y + 1, x + -1, 16);
        }
        if (angle == 1) {
            this->unflag(y, x, 4);
            this->unflag(y + 1, x + 1, 64);
        }
        if (angle == 2) {
            this->unflag(y, x, 16);
            this->unflag(y - 1, x - -1, 1);
        }
        if (angle == 3) {
            this->unflag(y, x, 64);
            this->unflag(y - 1, x + -1, 4);
        }
    }
    if (shape == 2) {
        if (angle == 0) {
            this->unflag(y, x, 130);
            this->unflag(y, x - 1, 8);
            this->unflag(y + 1, x, 32);
        }
        if (angle == 1) {
            this->unflag(y, x, 10);
            this->unflag(y + 1, x, 32);
            this->unflag(y, x + 1, 128);
        }
        if (angle == 2) {
            this->unflag(y, x, 40);
            this->unflag(y, x + 1, 128);
            this->unflag(y - 1, x, 2);
        }
        if (angle == 3) {
            this->unflag(y, x, 160);
            this->unflag(y - 1, x, 2);
            this->unflag(y, x - 1, 8);
        }
    }
    if (blockProjectiles) {
        if (shape == 0) {
            if (angle == 0) {
                this->unflag(y, x, 65536);
                this->unflag(y, x - 1, 4096);
            }
            if (angle == 1) {
                this->unflag(y, x, 1024);
                this->unflag(y + 1, x, 16384);
            }
            if (angle == 2) {
                this->unflag(y, x, 4096);
                this->unflag(y, x + 1, 65536);
            }
            if (angle == 3) {
                this->unflag(y, x, 16384);
                this->unflag(y - 1, x, 1024);
            }
        }
        if ((shape == 1) || (shape == 3)) {
            if (angle == 0) {
                this->unflag(y, x, 512);
                this->unflag(y + 1, x + -1, 8192);
            }
            if (angle == 1) {
                this->unflag(y, x, 2048);
                this->unflag(y + 1, x - -1, 32768);
            }
            if (angle == 2) {
                this->unflag(y, x, 8192);
                this->unflag(y - 1, x + 1, 512);
            }
            if (angle == 3) {
                this->unflag(y, x, 32768);
                this->unflag(y - 1, x + -1, 2048);
            }
        }
        if (shape == 2) {
            if (angle == 0) {
                this->unflag(y, x, 66560);
                this->unflag(y, x - 1, 4096);
                this->unflag(y + 1, x, 16384);
            }
            if (angle == 1) {
                this->unflag(y, x, 5120);
                this->unflag(y + 1, x, 16384);
                this->unflag(y, x + 1, 65536);
            }
            if (angle == 2) {
                this->unflag(y, x, 20480);
                this->unflag(y, x + 1, 65536);
                this->unflag(y - 1, x, 1024);
            }
            if (angle == 3) {
                this->unflag(y, x, 81920);
                this->unflag(y - 1, x, 1024);
                this->unflag(y, x - 1, 4096);
            }
        }
    }
}

// client!mj.a (IIIZII)V
void CollisionMap::flagWall(jint angle, jint shape, jboolean blocksProjectiles, jint startY, jint startX) {
    jint x = startX - this->xOffset;
    jint y = startY - this->yOffset;
    if (shape == 0) {
        if (angle == 0) {
            this->flag(128, x, y);
            this->flag(8, x - 1, y);
        }
        if (angle == 1) {
            this->flag(2, x, y);
            this->flag(32, x, y + 1);
        }
        if (angle == 2) {
            this->flag(8, x, y);
            this->flag(128, x + 1, y);
        }
        if (angle == 3) {
            this->flag(32, x, y);
            this->flag(2, x, y - 1);
        }
    }
    if ((shape == 1) || (shape == 3)) {
        if (angle == 0) {
            this->flag(1, x, y);
            this->flag(16, x - 1, y + 1);
        }
        if (angle == 1) {
            this->flag(4, x, y);
            this->flag(64, x + 1, y + 1);
        }
        if (angle == 2) {
            this->flag(16, x, y);
            this->flag(1, x + 1, y + -1);
        }
        if (angle == 3) {
            this->flag(64, x, y);
            this->flag(4, x - 1, y + -1);
        }
    }
    if (shape == 2) {
        if (angle == 0) {
            this->flag(130, x, y);
            this->flag(8, x - 1, y);
            this->flag(32, x, y + 1);
        }
        if (angle == 1) {
            this->flag(10, x, y);
            this->flag(32, x, y + 1);
            this->flag(128, x + 1, y);
        }
        if (angle == 2) {
            this->flag(40, x, y);
            this->flag(128, x + 1, y);
            this->flag(2, x, y - 1);
        }
        if (angle == 3) {
            this->flag(160, x, y);
            this->flag(2, x, y - 1);
            this->flag(8, x - 1, y);
        }
    }
    if (blocksProjectiles) {
        if (shape == 0) {
            if (angle == 0) {
                this->flag(65536, x, y);
                this->flag(4096, x - 1, y);
            }
            if (angle == 1) {
                this->flag(1024, x, y);
                this->flag(16384, x, y + 1);
            }
            if (angle == 2) {
                this->flag(4096, x, y);
                this->flag(65536, x + 1, y);
            }
            if (angle == 3) {
                this->flag(16384, x, y);
                this->flag(1024, x, y - 1);
            }
        }
        if ((shape == 1) || (shape == 3)) {
            if (angle == 0) {
                this->flag(512, x, y);
                this->flag(8192, x - 1, y + 1);
            }
            if (angle == 1) {
                this->flag(2048, x, y);
                this->flag(32768, x + 1, y + 1);
            }
            if (angle == 2) {
                this->flag(8192, x, y);
                this->flag(512, x + 1, y + -1);
            }
            if (angle == 3) {
                this->flag(32768, x, y);
                this->flag(2048, x - 1, y - 1);
            }
        }
        if (shape == 2) {
            if (angle == 0) {
                this->flag(66560, x, y);
                this->flag(4096, x - 1, y);
                this->flag(16384, x, y + 1);
            }
            if (angle == 1) {
                this->flag(5120, x, y);
                this->flag(16384, x, y + 1);
                this->flag(65536, x + 1, y);
            }
            if (angle == 2) {
                this->flag(20480, x, y);
                this->flag(65536, x + 1, y);
                this->flag(1024, x, y - 1);
            }
            if (angle == 3) {
                this->flag(81920, x, y);
                this->flag(1024, x, y - 1);
                this->flag(4096, x - 1, y);
            }
        }
    }
}

// client!mj.a (IIIIIIIIB)Z
jboolean CollisionMap::isInsideRect(jint srcWidth, jint destWidth, jint destX, jint destHeight, jint srcY, jint destY, jint srcHeight, jint srcX) {
    if (destWidth + destX > srcX && destX < srcWidth + srcX) {
        return destHeight + destY > srcY && srcHeight + srcY > destY;
    } else {
        return false;
    }
}

// client!mj.a (IIZIIIII)Z
jboolean CollisionMap::isAtWall(jint srcY, jint destX, jint destY, jint srcX, jint destType, jint size, jint destAngle) {
    if (size == 1) {
        if (destX == srcX && destY == srcY) {
            return true;
        }
    } else if (destX <= srcX && destX + size - 1 >= srcX && srcY <= size + srcY - 1) {
        return true;
    }
    jint endY = destY - this->yOffset;
    jint startX = srcX - this->xOffset;
    jint startY = srcY - this->yOffset;
    jint endX = destX - this->xOffset;
    if (size == 1) {
        if (destType == 0) {
            if (destAngle == 0) {
                if (endX == startX - 1 && endY == startY) {
                    return true;
                }
                if (endX == startX && startY + 1 == endY && (this->flags[endX][endY] & 0x12C0120) == 0) {
                    return true;
                }
                if (startX == endX && startY - 1 == endY && (this->flags[endX][endY] & 0x12C0102) == 0) {
                    return true;
                }
            } else if (destAngle == 1) {
                if (startX == endX && endY == startY + 1) {
                    return true;
                }
                if (startX - 1 == endX && startY == endY && (this->flags[endX][endY] & 0x12C0108) == 0) {
                    return true;
                }
                if (endX == startX + 1 && endY == startY && (this->flags[endX][endY] & 0x12C0180) == 0) {
                    return true;
                }
            } else if (destAngle == 2) {
                if (startX + 1 == endX && endY == startY) {
                    return true;
                }
                if (startX == endX && endY == startY + 1 && (this->flags[endX][endY] & 0x12C0120) == 0) {
                    return true;
                }
                if (startX == endX && startY - 1 == endY && (this->flags[endX][endY] & 0x12C0102) == 0) {
                    return true;
                }
            } else if (destAngle == 3) {
                if (endX == startX && startY - 1 == endY) {
                    return true;
                }
                if (startX - 1 == endX && startY == endY && (this->flags[endX][endY] & 0x12C0108) == 0) {
                    return true;
                }
                if (startX + 1 == endX && endY == startY && (this->flags[endX][endY] & 0x12C0180) == 0) {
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
                if (endX == startX + 1 && endY == startY && (this->flags[endX][endY] & 0x12C0180) == 0) {
                    return true;
                }
                if (startX == endX && endY == startY - 1 && (this->flags[endX][endY] & 0x12C0102) == 0) {
                    return true;
                }
            } else if (destAngle == 1) {
                if (endX == startX - 1 && startY == endY && (this->flags[endX][endY] & 0x12C0108) == 0) {
                    return true;
                }
                if (startX == endX && startY + 1 == endY) {
                    return true;
                }
                if (endX == startX + 1 && startY == endY) {
                    return true;
                }
                if (startX == endX && endY == startY - 1 && (this->flags[endX][endY] & 0x12C0102) == 0) {
                    return true;
                }
            } else if (destAngle == 2) {
                if (endX == startX - 1 && startY == endY && (this->flags[endX][endY] & 0x12C0108) == 0) {
                    return true;
                }
                if (startX == endX && endY == startY + 1 && (this->flags[endX][endY] & 0x12C0120) == 0) {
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
                if (endX == startX && startY + 1 == endY && (this->flags[endX][endY] & 0x12C0120) == 0) {
                    return true;
                }
                if (endX == startX + 1 && startY == endY && (this->flags[endX][endY] & 0x12C0180) == 0) {
                    return true;
                }
                if (endX == startX && endY == startY - 1) {
                    return true;
                }
            }
        }
        if (destType == 9) {
            if (endX == startX && startY + 1 == endY && (this->flags[endX][endY] & 0x20) == 0) {
                return true;
            }
            if (endX == startX && endY == startY - 1 && (this->flags[endX][endY] & 0x2) == 0) {
                return true;
            }
            if (endX == startX - 1 && endY == startY && (this->flags[endX][endY] & 0x8) == 0) {
                return true;
            }
            return startX + 1 == endX && startY == endY && (this->flags[endX][endY] & 0x80) == 0;
        }
    } else {
        jint x1 = size + endX - 1;
        jint y1 = endY + size - 1;
        if (destType == 0) {
            if (destAngle == 0) {
                if (endX == startX - size && endY <= startY && startY <= y1) {
                    return true;
                }
                if (endX <= startX && x1 >= startX && startY + 1 == endY && (this->flags[startX][endY] & 0x12C0120) == 0) {
                    return true;
                }
                if (endX <= startX && x1 >= startX && startY - size == endY && (this->flags[startX][y1] & 0x12C0102) == 0) {
                    return true;
                }
            } else if (destAngle == 1) {
                if (startX >= endX && startX <= x1 && startY + 1 == endY) {
                    return true;
                }
                if (endX == startX - size && endY <= startY && y1 >= startY && (this->flags[x1][startY] & 0x12C0108) == 0) {
                    return true;
                }
                if (endX == startX + 1 && endY <= startY && y1 >= startY && (this->flags[endX][startY] & 0x12C0180) == 0) {
                    return true;
                }
            } else if (destAngle == 2) {
                if (startX + 1 == endX && endY <= startY && startY <= y1) {
                    return true;
                }
                if (startX >= endX && x1 >= startX && endY == startY + 1 && (this->flags[startX][endY] & 0x12C0120) == 0) {
                    return true;
                }
                if (startX >= endX && x1 >= startX && startY - size == endY && (this->flags[startX][y1] & 0x12C0102) == 0) {
                    return true;
                }
            } else if (destAngle == 3) {
                if (endX <= startX && x1 >= startX && startY - size == endY) {
                    return true;
                }
                if (endX == startX - size && startY >= endY && y1 >= startY && (this->flags[x1][startY] & 0x12C0108) == 0) {
                    return true;
                }
                if (startX + 1 == endX && endY <= startY && startY <= y1 && (this->flags[endX][startY] & 0x12C0180) == 0) {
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
                if (startX + 1 == endX && startY >= endY && startY <= y1 && (this->flags[endX][startY] & 0x12C0180) == 0) {
                    return true;
                }
                if (startX >= endX && x1 >= startX && startY - size == endY && (this->flags[startX][y1] & 0x12C0102) == 0) {
                    return true;
                }
            } else if (destAngle == 1) {
                if (endX == startX - size && startY >= endY && startY <= y1 && (this->flags[x1][startY] & 0x12C0108) == 0) {
                    return true;
                }
                if (endX <= startX && x1 >= startX && endY == startY + 1) {
                    return true;
                }
                if (startX + 1 == endX && startY >= endY && startY <= y1) {
                    return true;
                }
                if (startX >= endX && startX <= x1 && endY == startY - size && (this->flags[startX][y1] & 0x12C0102) == 0) {
                    return true;
                }
            } else if (destAngle == 2) {
                if (startX - size == endX && endY <= startY && y1 >= startY && (this->flags[x1][startY] & 0x12C0108) == 0) {
                    return true;
                }
                if (endX <= startX && startX <= x1 && endY == startY + 1 && (this->flags[startX][endY] & 0x12C0120) == 0) {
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
                if (endX <= startX && startX <= x1 && startY + 1 == endY && (this->flags[startX][endY] & 0x12C0120) == 0) {
                    return true;
                }
                if (endX == startX + 1 && startY >= endY && startY <= y1 && (this->flags[endX][startY] & 0x12C0180) == 0) {
                    return true;
                }
                if (endX <= startX && x1 >= startX && startY - size == endY) {
                    return true;
                }
            }
        }
        if (destType == 9) {
            if (endX <= startX && startX <= x1 && endY == startY + 1 && (this->flags[startX][endY] & 0x12C0120) == 0) {
                return true;
            }
            if (startX >= endX && startX <= x1 && endY == startY - size && (this->flags[startX][y1] & 0x12C0102) == 0) {
                return true;
            }
            if (startX - size == endX && startY >= endY && startY <= y1 && (this->flags[x1][startY] & 0x12C0108) == 0) {
                return true;
            }
            return endX == startX + 1 && startY >= endY && y1 >= startY && (this->flags[endX][startY] & 0x12C0180) == 0;
        }
    }
    return false;
}

// client!mj.a (IZBIII)V
void CollisionMap::flagScenery(jint startX, jboolean blocksProjectiles, jint startY, jint sizeX, jint sizeY) {
    jint y = startY - this->yOffset;
    jint x = startX - this->xOffset;
    jint flags = 256;
    if (blocksProjectiles) {
        flags = 131328;
    }
    for (jint x0 = x; x0 < x + sizeX; x0++) {
        if (x0 >= 0 && x0 < this->width) {
            for (jint y0 = y; y0 < sizeY + y; y0++) {
                if (y0 >= 0 && this->length > y0) {
                    this->flag(flags, x0, y0);
                }
            }
        }
    }
}

// client!mj.a (IBII)V
void CollisionMap::flag(jint flags, jint x, jint y) {
    this->flags[x][y] |= flags;
}

// client!mj.a (IIIIIIII)Z
jboolean CollisionMap::isAtWallDecor(jint srcY, jint destType, jint srcX, jint destY, jint size, jint destAngle, jint destX) {
    if (size == 1) {
        if (srcX == destX && srcY == destY) {
            return true;
        }
    } else if (destX <= srcX && size + destX - 1 >= srcX && srcY + size - 1 >= srcY) {
        return true;
    }
    jint endX = destX - this->xOffset;
    jint startY = srcY - this->yOffset;
    jint startX = srcX - this->xOffset;
    jint endY = destY - this->yOffset;
    if (size == 1) {
        if ((destType == 6) || (destType == 7)) {
            if (destType == 7) {
                destAngle = (destAngle + 2) & 0x3;
            }
            if (destAngle == 0) {
                if (endX == startX + 1 && startY == endY && (this->flags[endX][endY] & 0x80) == 0) {
                    return true;
                }
                if (startX == endX && endY == startY - 1 && (this->flags[endX][endY] & 0x2) == 0) {
                    return true;
                }
            } else if (destAngle == 1) {
                if (endX == startX - 1 && startY == endY && (this->flags[endX][endY] & 0x8) == 0) {
                    return true;
                }
                if (startX == endX && endY == startY - 1 && (this->flags[endX][endY] & 0x2) == 0) {
                    return true;
                }
            } else if (destAngle == 2) {
                if (endX == startX - 1 && endY == startY && (this->flags[endX][endY] & 0x8) == 0) {
                    return true;
                }
                if (startX == endX && startY + 1 == endY && (this->flags[endX][endY] & 0x20) == 0) {
                    return true;
                }
            } else if (destAngle == 3) {
                if (endX == startX + 1 && endY == startY && (this->flags[endX][endY] & 0x80) == 0) {
                    return true;
                }
                if (startX == endX && endY == startY + 1 && (this->flags[endX][endY] & 0x20) == 0) {
                    return true;
                }
            }
        }
        if (destType == 8) {
            if (endX == startX && startY + 1 == endY && (this->flags[endX][endY] & 0x20) == 0) {
                return true;
            }
            if (endX == startX && startY - 1 == endY && (this->flags[endX][endY] & 0x2) == 0) {
                return true;
            }
            if (startX - 1 == endX && endY == startY && (this->flags[endX][endY] & 0x8) == 0) {
                return true;
            }
            return endX == startX + 1 && startY == endY && (this->flags[endX][endY] & 0x80) == 0;
        }
    } else {
        jint x1 = endX + size - 1;
        jint y1 = endY + size - 1;
        if ((destType == 6) || (destType == 7)) {
            if (destType == 7) {
                destAngle = (destAngle + 2) & 0x3;
            }
            if (destAngle == 0) {
                if (startX + 1 == endX && endY <= startY && startY <= y1 && (this->flags[endX][startY] & 0x80) == 0) {
                    return true;
                }
                if (startX >= endX && x1 >= startX && startY - size == endY && (this->flags[startX][y1] & 0x2) == 0) {
                    return true;
                }
            } else if (destAngle == 1) {
                if (startX - size == endX && startY >= endY && y1 >= startY && (this->flags[x1][startY] & 0x8) == 0) {
                    return true;
                }
                if (startX >= endX && x1 >= startX && startY - size == endY && (this->flags[startX][y1] & 0x2) == 0) {
                    return true;
                }
            } else if (destAngle == 2) {
                if (endX == startX - size && startY >= endY && startY <= y1 && (this->flags[x1][startY] & 0x8) == 0) {
                    return true;
                }
                if (endX <= startX && startX <= x1 && endY == startY + 1 && (this->flags[startX][endY] & 0x20) == 0) {
                    return true;
                }
            } else if (destAngle == 3) {
                if (startX + 1 == endX && endY <= startY && startY <= y1 && (this->flags[endX][startY] & 0x80) == 0) {
                    return true;
                }
                if (startX >= endX && startX <= x1 && endY == startY + 1 && (this->flags[startX][endY] & 0x20) == 0) {
                    return true;
                }
            }
        }
        if (destType == 8) {
            if (endX <= startX && x1 >= startX && endY == startY + 1 && (this->flags[startX][endY] & 0x20) == 0) {
                return true;
            }
            if (startX >= endX && x1 >= startX && endY == startY - size && (this->flags[startX][y1] & 0x2) == 0) {
                return true;
            }
            if (endX == startX - size && endY <= startY && y1 >= startY && (this->flags[x1][startY] & 0x8) == 0) {
                return true;
            }
            return endX == startX + 1 && startY >= endY && startY <= y1 && (this->flags[endX][startY] & 0x80) == 0;
        }
    }
    return false;
}

// client!mj.a (IIIIZIIIII)Z
jboolean CollisionMap::isOutsideRect(jint destX, jint destY, jint destWidth, jint destBlockedSides, jint destHeight, jint srcX, jint srcY, jint srcWidth, jint srcHeight) {
    jint srcRight = srcX + srcWidth;
    jint srcTop = srcY + srcHeight;
    jint destRight = destWidth + destX;
    jint destTop = destY + destHeight;
    jint i = 0;
    jint limit = 0;
    if (srcX >= destX && srcX < destRight) {
        if (srcTop == destY && (destBlockedSides & 0x4) == 0) {
            i = srcX;
            limit = destRight >= srcRight ? srcRight : destRight;
            while (limit > i) {
                if ((this->flags[i - this->xOffset][srcTop - this->yOffset - 1] & 0x2) == 0) {
                    return true;
                }
                i++;
            }
        } else if (destTop == srcY && (destBlockedSides & 0x1) == 0) {
            i = srcX;
            limit = srcRight > destRight ? destRight : srcRight;
            while (limit > i) {
                if ((this->flags[i - this->xOffset][srcY - this->yOffset] & 0x20) == 0) {
                    return true;
                }
                i++;
            }
        }
    } else if (srcRight > destX && srcRight <= destRight) {
        if (destY == srcTop && (destBlockedSides & 0x4) == 0) {
            for (i = destX; i < srcRight; i++) {
                if ((this->flags[i - this->xOffset][srcTop - this->yOffset - 1] & 0x2) == 0) {
                    return true;
                }
            }
        } else if (srcY == destTop && (destBlockedSides & 0x1) == 0) {
            for (i = destX; i < srcRight; i++) {
                if ((this->flags[i - this->xOffset][srcY - this->yOffset] & 0x20) == 0) {
                    return true;
                }
            }
        }
    } else if (srcY >= destY && destTop > srcY) {
        if (srcRight == destX && (destBlockedSides & 0x8) == 0) {
            i = srcY;
            limit = destTop >= srcTop ? srcTop : destTop;
            while (i < limit) {
                if ((this->flags[srcRight - this->xOffset - 1][i - this->yOffset] & 0x8) == 0) {
                    return true;
                }
                i++;
            }
        } else if (srcX == destRight && (destBlockedSides & 0x2) == 0) {
            i = srcY;
            limit = destTop < srcTop ? destTop : srcTop;
            while (i < limit) {
                if ((this->flags[srcX - this->xOffset][i - this->yOffset] & 0x80) == 0) {
                    return true;
                }
                i++;
            }
        }
    } else if (destY < srcTop && destTop >= srcTop) {
        if (srcRight == destX && (destBlockedSides & 0x8) == 0) {
            for (i = destY; i < srcTop; i++) {
                if ((this->flags[srcRight - this->xOffset - 1][i - this->yOffset] & 0x8) == 0) {
                    return true;
                }
            }
        } else if (destRight == srcX && (destBlockedSides & 0x2) == 0) {
            for (i = destY; i < srcTop; i++) {
                if ((this->flags[srcX - this->xOffset][i - this->yOffset] & 0x80) == 0) {
                    return true;
                }
            }
        }
    }
    return false;
}

// client!mj.a (I)V
void CollisionMap::clear() {
    for (jint x = 0; x < this->width; x++) {
        for (jint y = 0; y < this->length; y++) {
            if ((x == 0) || (y == 0) || (x >= this->width - 5) || (this->length - 5 <= y)) {
                this->flags[x][y] = 16777215;
            } else {
                this->flags[x][y] = 16777216;
            }
        }
    }
}

// client!mj.a (III)V
void CollisionMap::flagTile(jint startY, jint startX) {
    jint y = startY - this->yOffset;
    jint x = startX - this->xOffset;
    this->flags[x][y] |= 0x200000;
}

// client!mj.a (ZIIIIIIII)Z
jboolean CollisionMap::isInsideOrOutsideRect(jint destX, jint y, jint x, jint size, jint destWidth, jint destBlockedSides, jint destY, jint destLength) {
    if (size > 1) {
        return this->isInsideRect(size, destWidth, destX, destLength, y, destY, size, x) || this->isOutsideRect(destX, destY, destWidth, destBlockedSides, destLength, x, y, size, size);
    }
    jint destX1 = destWidth + destX - 1;
    jint destY1 = destY + destLength - 1;
    if (destX <= x && destX1 >= x && destY <= y && y <= destY1) {
        return true;
    } else if (destX - 1 == x && y >= destY && y <= destY1 && (this->flags[x - this->xOffset][y - this->yOffset] & 0x8) == 0 && (destBlockedSides & 0x8) == 0) {
        return true;
    } else if (x == destX1 + 1 && destY <= y && destY1 >= y && (this->flags[x - this->xOffset][y - this->yOffset] & 0x80) == 0 && (destBlockedSides & 0x2) == 0) {
        return true;
    } else if (y == destY - 1 && destX <= x && destX1 >= x && (this->flags[x - this->xOffset][y - this->yOffset] & 0x2) == 0 && (destBlockedSides & 0x4) == 0) {
        return true;
    } else {
        return y == destY1 + 1 && x >= destX && destX1 >= x && (this->flags[x - this->xOffset][y - this->yOffset] & 0x20) == 0 && (destBlockedSides & 0x1) == 0;
    }
}

// client!mj.a (IBI)V
void CollisionMap::unflagGroundDecor(jint startY, jint startX) {
    jint x = startX - this->xOffset;
    jint y = startY - this->yOffset;
    this->flags[x][y] &= -262145;
}

// client!mj.b (IIIII)Z
jboolean CollisionMap::isPathClear(jint srcY, jint destX, jint destY, jint srcX) {
    if (srcX == destX && srcY == destY) {
        return true;
    }
    jint dy = destY - this->yOffset;
    jint dx = destX - this->xOffset;
    if ((dx < 0) || (this->width <= dx) || (dy < 0) || (dy >= this->length)) {
        return false;
    }
    jint sy = srcY - this->yOffset;
    jint sx = srcX - this->xOffset;
    jint absDx = 0;
    if (dx > sx) {
        absDx = dx - sx;
    } else {
        absDx = sx - dx;
    }
    jint absDy = 0;
    if (dy <= sy) {
        absDy = sy - dy;
    } else {
        absDy = dy - sy;
    }
    jint step = 0;
    jint accumulator = 0;
    if (absDx <= absDy) {
        accumulator = 32768;
        step = jvm::idiv(absDx * 65536, absDy);
        while (sy != dy) {
            if (dy > sy) {
                if ((this->flags[sx][sy] & 0x12C0102) != 0) {
                    return false;
                }
                sy++;
            } else if (dy < sy) {
                if ((this->flags[sx][sy] & 0x12C0120) != 0) {
                    return false;
                }
                sy--;
            }
            accumulator += step;
            if (accumulator >= 65536) {
                accumulator -= 65536;
                if (sx < dx) {
                    if ((this->flags[sx][sy] & 0x12C0108) != 0) {
                        return false;
                    }
                    sx++;
                } else if (sx > dx) {
                    if ((this->flags[sx][sy] & 0x12C0180) != 0) {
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
                if ((this->flags[sx][sy] & 0x12C0108) != 0) {
                    return false;
                }
                sx++;
            } else if (dx < sx) {
                if ((this->flags[sx][sy] & 0x12C0180) != 0) {
                    return false;
                }
                sx--;
            }
            accumulator += step;
            if (accumulator >= 65536) {
                accumulator -= 65536;
                if (sy < dy) {
                    if ((this->flags[sx][sy] & 0x12C0102) != 0) {
                        return false;
                    }
                    sy++;
                } else if (dy < sy) {
                    if ((this->flags[sx][sy] & 0x12C0120) != 0) {
                        return false;
                    }
                    sy--;
                }
            }
        }
    }
    return (this->flags[dx][dy] & 0x1240100) == 0;
}

// client!mj.a (BIII)V
void CollisionMap::unflag(jint y, jint x, jint flags) {
    this->flags[x][y] &= ~flags;
}

// client!mj.a (IIIZIII)V
void CollisionMap::unflagScenery(jint startX, jint width, jboolean blockProjectiles, jint angle, jint length, jint startY) {
    jint x = startX - this->xOffset;
    jint y = startY - this->yOffset;
    jint flags = 256;
    if (blockProjectiles) {
        flags = 131328;
    }
    jint temp = 0;
    if ((angle == 1) || (angle == 3)) {
        temp = width;
        width = length;
        length = temp;
    }
    for (jint x0 = x; x0 < x + width; x0++) {
        if (x0 >= 0 && x0 < this->width) {
            for (jint y0 = y; y0 < length + y; y0++) {
                if (y0 >= 0 && this->length > y0) {
                    this->unflag(y0, x0, flags);
                }
            }
        }
    }
}

// client!mj.b (III)V
void CollisionMap::flagGroundDecor(jint startX, jint startY) {
    jint y = startY - this->yOffset;
    jint x = startX - this->xOffset;
    this->flags[x][y] |= 0x40000;
}


} // namespace rt4
