#include "rt4/PathFinder.h"

#include "rt4/ClientProt.h"
#include "rt4/CollisionMap.h"
#include "rt4/Cross.h"
#include "rt4/LocType.h"
#include "rt4/LocTypeList.h"
#include "rt4/Mouse.h"
#include "rt4/PathingEntity.h"
#include "rt4/Player.h"
#include "rt4/PlayerList.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

jvm::JArray<jvm::Ref<CollisionMap> > PathFinder::collisionMaps;
jvm::JArray<jvm::JArray<int> > PathFinder::parents;
jvm::JArray<jvm::JArray<int> > PathFinder::costs;
jvm::JArray<int> PathFinder::queueX;
jvm::JArray<int> PathFinder::queueY;
int PathFinder::approximateDestination = 0;

PathFinder::PathFinder() {
}

PathFinder::~PathFinder() {
}

bool PathFinder::findPath(int srcY, int locAngle, int locSizeY, bool approx, int blockAccessFlags, int destX, int locSizeX, int locShape, int moveType, int destY, int srcX) {
    if (PlayerList::self->getSize() == 2) {
        return findPath2(locSizeX, locShape, blockAccessFlags, srcY, destY, approx, locSizeY, locAngle, destX, moveType, srcX);
    } else if (PlayerList::self->getSize() <= 2) {
        return findPathN(destX, blockAccessFlags, srcX, destY, moveType, locSizeY, locAngle, approx, locShape, srcY, locSizeX);
    } else {
        return findPath1(destY, locSizeX, moveType, locAngle, PlayerList::self->getSize(), destX, locShape, blockAccessFlags, srcX, locSizeY, approx, srcY);
    }
}

bool PathFinder::findPath2(int locSizeX, int locShape, int blockAccessFlags, int srcY, int destY, bool approx, int locSizeY, int locAngle, int destX, int moveType, int srcX) {
    int x = 0;
    int y = 0;
    for (x = 0; x < 104; x++) {
        for (y = 0; y < 104; y++) {
            parents[x][y] = 0;
            costs[x][y] = 99999999;
        }
    }
    parents[srcX][srcY] = 99;
    costs[srcX][srcY] = 0;
    y = srcY;
    x = srcX;
    int8_t initialIndex = (int8_t)0;
    queueX[0] = srcX;
    bool reachedDest = false;
    int queueReaderIndex = 0;
    int queueWriterIndex = initialIndex + 1;
    queueY[0] = srcY;
    jvm::JArray<jvm::JArray<int> > flags = collisionMaps[Player::plane]->flags;
    int cost = 0;
    while (queueReaderIndex != queueWriterIndex) {
        x = queueX[queueReaderIndex];
        y = queueY[queueReaderIndex];
        queueReaderIndex = (queueReaderIndex + 1) & 0xFFF;
        if (destX == x && destY == y) {
            reachedDest = true;
            break;
        }
        if (locShape != 0) {
            if (((locShape < 5) || (locShape == 10)) && PathFinder::collisionMaps[Player::plane]->isAtWall(destY, x, y, destX, locShape - 1, 2, locAngle)) {
                reachedDest = true;
                break;
            }
            if (locShape < 10 && PathFinder::collisionMaps[Player::plane]->isAtWallDecor(destY, locShape - 1, destX, y, 2, locAngle, x)) {
                reachedDest = true;
                break;
            }
        }
        if (locSizeX != 0 && locSizeY != 0 && PathFinder::collisionMaps[Player::plane]->isInsideOrOutsideRect(destX, y, x, 2, locSizeX, blockAccessFlags, destY, locSizeY)) {
            reachedDest = true;
            break;
        }
        cost = costs[x][y] + 1;
        if (x > 0 && PathFinder::parents[x - 1][y] == 0 && (flags[x - 1][y] & 0x12C010E) == 0 && (flags[x - 1][y + 1] & 0x12C0138) == 0) {
            queueX[queueWriterIndex] = x - 1;
            queueY[queueWriterIndex] = y;
            queueWriterIndex = (queueWriterIndex + 1) & 0xFFF;
            parents[x - 1][y] = 2;
            costs[x - 1][y] = cost;
        }
        if (x < 102 && PathFinder::parents[x + 1][y] == 0 && (flags[x + 2][y] & 0x12C0183) == 0 && (flags[x + 2][y + 1] & 0x12C01E0) == 0) {
            queueX[queueWriterIndex] = x + 1;
            queueY[queueWriterIndex] = y;
            queueWriterIndex = (queueWriterIndex + 1) & 0xFFF;
            parents[x + 1][y] = 8;
            costs[x + 1][y] = cost;
        }
        if (y > 0 && PathFinder::parents[x][y - 1] == 0 && (flags[x][y - 1] & 0x12C010E) == 0 && (flags[x + 1][y - 1] & 0x12C0183) == 0) {
            queueX[queueWriterIndex] = x;
            queueY[queueWriterIndex] = y - 1;
            parents[x][y - 1] = 1;
            costs[x][y - 1] = cost;
            queueWriterIndex = (queueWriterIndex + 1) & 0xFFF;
        }
        if (y < 102 && PathFinder::parents[x][y + 1] == 0 && (flags[x][y + 2] & 0x12C0138) == 0 && (flags[x + 1][y + 2] & 0x12C01E0) == 0) {
            queueX[queueWriterIndex] = x;
            queueY[queueWriterIndex] = y + 1;
            parents[x][y + 1] = 4;
            queueWriterIndex = (queueWriterIndex + 1) & 0xFFF;
            costs[x][y + 1] = cost;
        }
        if (x > 0 && y > 0 && PathFinder::parents[x - 1][y - 1] == 0 && (flags[x - 1][y] & 0x12C0138) == 0 && (flags[x - 1][y - 1] & 0x12C010E) == 0 && (flags[x][y - 1] & 0x12C0183) == 0) {
            queueX[queueWriterIndex] = x - 1;
            queueY[queueWriterIndex] = y - 1;
            parents[x - 1][y - 1] = 3;
            costs[x - 1][y - 1] = cost;
            queueWriterIndex = (queueWriterIndex + 1) & 0xFFF;
        }
        if (x < 102 && y > 0 && PathFinder::parents[x + 1][y - 1] == 0 && (flags[x + 1][y - 1] & 0x12C010E) == 0 && (flags[x + 2][y - 1] & 0x12C0183) == 0 && (flags[x + 2][y] & 0x12C01E0) == 0) {
            queueX[queueWriterIndex] = x + 1;
            queueY[queueWriterIndex] = y - 1;
            queueWriterIndex = (queueWriterIndex + 1) & 0xFFF;
            parents[x + 1][y - 1] = 9;
            costs[x + 1][y - 1] = cost;
        }
        if (x > 0 && y < 102 && PathFinder::parents[x - 1][y + 1] == 0 && (flags[x - 1][y + 1] & 0x12C010E) == 0 && (flags[x - 1][y + 2] & 0x12C0138) == 0 && (flags[x][y + 2] & 0x12C01E0) == 0) {
            queueX[queueWriterIndex] = x - 1;
            queueY[queueWriterIndex] = y + 1;
            parents[x - 1][y + 1] = 6;
            costs[x - 1][y + 1] = cost;
            queueWriterIndex = (queueWriterIndex + 1) & 0xFFF;
        }
        if (x < 102 && y < 102 && PathFinder::parents[x + 1][y + 1] == 0 && (flags[x + 1][y + 2] & 0x12C0138) == 0 && (flags[x + 2][y + 2] & 0x12C01E0) == 0 && (flags[x + 2][y + 1] & 0x12C0183) == 0) {
            queueX[queueWriterIndex] = x + 1;
            queueY[queueWriterIndex] = y + 1;
            queueWriterIndex = (queueWriterIndex + 1) & 0xFFF;
            parents[x + 1][y + 1] = 12;
            costs[x + 1][y + 1] = cost;
        }
    }
    approximateDestination = 0;
    int bestCost = 0;
    if (!reachedDest) {
        if (!approx) {
            return false;
        }
        cost = 1000;
        bestCost = 100;
        for (int scanX = destX - 10; scanX <= destX + 10; scanX++) {
            for (int scanY = destY - 10; scanY <= destY + 10; scanY++) {
                if (scanX >= 0 && scanY >= 0 && scanX < 104 && scanY < 104 && PathFinder::costs[scanX][scanY] < 100) {
                    int dx = 0;
                    int dy = 0;
                    if (scanX < destX) {
                        dx = destX - scanX;
                    } else if (scanX > locSizeX + destX - 1) {
                        dx = scanX + 1 - locSizeX - destX;
                    }
                    if (destY > scanY) {
                        dy = destY - scanY;
                    } else if (scanY > destY + locSizeY - 1) {
                        dy = scanY + 1 - destY - locSizeY;
                    }
                    int distSq = dx * dx + dy * dy;
                    if ((distSq < cost) || (cost == distSq && PathFinder::costs[scanX][scanY] < bestCost)) {
                        y = scanY;
                        bestCost = costs[scanX][scanY];
                        cost = distSq;
                        x = scanX;
                    }
                }
            }
        }
        if (cost == 1000) {
            return false;
        }
        if (srcX == x && y == srcY) {
            return false;
        }
        approximateDestination = 1;
    }
    int8_t initialBacktrackIndex = (int8_t)0;
    queueX[0] = x;
    queueReaderIndex = initialBacktrackIndex + 1;
    queueY[0] = y;
    cost = bestCost = parents[x][y];
    while ((srcX != x) || (srcY != y)) {
        if (bestCost != cost) {
            queueX[queueReaderIndex] = x;
            queueY[queueReaderIndex++] = y;
            bestCost = cost;
        }
        if ((cost & 0x2) != 0) {
            x++;
        } else if ((cost & 0x8) != 0) {
            x--;
        }
        if ((cost & 0x1) != 0) {
            y++;
        } else if ((cost & 0x4) != 0) {
            y--;
        }
        cost = parents[x][y];
    }
    if (queueReaderIndex > 0) {
        ClientProt::sendMovePacket(queueReaderIndex, moveType);
        return true;
    } else {
        return moveType != 1;
    }
}

bool PathFinder::findPathN(int destX, int blockAccessFlags, int srcX, int destY, int moveType, int locSizeY, int locAngle, bool approx, int locShape, int srcY, int locSizeX) {
    int x = 0;
    int y = 0;
    for (x = 0; x < 104; x++) {
        for (y = 0; y < 104; y++) {
            parents[x][y] = 0;
            costs[x][y] = 99999999;
        }
    }
    x = srcX;
    parents[srcX][srcY] = 99;
    y = srcY;
    costs[srcX][srcY] = 0;
    int8_t initialIndex = (int8_t)0;
    bool reachedDest = false;
    int queueReaderIndex = 0;
    queueX[0] = srcX;
    int queueWriterIndex = initialIndex + 1;
    queueY[0] = srcY;
    jvm::JArray<jvm::JArray<int> > flags = collisionMaps[Player::plane]->flags;
    int cost = 0;
    while (queueWriterIndex != queueReaderIndex) {
        y = queueY[queueReaderIndex];
        x = queueX[queueReaderIndex];
        queueReaderIndex = (queueReaderIndex + 1) & 0xFFF;
        if (x == destX && y == destY) {
            reachedDest = true;
            break;
        }
        if (locShape != 0) {
            if (((locShape < 5) || (locShape == 10)) && PathFinder::collisionMaps[Player::plane]->isAtWall(destY, x, y, destX, locShape - 1, 1, locAngle)) {
                reachedDest = true;
                break;
            }
            if (locShape < 10 && PathFinder::collisionMaps[Player::plane]->isAtWallDecor(destY, locShape - 1, destX, y, 1, locAngle, x)) {
                reachedDest = true;
                break;
            }
        }
        if (locSizeX != 0 && locSizeY != 0 && PathFinder::collisionMaps[Player::plane]->isInsideOrOutsideRect(destX, y, x, 1, locSizeX, blockAccessFlags, destY, locSizeY)) {
            reachedDest = true;
            break;
        }
        cost = costs[x][y] + 1;
        if (x > 0 && PathFinder::parents[x - 1][y] == 0 && (flags[x - 1][y] & 0x12C0108) == 0) {
            queueX[queueWriterIndex] = x - 1;
            queueY[queueWriterIndex] = y;
            queueWriterIndex = (queueWriterIndex + 1) & 0xFFF;
            parents[x - 1][y] = 2;
            costs[x - 1][y] = cost;
        }
        if (x < 103 && PathFinder::parents[x + 1][y] == 0 && (flags[x + 1][y] & 0x12C0180) == 0) {
            queueX[queueWriterIndex] = x + 1;
            queueY[queueWriterIndex] = y;
            queueWriterIndex = (queueWriterIndex + 1) & 0xFFF;
            parents[x + 1][y] = 8;
            costs[x + 1][y] = cost;
        }
        if (y > 0 && PathFinder::parents[x][y - 1] == 0 && (flags[x][y - 1] & 0x12C0102) == 0) {
            queueX[queueWriterIndex] = x;
            queueY[queueWriterIndex] = y - 1;
            parents[x][y - 1] = 1;
            queueWriterIndex = (queueWriterIndex + 1) & 0xFFF;
            costs[x][y - 1] = cost;
        }
        if (y < 103 && PathFinder::parents[x][y + 1] == 0 && (flags[x][y + 1] & 0x12C0120) == 0) {
            queueX[queueWriterIndex] = x;
            queueY[queueWriterIndex] = y + 1;
            queueWriterIndex = (queueWriterIndex + 1) & 0xFFF;
            parents[x][y + 1] = 4;
            costs[x][y + 1] = cost;
        }
        if (x > 0 && y > 0 && PathFinder::parents[x - 1][y - 1] == 0 && (flags[x - 1][y - 1] & 0x12C010E) == 0 && (flags[x - 1][y] & 0x12C0108) == 0 && (flags[x][y - 1] & 0x12C0102) == 0) {
            queueX[queueWriterIndex] = x - 1;
            queueY[queueWriterIndex] = y - 1;
            queueWriterIndex = (queueWriterIndex + 1) & 0xFFF;
            parents[x - 1][y - 1] = 3;
            costs[x - 1][y - 1] = cost;
        }
        if (x < 103 && y > 0 && PathFinder::parents[x + 1][y - 1] == 0 && (flags[x + 1][y - 1] & 0x12C0183) == 0 && (flags[x + 1][y] & 0x12C0180) == 0 && (flags[x][y - 1] & 0x12C0102) == 0) {
            queueX[queueWriterIndex] = x + 1;
            queueY[queueWriterIndex] = y - 1;
            queueWriterIndex = (queueWriterIndex + 1) & 0xFFF;
            parents[x + 1][y - 1] = 9;
            costs[x + 1][y - 1] = cost;
        }
        if (x > 0 && y < 103 && PathFinder::parents[x - 1][y + 1] == 0 && (flags[x - 1][y + 1] & 0x12C0138) == 0 && (flags[x - 1][y] & 0x12C0108) == 0 && (flags[x][y + 1] & 0x12C0120) == 0) {
            queueX[queueWriterIndex] = x - 1;
            queueY[queueWriterIndex] = y + 1;
            parents[x - 1][y + 1] = 6;
            queueWriterIndex = (queueWriterIndex + 1) & 0xFFF;
            costs[x - 1][y + 1] = cost;
        }
        if (x < 103 && y < 103 && PathFinder::parents[x + 1][y + 1] == 0 && (flags[x + 1][y + 1] & 0x12C01E0) == 0 && (flags[x + 1][y] & 0x12C0180) == 0 && (flags[x][y + 1] & 0x12C0120) == 0) {
            queueX[queueWriterIndex] = x + 1;
            queueY[queueWriterIndex] = y + 1;
            parents[x + 1][y + 1] = 12;
            queueWriterIndex = (queueWriterIndex + 1) & 0xFFF;
            costs[x + 1][y + 1] = cost;
        }
    }
    approximateDestination = 0;
    int bestCost = 0;
    if (!reachedDest) {
        if (!approx) {
            return false;
        }
        cost = 1000;
        bestCost = 100;
        for (int scanX = destX - 10; scanX <= destX + 10; scanX++) {
            for (int scanY = destY - 10; scanY <= destY + 10; scanY++) {
                if (scanX >= 0 && scanY >= 0 && scanX < 104 && scanY < 104 && PathFinder::costs[scanX][scanY] < 100) {
                    int dy = 0;
                    if (scanY < destY) {
                        dy = destY - scanY;
                    } else if (locSizeY + destY - 1 < scanY) {
                        dy = scanY + 1 - destY - locSizeY;
                    }
                    int dx = 0;
                    if (scanX < destX) {
                        dx = destX - scanX;
                    } else if (scanX > locSizeX + destX - 1) {
                        dx = scanX + 1 - locSizeX - destX;
                    }
                    int distSq = dy * dy + dx * dx;
                    if ((distSq < cost) || (distSq == cost && PathFinder::costs[scanX][scanY] < bestCost)) {
                        y = scanY;
                        cost = distSq;
                        x = scanX;
                        bestCost = costs[scanX][scanY];
                    }
                }
            }
        }
        if (cost == 1000) {
            return false;
        }
        if (srcX == x && y == srcY) {
            return false;
        }
        approximateDestination = 1;
    }
    int8_t initialBacktrackIndex = (int8_t)0;
    queueX[0] = x;
    queueReaderIndex = initialBacktrackIndex + 1;
    queueY[0] = y;
    cost = bestCost = parents[x][y];
    while ((srcX != x) || (y != srcY)) {
        if (bestCost != cost) {
            bestCost = cost;
            queueX[queueReaderIndex] = x;
            queueY[queueReaderIndex++] = y;
        }
        if ((cost & 0x2) != 0) {
            x++;
        } else if ((cost & 0x8) != 0) {
            x--;
        }
        if ((cost & 0x1) != 0) {
            y++;
        } else if ((cost & 0x4) != 0) {
            y--;
        }
        cost = parents[x][y];
    }
    if (queueReaderIndex > 0) {
        ClientProt::sendMovePacket(queueReaderIndex, moveType);
        return true;
    } else {
        return moveType != 1;
    }
}

bool PathFinder::findPath1(int destY, int locSizeX, int moveType, int locAngle, int entitySize, int destX, int locShape, int blockAccessFlags, int srcX, int locSizeY, bool approx, int srcY) {
    int x = 0;
    int y = 0;
    for (x = 0; x < 104; x++) {
        for (y = 0; y < 104; y++) {
            parents[x][y] = 0;
            costs[x][y] = 99999999;
        }
    }
    x = srcX;
    y = srcY;
    parents[srcX][srcY] = 99;
    costs[srcX][srcY] = 0;
    int8_t initialIndex = (int8_t)0;
    queueX[0] = srcX;
    int queueWriterIndex = initialIndex + 1;
    queueY[0] = srcY;
    int queueReaderIndex = 0;
    bool reachedDest = false;
    jvm::JArray<jvm::JArray<int> > flags = collisionMaps[Player::plane]->flags;
    int cost = 0;
    int i = 0;
    while (queueReaderIndex != queueWriterIndex) {
        {
            x = queueX[queueReaderIndex];
            y = queueY[queueReaderIndex];
            queueReaderIndex = (queueReaderIndex + 1) & 0xFFF;
            if (destX == x && y == destY) {
                reachedDest = true;
                break;
            }
            if (locShape != 0) {
                if (((locShape < 5) || (locShape == 10)) && PathFinder::collisionMaps[Player::plane]->isAtWall(destY, x, y, destX, locShape - 1, entitySize, locAngle)) {
                    reachedDest = true;
                    break;
                }
                if (locShape < 10 && PathFinder::collisionMaps[Player::plane]->isAtWallDecor(destY, locShape - 1, destX, y, entitySize, locAngle, x)) {
                    reachedDest = true;
                    break;
                }
            }
            if (locSizeX != 0 && locSizeY != 0 && PathFinder::collisionMaps[Player::plane]->isInsideOrOutsideRect(destX, y, x, entitySize, locSizeX, blockAccessFlags, destY, locSizeY)) {
                reachedDest = true;
                break;
            }
            cost = costs[x][y] + 1;
            if (x > 0 && PathFinder::parents[x - 1][y] == 0 && (flags[x - 1][y] & 0x12C010E) == 0 && (flags[x - 1][entitySize + y - 1] & 0x12C0138) == 0) {
                i = 1;
                while (true) {
                    if (entitySize - 1 <= i) {
                        queueX[queueWriterIndex] = x - 1;
                        queueY[queueWriterIndex] = y;
                        parents[x - 1][y] = 2;
                        queueWriterIndex = (queueWriterIndex + 1) & 0xFFF;
                        costs[x - 1][y] = cost;
                        break;
                    }
                    if ((flags[x - 1][y + i] & 0x12C013E) != 0) {
                        break;
                    }
                    i++;
                }
            }
            if (x < 102 && PathFinder::parents[x + 1][y] == 0 && (flags[x + entitySize][y] & 0x12C0183) == 0 && (flags[entitySize + x][y + entitySize - 1] & 0x12C01E0) == 0) {
                i = 1;
                while (true) {
                    if (i >= entitySize - 1) {
                        queueX[queueWriterIndex] = x + 1;
                        queueY[queueWriterIndex] = y;
                        parents[x + 1][y] = 8;
                        costs[x + 1][y] = cost;
                        queueWriterIndex = (queueWriterIndex + 1) & 0xFFF;
                        break;
                    }
                    if ((flags[entitySize + x][y + i] & 0x12C01E3) != 0) {
                        break;
                    }
                    i++;
                }
            }
            if (y > 0 && PathFinder::parents[x][y - 1] == 0 && (flags[x][y - 1] & 0x12C010E) == 0 && (flags[entitySize + x - 1][y - 1] & 0x12C0183) == 0) {
                i = 1;
                while (true) {
                    if (entitySize - 1 <= i) {
                        queueX[queueWriterIndex] = x;
                        queueY[queueWriterIndex] = y - 1;
                        parents[x][y - 1] = 1;
                        queueWriterIndex = (queueWriterIndex + 1) & 0xFFF;
                        costs[x][y - 1] = cost;
                        break;
                    }
                    if ((flags[x + i][y - 1] & 0x12C018F) != 0) {
                        break;
                    }
                    i++;
                }
            }
            if (y < 102 && PathFinder::parents[x][y + 1] == 0 && (flags[x][y + entitySize] & 0x12C0138) == 0 && (flags[x + entitySize - 1][entitySize + y] & 0x12C01E0) == 0) {
                i = 1;
                while (true) {
                    if (i >= entitySize - 1) {
                        queueX[queueWriterIndex] = x;
                        queueY[queueWriterIndex] = y + 1;
                        parents[x][y + 1] = 4;
                        costs[x][y + 1] = cost;
                        queueWriterIndex = (queueWriterIndex + 1) & 0xFFF;
                        break;
                    }
                    if ((flags[x + i][entitySize + y] & 0x12C01F8) != 0) {
                        break;
                    }
                    i++;
                }
            }
            if (x > 0 && y > 0 && PathFinder::parents[x - 1][y - 1] == 0 && (flags[x - 1][entitySize + y - 1 - 1] & 0x12C0138) == 0 && (flags[x - 1][y - 1] & 0x12C010E) == 0 && (flags[entitySize + x - 1 - 1][y - 1] & 0x12C0183) == 0) {
                i = 1;
                while (true) {
                    if (entitySize - 1 <= i) {
                        queueX[queueWriterIndex] = x - 1;
                        queueY[queueWriterIndex] = y - 1;
                        queueWriterIndex = (queueWriterIndex + 1) & 0xFFF;
                        parents[x - 1][y - 1] = 3;
                        costs[x - 1][y - 1] = cost;
                        break;
                    }
                    if (((flags[x - 1][y + i - 1] & 0x12C013E) != 0) || ((flags[i + x - 1][y - 1] & 0x12C018F) != 0)) {
                        break;
                    }
                    i++;
                }
            }
            if (x < 102 && y > 0 && PathFinder::parents[x + 1][y - 1] == 0 && (flags[x + 1][y - 1] & 0x12C010E) == 0 && (flags[entitySize + x][y - 1] & 0x12C0183) == 0 && (flags[x + entitySize][y + entitySize - 1 - 1] & 0x12C01E0) == 0) {
                i = 1;
                while (true) {
                    if (i >= entitySize - 1) {
                        queueX[queueWriterIndex] = x + 1;
                        queueY[queueWriterIndex] = y - 1;
                        queueWriterIndex = (queueWriterIndex + 1) & 0xFFF;
                        parents[x + 1][y - 1] = 9;
                        costs[x + 1][y - 1] = cost;
                        break;
                    }
                    if (((flags[x + entitySize][y + i - 1] & 0x12C01E3) != 0) || ((flags[i + x + 1][y - 1] & 0x12C018F) != 0)) {
                        break;
                    }
                    i++;
                }
            }
            if (x > 0 && y < 102 && PathFinder::parents[x - 1][y + 1] == 0 && (flags[x - 1][y + 1] & 0x12C010E) == 0 && (flags[x - 1][y + entitySize] & 0x12C0138) == 0 && (flags[x][y + entitySize] & 0x12C01E0) == 0) {
                i = 1;
                while (true) {
                    if (entitySize - 1 <= i) {
                        queueX[queueWriterIndex] = x - 1;
                        queueY[queueWriterIndex] = y + 1;
                        queueWriterIndex = (queueWriterIndex + 1) & 0xFFF;
                        parents[x - 1][y + 1] = 6;
                        costs[x - 1][y + 1] = cost;
                        break;
                    }
                    if (((flags[x - 1][y + i + 1] & 0x12C013E) != 0) || ((flags[i + x - 1][entitySize + y] & 0x12C01F8) != 0)) {
                        break;
                    }
                    i++;
                }
            }
            if (x < 102 && y < 102 && PathFinder::parents[x + 1][y + 1] == 0 && (flags[x + 1][y + entitySize] & 0x12C0138) == 0 && (flags[x + entitySize][y + entitySize] & 0x12C01E0) == 0 && (flags[entitySize + x][y + 1] & 0x12C0183) == 0) {
                for (i = 1; i < entitySize - 1; i++) {
                    if (((flags[i + x + 1][y + entitySize] & 0x12C01F8) != 0) || ((flags[entitySize + x][i + y + 1] & 0x12C01E3) != 0)) {
                        goto nextTile_continue1;
                    }
                }
                queueX[queueWriterIndex] = x + 1;
                queueY[queueWriterIndex] = y + 1;
                parents[x + 1][y + 1] = 12;
                costs[x + 1][y + 1] = cost;
                queueWriterIndex = (queueWriterIndex + 1) & 0xFFF;
            }
        }
        nextTile_continue1:;
    }
    approximateDestination = 0;
    if (!reachedDest) {
        if (!approx) {
            return false;
        }
        cost = 1000;
        i = 100;
        for (int scanX = destX - 10; scanX <= destX + 10; scanX++) {
            for (int scanY = destY - 10; scanY <= destY + 10; scanY++) {
                if (scanX >= 0 && scanY >= 0 && scanX < 104 && scanY < 104 && PathFinder::costs[scanX][scanY] < 100) {
                    int dx = 0;
                    if (destX > scanX) {
                        dx = destX - scanX;
                    } else if (destX + locSizeX - 1 < scanX) {
                        dx = scanX + 1 - locSizeX - destX;
                    }
                    int dy = 0;
                    if (scanY < destY) {
                        dy = destY - scanY;
                    } else if (destY + locSizeY - 1 < scanY) {
                        dy = scanY + 1 - destY - locSizeY;
                    }
                    int distSq = dx * dx + dy * dy;
                    if ((distSq < cost) || (distSq == cost && i > costs[scanX][scanY])) {
                        i = costs[scanX][scanY];
                        x = scanX;
                        cost = distSq;
                        y = scanY;
                    }
                }
            }
        }
        if (cost == 1000) {
            return false;
        }
        if (x == srcX && srcY == y) {
            return false;
        }
        approximateDestination = 1;
    }
    int8_t initialBacktrackIndex = (int8_t)0;
    queueX[0] = x;
    queueReaderIndex = initialBacktrackIndex + 1;
    queueY[0] = y;
    cost = i = parents[x][y];
    while ((x != srcX) || (srcY != y)) {
        if (i != cost) {
            queueX[queueReaderIndex] = x;
            i = cost;
            queueY[queueReaderIndex++] = y;
        }
        if ((cost & 0x2) != 0) {
            x++;
        } else if ((cost & 0x8) != 0) {
            x--;
        }
        if ((cost & 0x1) != 0) {
            y++;
        } else if ((cost & 0x4) != 0) {
            y--;
        }
        cost = parents[x][y];
    }
    if (queueReaderIndex > 0) {
        ClientProt::sendMovePacket(queueReaderIndex, moveType);
        return true;
    } else {
        return moveType != 1;
    }
}

bool PathFinder::findPathToLoc(int64_t key, int destY, int destX) {
    int shape = ((int)key >> 14) & 0x1F;
    int angle = ((int)key >> 20) & 0x3;
    int id = (int)(jvm::lushr(key, 32)) & 2147483647;
    if ((shape == 10) || (shape == 11) || (shape == 22)) {
        jvm::Ref<LocType> locType = LocTypeList::get(id);
        int sizeX = 0;
        int sizeY = 0;
        if ((angle == 0) || (angle == 2)) {
            sizeY = locType->length;
            sizeX = locType->width;
        } else {
            sizeY = locType->width;
            sizeX = locType->length;
        }
        int blockFlags = locType->blocksides;
        if (angle != 0) {
            blockFlags = ((jvm::ishl(blockFlags, angle)) & 0xF) + (jvm::ishr(blockFlags, (4 - angle)));
        }
        findPath(PlayerList::self->movementQueueY[0], 0, sizeY, true, blockFlags, destX, sizeX, 0, 2, destY, PlayerList::self->movementQueueX[0]);
    } else {
        findPath(PlayerList::self->movementQueueY[0], angle, 0, true, 0, destX, 0, shape + 1, 2, destY, PlayerList::self->movementQueueX[0]);
    }
    Cross::y = Mouse::clickY;
    Cross::milliseconds = 0;
    Cross::type = 2;
    Cross::x = Mouse::clickX;
    return true;
}

// static initializers, in Java's textual order
void PathFinder::clinit() {
    collisionMaps = jvm::JArray<jvm::Ref<CollisionMap> >(4);
    parents = jvm::newArray2D<int>(104, 104);
    costs = jvm::newArray2D<int>(104, 104);
    queueX = jvm::JArray<int>(4096);
    queueY = jvm::JArray<int>(4096);
}

} // namespace rt4
