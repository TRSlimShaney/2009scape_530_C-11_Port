#include "rt4/Rasteriser.h"

#include <cmath>

#include "rt4/ColorUtils.h"
#include "rt4/IntUtils.h"
#include "rt4/SoftwareRaster.h"
#include "rt4/TextureProvider.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

int Rasteriser::centerY;
jvm::Ref<TextureProvider> Rasteriser::textureProvider;
int Rasteriser::screenLowerX;
int Rasteriser::screenUpperX;
int Rasteriser::screenLowerY;
int Rasteriser::screenUpperY;
int Rasteriser::height;
int Rasteriser::centerX;
int Rasteriser::width;
jvm::JArray<int> Rasteriser::palette;
jvm::JArray<int> Rasteriser::offsets;
bool Rasteriser::textureHasTransparency = false;
bool Rasteriser::opaque = false;
bool Rasteriser::jagged = true;
bool Rasteriser::lowDetail = false;
float Rasteriser::brightness = 1.0f;
bool Rasteriser::testX = false;
int Rasteriser::alpha = 0;

Rasteriser::Rasteriser() {
}

Rasteriser::~Rasteriser() {
}

void Rasteriser::prepare() {
    prepareOffsets(SoftwareRaster::clipLeft, SoftwareRaster::clipTop, SoftwareRaster::clipRight, SoftwareRaster::clipBottom);
}

void Rasteriser::fillTexturedTriangle(int yA, int yB, int yC, int xA, int xB, int xC, int colorA, int colorB, int colorC, int viewXA, int viewXB, int viewXC, int viewYA, int viewYB, int viewYC, int viewZA, int viewZB, int viewZC, int textureId) {
    jvm::JArray<int> texels = textureProvider->getAnimatedPixels(textureId, brightness);
    if (texels == nullptr) {
        int averageColor = textureProvider->getAverageColor(textureId);
        fillGouraudTriangle(yA, yB, yC, xA, xB, xC, ColorUtils::multiplyLightness(averageColor, colorA), ColorUtils::multiplyLightness(averageColor, colorB), ColorUtils::multiplyLightness(averageColor, colorC));
        return;
    }
    lowDetail = textureProvider->isLowDetail(textureId);
    opaque = textureProvider->isOpaque(textureId);
    int dxAB = xB - xA;
    int dyAB = yB - yA;
    int dxAC = xC - xA;
    int dyAC = yC - yA;
    int colorStepAB = colorB - colorA;
    int colorStepAC = colorC - colorA;
    int xStepAB = 0;
    if (yB != yA) {
        xStepAB = jvm::idiv(((xB - xA) << 16), (yB - yA));
    }
    int xStepBC = 0;
    if (yC != yB) {
        xStepBC = jvm::idiv(((xC - xB) << 16), (yC - yB));
    }
    int xStepAC = 0;
    if (yC != yA) {
        xStepAC = jvm::idiv(((xA - xC) << 16), (yA - yC));
    }
    int length = dxAB * dyAC - dxAC * dyAB;
    if (length == 0) {
        return;
    }
    int colorStepA = jvm::idiv(((colorStepAB * dyAC - colorStepAC * dyAB) << 9), length);
    int colorStepB = jvm::idiv(((colorStepAC * dxAB - colorStepAB * dxAC) << 9), length);
    int edgeABx = viewXA - viewXB;
    int edgeABy = viewYA - viewYB;
    int edgeABz = viewZA - viewZB;
    int edgeACx = viewXC - viewXA;
    int edgeACy = viewYC - viewYA;
    int edgeACz = viewZC - viewZA;
    int texVertA = (edgeACx * viewYA - edgeACy * viewXA) << 14;
    int texHorizA = (edgeACy * viewZA - edgeACz * viewYA) << 5;
    int texScanStepA = (edgeACz * viewXA - edgeACx * viewZA) << 5;
    int texVertB = (edgeABx * viewYA - edgeABy * viewXA) << 14;
    int texHorizB = (edgeABy * viewZA - edgeABz * viewYA) << 5;
    int texScanStepB = (edgeABz * viewXA - edgeABx * viewZA) << 5;
    int texVertC = (edgeABy * edgeACx - edgeABx * edgeACy) << 14;
    int texHorizC = (edgeABz * edgeACy - edgeABy * edgeACz) << 5;
    int texScanStepC = (edgeABx * edgeACz - edgeABz * edgeACx) << 5;
    int yOffset = 0;
    if (yA <= yB && yA <= yC) {
        if (yA < height) {
            if (yB > height) {
                yB = height;
            }
            if (yC > height) {
                yC = height;
            }
            colorA = (colorA << 9) + colorStepA - colorStepA * xA;
            if (yB < yC) {
                xC = xA <<= 16;
                if (yA < 0) {
                    xC -= xStepAC * yA;
                    xA -= xStepAB * yA;
                    colorA -= colorStepB * yA;
                    yA = 0;
                }
                xB <<= 16;
                if (yB < 0) {
                    xB -= xStepBC * yB;
                    yB = 0;
                }
                yOffset = yA - centerY;
                texVertA += texScanStepA * yOffset;
                texVertB += texScanStepB * yOffset;
                texVertC += texScanStepC * yOffset;
                if ((yA != yB && xStepAC < xStepAB) || (yA == yB && xStepAC > xStepBC)) {
                    yC -= yB;
                    yB -= yA;
                    yA = offsets[yA];
                    while (true) {
                        yB--;
                        if (yB < 0) {
                            while (true) {
                                yC--;
                                if (yC < 0) {
                                    return;
                                }
                                drawTexturedScanline(SoftwareRaster::pixels, texels, yA, xC >> 16, xB >> 16, colorA, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
                                xC += xStepAC;
                                xB += xStepBC;
                                colorA += colorStepB;
                                yA += SoftwareRaster::width;
                                texVertA += texScanStepA;
                                texVertB += texScanStepB;
                                texVertC += texScanStepC;
                            }
                        }
                        drawTexturedScanline(SoftwareRaster::pixels, texels, yA, xC >> 16, xA >> 16, colorA, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
                        xC += xStepAC;
                        xA += xStepAB;
                        colorA += colorStepB;
                        yA += SoftwareRaster::width;
                        texVertA += texScanStepA;
                        texVertB += texScanStepB;
                        texVertC += texScanStepC;
                    }
                } else {
                    yC -= yB;
                    yB -= yA;
                    yA = offsets[yA];
                    while (true) {
                        yB--;
                        if (yB < 0) {
                            while (true) {
                                yC--;
                                if (yC < 0) {
                                    return;
                                }
                                drawTexturedScanline(SoftwareRaster::pixels, texels, yA, xB >> 16, xC >> 16, colorA, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
                                xC += xStepAC;
                                xB += xStepBC;
                                colorA += colorStepB;
                                yA += SoftwareRaster::width;
                                texVertA += texScanStepA;
                                texVertB += texScanStepB;
                                texVertC += texScanStepC;
                            }
                        }
                        drawTexturedScanline(SoftwareRaster::pixels, texels, yA, xA >> 16, xC >> 16, colorA, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
                        xC += xStepAC;
                        xA += xStepAB;
                        colorA += colorStepB;
                        yA += SoftwareRaster::width;
                        texVertA += texScanStepA;
                        texVertB += texScanStepB;
                        texVertC += texScanStepC;
                    }
                }
            } else {
                xB = xA <<= 16;
                if (yA < 0) {
                    xB -= xStepAC * yA;
                    xA -= xStepAB * yA;
                    colorA -= colorStepB * yA;
                    yA = 0;
                }
                xC <<= 16;
                if (yC < 0) {
                    xC -= xStepBC * yC;
                    yC = 0;
                }
                yOffset = yA - centerY;
                texVertA += texScanStepA * yOffset;
                texVertB += texScanStepB * yOffset;
                texVertC += texScanStepC * yOffset;
                if (((yA == yC) || (xStepAC >= xStepAB)) && ((yA != yC) || (xStepBC <= xStepAB))) {
                    yB -= yC;
                    yC -= yA;
                    yA = offsets[yA];
                    while (true) {
                        yC--;
                        if (yC < 0) {
                            while (true) {
                                yB--;
                                if (yB < 0) {
                                    return;
                                }
                                drawTexturedScanline(SoftwareRaster::pixels, texels, yA, xA >> 16, xC >> 16, colorA, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
                                xC += xStepBC;
                                xA += xStepAB;
                                colorA += colorStepB;
                                yA += SoftwareRaster::width;
                                texVertA += texScanStepA;
                                texVertB += texScanStepB;
                                texVertC += texScanStepC;
                            }
                        }
                        drawTexturedScanline(SoftwareRaster::pixels, texels, yA, xA >> 16, xB >> 16, colorA, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
                        xB += xStepAC;
                        xA += xStepAB;
                        colorA += colorStepB;
                        yA += SoftwareRaster::width;
                        texVertA += texScanStepA;
                        texVertB += texScanStepB;
                        texVertC += texScanStepC;
                    }
                } else {
                    yB -= yC;
                    yC -= yA;
                    yA = offsets[yA];
                    while (true) {
                        yC--;
                        if (yC < 0) {
                            while (true) {
                                yB--;
                                if (yB < 0) {
                                    return;
                                }
                                drawTexturedScanline(SoftwareRaster::pixels, texels, yA, xC >> 16, xA >> 16, colorA, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
                                xC += xStepBC;
                                xA += xStepAB;
                                colorA += colorStepB;
                                yA += SoftwareRaster::width;
                                texVertA += texScanStepA;
                                texVertB += texScanStepB;
                                texVertC += texScanStepC;
                            }
                        }
                        drawTexturedScanline(SoftwareRaster::pixels, texels, yA, xB >> 16, xA >> 16, colorA, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
                        xB += xStepAC;
                        xA += xStepAB;
                        colorA += colorStepB;
                        yA += SoftwareRaster::width;
                        texVertA += texScanStepA;
                        texVertB += texScanStepB;
                        texVertC += texScanStepC;
                    }
                }
            }
        }
    } else if (yB <= yC) {
        if (yB < height) {
            if (yC > height) {
                yC = height;
            }
            if (yA > height) {
                yA = height;
            }
            colorB = (colorB << 9) + colorStepA - colorStepA * xB;
            if (yC < yA) {
                xA = xB <<= 16;
                if (yB < 0) {
                    xA -= xStepAB * yB;
                    xB -= xStepBC * yB;
                    colorB -= colorStepB * yB;
                    yB = 0;
                }
                xC <<= 16;
                if (yC < 0) {
                    xC -= xStepAC * yC;
                    yC = 0;
                }
                yOffset = yB - centerY;
                texVertA += texScanStepA * yOffset;
                texVertB += texScanStepB * yOffset;
                texVertC += texScanStepC * yOffset;
                if ((yB != yC && xStepAB < xStepBC) || (yB == yC && xStepAB > xStepAC)) {
                    yA -= yC;
                    yC -= yB;
                    yB = offsets[yB];
                    while (true) {
                        yC--;
                        if (yC < 0) {
                            while (true) {
                                yA--;
                                if (yA < 0) {
                                    return;
                                }
                                drawTexturedScanline(SoftwareRaster::pixels, texels, yB, xA >> 16, xC >> 16, colorB, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
                                xA += xStepAB;
                                xC += xStepAC;
                                colorB += colorStepB;
                                yB += SoftwareRaster::width;
                                texVertA += texScanStepA;
                                texVertB += texScanStepB;
                                texVertC += texScanStepC;
                            }
                        }
                        drawTexturedScanline(SoftwareRaster::pixels, texels, yB, xA >> 16, xB >> 16, colorB, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
                        xA += xStepAB;
                        xB += xStepBC;
                        colorB += colorStepB;
                        yB += SoftwareRaster::width;
                        texVertA += texScanStepA;
                        texVertB += texScanStepB;
                        texVertC += texScanStepC;
                    }
                } else {
                    yA -= yC;
                    yC -= yB;
                    yB = offsets[yB];
                    while (true) {
                        yC--;
                        if (yC < 0) {
                            while (true) {
                                yA--;
                                if (yA < 0) {
                                    return;
                                }
                                drawTexturedScanline(SoftwareRaster::pixels, texels, yB, xC >> 16, xA >> 16, colorB, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
                                xA += xStepAB;
                                xC += xStepAC;
                                colorB += colorStepB;
                                yB += SoftwareRaster::width;
                                texVertA += texScanStepA;
                                texVertB += texScanStepB;
                                texVertC += texScanStepC;
                            }
                        }
                        drawTexturedScanline(SoftwareRaster::pixels, texels, yB, xB >> 16, xA >> 16, colorB, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
                        xA += xStepAB;
                        xB += xStepBC;
                        colorB += colorStepB;
                        yB += SoftwareRaster::width;
                        texVertA += texScanStepA;
                        texVertB += texScanStepB;
                        texVertC += texScanStepC;
                    }
                }
            } else {
                xC = xB <<= 16;
                if (yB < 0) {
                    xC -= xStepAB * yB;
                    xB -= xStepBC * yB;
                    colorB -= colorStepB * yB;
                    yB = 0;
                }
                xA <<= 16;
                if (yA < 0) {
                    xA -= xStepAC * yA;
                    yA = 0;
                }
                yOffset = yB - centerY;
                texVertA += texScanStepA * yOffset;
                texVertB += texScanStepB * yOffset;
                texVertC += texScanStepC * yOffset;
                if (xStepAB < xStepBC) {
                    yC -= yA;
                    yA -= yB;
                    yB = offsets[yB];
                    while (true) {
                        yA--;
                        if (yA < 0) {
                            while (true) {
                                yC--;
                                if (yC < 0) {
                                    return;
                                }
                                drawTexturedScanline(SoftwareRaster::pixels, texels, yB, xA >> 16, xB >> 16, colorB, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
                                xA += xStepAC;
                                xB += xStepBC;
                                colorB += colorStepB;
                                yB += SoftwareRaster::width;
                                texVertA += texScanStepA;
                                texVertB += texScanStepB;
                                texVertC += texScanStepC;
                            }
                        }
                        drawTexturedScanline(SoftwareRaster::pixels, texels, yB, xC >> 16, xB >> 16, colorB, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
                        xC += xStepAB;
                        xB += xStepBC;
                        colorB += colorStepB;
                        yB += SoftwareRaster::width;
                        texVertA += texScanStepA;
                        texVertB += texScanStepB;
                        texVertC += texScanStepC;
                    }
                } else {
                    yC -= yA;
                    yA -= yB;
                    yB = offsets[yB];
                    while (true) {
                        yA--;
                        if (yA < 0) {
                            while (true) {
                                yC--;
                                if (yC < 0) {
                                    return;
                                }
                                drawTexturedScanline(SoftwareRaster::pixels, texels, yB, xB >> 16, xA >> 16, colorB, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
                                xA += xStepAC;
                                xB += xStepBC;
                                colorB += colorStepB;
                                yB += SoftwareRaster::width;
                                texVertA += texScanStepA;
                                texVertB += texScanStepB;
                                texVertC += texScanStepC;
                            }
                        }
                        drawTexturedScanline(SoftwareRaster::pixels, texels, yB, xB >> 16, xC >> 16, colorB, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
                        xC += xStepAB;
                        xB += xStepBC;
                        colorB += colorStepB;
                        yB += SoftwareRaster::width;
                        texVertA += texScanStepA;
                        texVertB += texScanStepB;
                        texVertC += texScanStepC;
                    }
                }
            }
        }
    } else if (yC < height) {
        if (yA > height) {
            yA = height;
        }
        if (yB > height) {
            yB = height;
        }
        colorC = (colorC << 9) + colorStepA - colorStepA * xC;
        if (yA < yB) {
            xB = xC <<= 16;
            if (yC < 0) {
                xB -= xStepBC * yC;
                xC -= xStepAC * yC;
                colorC -= colorStepB * yC;
                yC = 0;
            }
            xA <<= 16;
            if (yA < 0) {
                xA -= xStepAB * yA;
                yA = 0;
            }
            yOffset = yC - centerY;
            texVertA += texScanStepA * yOffset;
            texVertB += texScanStepB * yOffset;
            texVertC += texScanStepC * yOffset;
            if (xStepBC < xStepAC) {
                yB -= yA;
                yA -= yC;
                yC = offsets[yC];
                while (true) {
                    yA--;
                    if (yA < 0) {
                        while (true) {
                            yB--;
                            if (yB < 0) {
                                return;
                            }
                            drawTexturedScanline(SoftwareRaster::pixels, texels, yC, xB >> 16, xA >> 16, colorC, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
                            xB += xStepBC;
                            xA += xStepAB;
                            colorC += colorStepB;
                            yC += SoftwareRaster::width;
                            texVertA += texScanStepA;
                            texVertB += texScanStepB;
                            texVertC += texScanStepC;
                        }
                    }
                    drawTexturedScanline(SoftwareRaster::pixels, texels, yC, xB >> 16, xC >> 16, colorC, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
                    xB += xStepBC;
                    xC += xStepAC;
                    colorC += colorStepB;
                    yC += SoftwareRaster::width;
                    texVertA += texScanStepA;
                    texVertB += texScanStepB;
                    texVertC += texScanStepC;
                }
            } else {
                yB -= yA;
                yA -= yC;
                yC = offsets[yC];
                while (true) {
                    yA--;
                    if (yA < 0) {
                        while (true) {
                            yB--;
                            if (yB < 0) {
                                return;
                            }
                            drawTexturedScanline(SoftwareRaster::pixels, texels, yC, xA >> 16, xB >> 16, colorC, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
                            xB += xStepBC;
                            xA += xStepAB;
                            colorC += colorStepB;
                            yC += SoftwareRaster::width;
                            texVertA += texScanStepA;
                            texVertB += texScanStepB;
                            texVertC += texScanStepC;
                        }
                    }
                    drawTexturedScanline(SoftwareRaster::pixels, texels, yC, xC >> 16, xB >> 16, colorC, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
                    xB += xStepBC;
                    xC += xStepAC;
                    colorC += colorStepB;
                    yC += SoftwareRaster::width;
                    texVertA += texScanStepA;
                    texVertB += texScanStepB;
                    texVertC += texScanStepC;
                }
            }
        } else {
            xA = xC <<= 16;
            if (yC < 0) {
                xA -= xStepBC * yC;
                xC -= xStepAC * yC;
                colorC -= colorStepB * yC;
                yC = 0;
            }
            xB <<= 16;
            if (yB < 0) {
                xB -= xStepAB * yB;
                yB = 0;
            }
            yOffset = yC - centerY;
            texVertA += texScanStepA * yOffset;
            texVertB += texScanStepB * yOffset;
            texVertC += texScanStepC * yOffset;
            if (xStepBC < xStepAC) {
                yA -= yB;
                yB -= yC;
                yC = offsets[yC];
                while (true) {
                    yB--;
                    if (yB < 0) {
                        while (true) {
                            yA--;
                            if (yA < 0) {
                                return;
                            }
                            drawTexturedScanline(SoftwareRaster::pixels, texels, yC, xB >> 16, xC >> 16, colorC, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
                            xB += xStepAB;
                            xC += xStepAC;
                            colorC += colorStepB;
                            yC += SoftwareRaster::width;
                            texVertA += texScanStepA;
                            texVertB += texScanStepB;
                            texVertC += texScanStepC;
                        }
                    }
                    drawTexturedScanline(SoftwareRaster::pixels, texels, yC, xA >> 16, xC >> 16, colorC, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
                    xA += xStepBC;
                    xC += xStepAC;
                    colorC += colorStepB;
                    yC += SoftwareRaster::width;
                    texVertA += texScanStepA;
                    texVertB += texScanStepB;
                    texVertC += texScanStepC;
                }
            } else {
                yA -= yB;
                yB -= yC;
                yC = offsets[yC];
                while (true) {
                    yB--;
                    if (yB < 0) {
                        while (true) {
                            yA--;
                            if (yA < 0) {
                                return;
                            }
                            drawTexturedScanline(SoftwareRaster::pixels, texels, yC, xC >> 16, xB >> 16, colorC, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
                            xB += xStepAB;
                            xC += xStepAC;
                            colorC += colorStepB;
                            yC += SoftwareRaster::width;
                            texVertA += texScanStepA;
                            texVertB += texScanStepB;
                            texVertC += texScanStepC;
                        }
                    }
                    drawTexturedScanline(SoftwareRaster::pixels, texels, yC, xC >> 16, xA >> 16, colorC, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
                    xA += xStepBC;
                    xC += xStepAC;
                    colorC += colorStepB;
                    yC += SoftwareRaster::width;
                    texVertA += texScanStepA;
                    texVertB += texScanStepB;
                    texVertC += texScanStepC;
                }
            }
        }
    }
}

void Rasteriser::setBrightness(float brightness) {
    randBrightness(brightness);
    calculateBrightness();
}

void Rasteriser::fillTexturedAlphaTriangle(int yA, int yB, int yC, int xA, int xB, int xC, int colorA, int colorB, int colorC, int viewXA, int viewXB, int viewXC, int viewYA, int viewYB, int viewYC, int viewZA, int viewZB, int viewZC, int textureId) {
    jvm::JArray<int> texels = textureProvider->getAnimatedPixels(textureId, brightness);
    if ((texels == nullptr) || (alpha > 10)) {
        int average = textureProvider->getAverageColor(textureId);
        textureHasTransparency = true;
        fillGouraudTriangle(yA, yB, yC, xA, xB, xC, ColorUtils::multiplyLightness(average, colorA), ColorUtils::multiplyLightness(average, colorB), ColorUtils::multiplyLightness(average, colorC));
        return;
    }
    lowDetail = textureProvider->isLowDetail(textureId);
    opaque = textureProvider->isOpaque(textureId);
    int dxAB = xB - xA;
    int dyAB = yB - yA;
    int dxAC = xC - xA;
    int dyAC = yC - yA;
    int colorStepAB = colorB - colorA;
    int colorStepAC = colorC - colorA;
    int xStepAB = 0;
    if (yB != yA) {
        xStepAB = jvm::idiv(((xB - xA) << 16), (yB - yA));
    }
    int xStepBC = 0;
    if (yC != yB) {
        xStepBC = jvm::idiv(((xC - xB) << 16), (yC - yB));
    }
    int xStepAC = 0;
    if (yC != yA) {
        xStepAC = jvm::idiv(((xA - xC) << 16), (yA - yC));
    }
    int length = dxAB * dyAC - dxAC * dyAB;
    if (length == 0) {
        return;
    }
    int colorStepA = jvm::idiv(((colorStepAB * dyAC - colorStepAC * dyAB) << 9), length);
    int colorStepB = jvm::idiv(((colorStepAC * dxAB - colorStepAB * dxAC) << 9), length);
    int edgeABx = viewXA - viewXB;
    int edgeABy = viewYA - viewYB;
    int edgeABz = viewZA - viewZB;
    int edgeACx = viewXC - viewXA;
    int edgeACy = viewYC - viewYA;
    int edgeACz = viewZC - viewZA;
    int texVertA = (edgeACx * viewYA - edgeACy * viewXA) << 14;
    int texHorizA = (edgeACy * viewZA - edgeACz * viewYA) << 8;
    int texScanStepA = (edgeACz * viewXA - edgeACx * viewZA) << 5;
    int texVertB = (edgeABx * viewYA - edgeABy * viewXA) << 14;
    int texHorizB = (edgeABy * viewZA - edgeABz * viewYA) << 8;
    int texScanStepB = (edgeABz * viewXA - edgeABx * viewZA) << 5;
    int texVertC = (edgeABy * edgeACx - edgeABx * edgeACy) << 14;
    int texHorizC = (edgeABz * edgeACy - edgeABy * edgeACz) << 8;
    int texScanStepC = (edgeABx * edgeACz - edgeABz * edgeACx) << 5;
    int yOffset = 0;
    if (yA <= yB && yA <= yC) {
        if (yA < height) {
            if (yB > height) {
                yB = height;
            }
            if (yC > height) {
                yC = height;
            }
            colorA = (colorA << 9) + colorStepA - colorStepA * xA;
            if (yB < yC) {
                xC = xA <<= 16;
                if (yA < 0) {
                    xC -= xStepAC * yA;
                    xA -= xStepAB * yA;
                    colorA -= colorStepB * yA;
                    yA = 0;
                }
                xB <<= 16;
                if (yB < 0) {
                    xB -= xStepBC * yB;
                    yB = 0;
                }
                yOffset = yA - centerY;
                texVertA += texScanStepA * yOffset;
                texVertB += texScanStepB * yOffset;
                texVertC += texScanStepC * yOffset;
                if ((yA != yB && xStepAC < xStepAB) || (yA == yB && xStepAC > xStepBC)) {
                    yC -= yB;
                    yB -= yA;
                    yA = offsets[yA];
                    while (true) {
                        yB--;
                        if (yB < 0) {
                            while (true) {
                                yC--;
                                if (yC < 0) {
                                    return;
                                }
                                drawTexturedAlphaScanline(SoftwareRaster::pixels, texels, yA, xC >> 16, xB >> 16, colorA, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
                                xC += xStepAC;
                                xB += xStepBC;
                                colorA += colorStepB;
                                yA += SoftwareRaster::width;
                                texVertA += texScanStepA;
                                texVertB += texScanStepB;
                                texVertC += texScanStepC;
                            }
                        }
                        drawTexturedAlphaScanline(SoftwareRaster::pixels, texels, yA, xC >> 16, xA >> 16, colorA, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
                        xC += xStepAC;
                        xA += xStepAB;
                        colorA += colorStepB;
                        yA += SoftwareRaster::width;
                        texVertA += texScanStepA;
                        texVertB += texScanStepB;
                        texVertC += texScanStepC;
                    }
                } else {
                    yC -= yB;
                    yB -= yA;
                    yA = offsets[yA];
                    while (true) {
                        yB--;
                        if (yB < 0) {
                            while (true) {
                                yC--;
                                if (yC < 0) {
                                    return;
                                }
                                drawTexturedAlphaScanline(SoftwareRaster::pixels, texels, yA, xB >> 16, xC >> 16, colorA, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
                                xC += xStepAC;
                                xB += xStepBC;
                                colorA += colorStepB;
                                yA += SoftwareRaster::width;
                                texVertA += texScanStepA;
                                texVertB += texScanStepB;
                                texVertC += texScanStepC;
                            }
                        }
                        drawTexturedAlphaScanline(SoftwareRaster::pixels, texels, yA, xA >> 16, xC >> 16, colorA, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
                        xC += xStepAC;
                        xA += xStepAB;
                        colorA += colorStepB;
                        yA += SoftwareRaster::width;
                        texVertA += texScanStepA;
                        texVertB += texScanStepB;
                        texVertC += texScanStepC;
                    }
                }
            } else {
                xB = xA <<= 16;
                if (yA < 0) {
                    xB -= xStepAC * yA;
                    xA -= xStepAB * yA;
                    colorA -= colorStepB * yA;
                    yA = 0;
                }
                xC <<= 16;
                if (yC < 0) {
                    xC -= xStepBC * yC;
                    yC = 0;
                }
                yOffset = yA - centerY;
                texVertA += texScanStepA * yOffset;
                texVertB += texScanStepB * yOffset;
                texVertC += texScanStepC * yOffset;
                if (((yA == yC) || (xStepAC >= xStepAB)) && ((yA != yC) || (xStepBC <= xStepAB))) {
                    yB -= yC;
                    yC -= yA;
                    yA = offsets[yA];
                    while (true) {
                        yC--;
                        if (yC < 0) {
                            while (true) {
                                yB--;
                                if (yB < 0) {
                                    return;
                                }
                                drawTexturedAlphaScanline(SoftwareRaster::pixels, texels, yA, xA >> 16, xC >> 16, colorA, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
                                xC += xStepBC;
                                xA += xStepAB;
                                colorA += colorStepB;
                                yA += SoftwareRaster::width;
                                texVertA += texScanStepA;
                                texVertB += texScanStepB;
                                texVertC += texScanStepC;
                            }
                        }
                        drawTexturedAlphaScanline(SoftwareRaster::pixels, texels, yA, xA >> 16, xB >> 16, colorA, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
                        xB += xStepAC;
                        xA += xStepAB;
                        colorA += colorStepB;
                        yA += SoftwareRaster::width;
                        texVertA += texScanStepA;
                        texVertB += texScanStepB;
                        texVertC += texScanStepC;
                    }
                } else {
                    yB -= yC;
                    yC -= yA;
                    yA = offsets[yA];
                    while (true) {
                        yC--;
                        if (yC < 0) {
                            while (true) {
                                yB--;
                                if (yB < 0) {
                                    return;
                                }
                                drawTexturedAlphaScanline(SoftwareRaster::pixels, texels, yA, xC >> 16, xA >> 16, colorA, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
                                xC += xStepBC;
                                xA += xStepAB;
                                colorA += colorStepB;
                                yA += SoftwareRaster::width;
                                texVertA += texScanStepA;
                                texVertB += texScanStepB;
                                texVertC += texScanStepC;
                            }
                        }
                        drawTexturedAlphaScanline(SoftwareRaster::pixels, texels, yA, xB >> 16, xA >> 16, colorA, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
                        xB += xStepAC;
                        xA += xStepAB;
                        colorA += colorStepB;
                        yA += SoftwareRaster::width;
                        texVertA += texScanStepA;
                        texVertB += texScanStepB;
                        texVertC += texScanStepC;
                    }
                }
            }
        }
    } else if (yB <= yC) {
        if (yB < height) {
            if (yC > height) {
                yC = height;
            }
            if (yA > height) {
                yA = height;
            }
            colorB = (colorB << 9) + colorStepA - colorStepA * xB;
            if (yC < yA) {
                xA = xB <<= 16;
                if (yB < 0) {
                    xA -= xStepAB * yB;
                    xB -= xStepBC * yB;
                    colorB -= colorStepB * yB;
                    yB = 0;
                }
                xC <<= 16;
                if (yC < 0) {
                    xC -= xStepAC * yC;
                    yC = 0;
                }
                yOffset = yB - centerY;
                texVertA += texScanStepA * yOffset;
                texVertB += texScanStepB * yOffset;
                texVertC += texScanStepC * yOffset;
                if ((yB != yC && xStepAB < xStepBC) || (yB == yC && xStepAB > xStepAC)) {
                    yA -= yC;
                    yC -= yB;
                    yB = offsets[yB];
                    while (true) {
                        yC--;
                        if (yC < 0) {
                            while (true) {
                                yA--;
                                if (yA < 0) {
                                    return;
                                }
                                drawTexturedAlphaScanline(SoftwareRaster::pixels, texels, yB, xA >> 16, xC >> 16, colorB, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
                                xA += xStepAB;
                                xC += xStepAC;
                                colorB += colorStepB;
                                yB += SoftwareRaster::width;
                                texVertA += texScanStepA;
                                texVertB += texScanStepB;
                                texVertC += texScanStepC;
                            }
                        }
                        drawTexturedAlphaScanline(SoftwareRaster::pixels, texels, yB, xA >> 16, xB >> 16, colorB, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
                        xA += xStepAB;
                        xB += xStepBC;
                        colorB += colorStepB;
                        yB += SoftwareRaster::width;
                        texVertA += texScanStepA;
                        texVertB += texScanStepB;
                        texVertC += texScanStepC;
                    }
                } else {
                    yA -= yC;
                    yC -= yB;
                    yB = offsets[yB];
                    while (true) {
                        yC--;
                        if (yC < 0) {
                            while (true) {
                                yA--;
                                if (yA < 0) {
                                    return;
                                }
                                drawTexturedAlphaScanline(SoftwareRaster::pixels, texels, yB, xC >> 16, xA >> 16, colorB, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
                                xA += xStepAB;
                                xC += xStepAC;
                                colorB += colorStepB;
                                yB += SoftwareRaster::width;
                                texVertA += texScanStepA;
                                texVertB += texScanStepB;
                                texVertC += texScanStepC;
                            }
                        }
                        drawTexturedAlphaScanline(SoftwareRaster::pixels, texels, yB, xB >> 16, xA >> 16, colorB, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
                        xA += xStepAB;
                        xB += xStepBC;
                        colorB += colorStepB;
                        yB += SoftwareRaster::width;
                        texVertA += texScanStepA;
                        texVertB += texScanStepB;
                        texVertC += texScanStepC;
                    }
                }
            } else {
                xC = xB <<= 16;
                if (yB < 0) {
                    xC -= xStepAB * yB;
                    xB -= xStepBC * yB;
                    colorB -= colorStepB * yB;
                    yB = 0;
                }
                xA <<= 16;
                if (yA < 0) {
                    xA -= xStepAC * yA;
                    yA = 0;
                }
                yOffset = yB - centerY;
                texVertA += texScanStepA * yOffset;
                texVertB += texScanStepB * yOffset;
                texVertC += texScanStepC * yOffset;
                if (xStepAB < xStepBC) {
                    yC -= yA;
                    yA -= yB;
                    yB = offsets[yB];
                    while (true) {
                        yA--;
                        if (yA < 0) {
                            while (true) {
                                yC--;
                                if (yC < 0) {
                                    return;
                                }
                                drawTexturedAlphaScanline(SoftwareRaster::pixels, texels, yB, xA >> 16, xB >> 16, colorB, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
                                xA += xStepAC;
                                xB += xStepBC;
                                colorB += colorStepB;
                                yB += SoftwareRaster::width;
                                texVertA += texScanStepA;
                                texVertB += texScanStepB;
                                texVertC += texScanStepC;
                            }
                        }
                        drawTexturedAlphaScanline(SoftwareRaster::pixels, texels, yB, xC >> 16, xB >> 16, colorB, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
                        xC += xStepAB;
                        xB += xStepBC;
                        colorB += colorStepB;
                        yB += SoftwareRaster::width;
                        texVertA += texScanStepA;
                        texVertB += texScanStepB;
                        texVertC += texScanStepC;
                    }
                } else {
                    yC -= yA;
                    yA -= yB;
                    yB = offsets[yB];
                    while (true) {
                        yA--;
                        if (yA < 0) {
                            while (true) {
                                yC--;
                                if (yC < 0) {
                                    return;
                                }
                                drawTexturedAlphaScanline(SoftwareRaster::pixels, texels, yB, xB >> 16, xA >> 16, colorB, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
                                xA += xStepAC;
                                xB += xStepBC;
                                colorB += colorStepB;
                                yB += SoftwareRaster::width;
                                texVertA += texScanStepA;
                                texVertB += texScanStepB;
                                texVertC += texScanStepC;
                            }
                        }
                        drawTexturedAlphaScanline(SoftwareRaster::pixels, texels, yB, xB >> 16, xC >> 16, colorB, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
                        xC += xStepAB;
                        xB += xStepBC;
                        colorB += colorStepB;
                        yB += SoftwareRaster::width;
                        texVertA += texScanStepA;
                        texVertB += texScanStepB;
                        texVertC += texScanStepC;
                    }
                }
            }
        }
    } else if (yC < height) {
        if (yA > height) {
            yA = height;
        }
        if (yB > height) {
            yB = height;
        }
        colorC = (colorC << 9) + colorStepA - colorStepA * xC;
        if (yA < yB) {
            xB = xC <<= 16;
            if (yC < 0) {
                xB -= xStepBC * yC;
                xC -= xStepAC * yC;
                colorC -= colorStepB * yC;
                yC = 0;
            }
            xA <<= 16;
            if (yA < 0) {
                xA -= xStepAB * yA;
                yA = 0;
            }
            yOffset = yC - centerY;
            texVertA += texScanStepA * yOffset;
            texVertB += texScanStepB * yOffset;
            texVertC += texScanStepC * yOffset;
            if (xStepBC < xStepAC) {
                yB -= yA;
                yA -= yC;
                yC = offsets[yC];
                while (true) {
                    yA--;
                    if (yA < 0) {
                        while (true) {
                            yB--;
                            if (yB < 0) {
                                return;
                            }
                            drawTexturedAlphaScanline(SoftwareRaster::pixels, texels, yC, xB >> 16, xA >> 16, colorC, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
                            xB += xStepBC;
                            xA += xStepAB;
                            colorC += colorStepB;
                            yC += SoftwareRaster::width;
                            texVertA += texScanStepA;
                            texVertB += texScanStepB;
                            texVertC += texScanStepC;
                        }
                    }
                    drawTexturedAlphaScanline(SoftwareRaster::pixels, texels, yC, xB >> 16, xC >> 16, colorC, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
                    xB += xStepBC;
                    xC += xStepAC;
                    colorC += colorStepB;
                    yC += SoftwareRaster::width;
                    texVertA += texScanStepA;
                    texVertB += texScanStepB;
                    texVertC += texScanStepC;
                }
            } else {
                yB -= yA;
                yA -= yC;
                yC = offsets[yC];
                while (true) {
                    yA--;
                    if (yA < 0) {
                        while (true) {
                            yB--;
                            if (yB < 0) {
                                return;
                            }
                            drawTexturedAlphaScanline(SoftwareRaster::pixels, texels, yC, xA >> 16, xB >> 16, colorC, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
                            xB += xStepBC;
                            xA += xStepAB;
                            colorC += colorStepB;
                            yC += SoftwareRaster::width;
                            texVertA += texScanStepA;
                            texVertB += texScanStepB;
                            texVertC += texScanStepC;
                        }
                    }
                    drawTexturedAlphaScanline(SoftwareRaster::pixels, texels, yC, xC >> 16, xB >> 16, colorC, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
                    xB += xStepBC;
                    xC += xStepAC;
                    colorC += colorStepB;
                    yC += SoftwareRaster::width;
                    texVertA += texScanStepA;
                    texVertB += texScanStepB;
                    texVertC += texScanStepC;
                }
            }
        } else {
            xA = xC <<= 16;
            if (yC < 0) {
                xA -= xStepBC * yC;
                xC -= xStepAC * yC;
                colorC -= colorStepB * yC;
                yC = 0;
            }
            xB <<= 16;
            if (yB < 0) {
                xB -= xStepAB * yB;
                yB = 0;
            }
            yOffset = yC - centerY;
            texVertA += texScanStepA * yOffset;
            texVertB += texScanStepB * yOffset;
            texVertC += texScanStepC * yOffset;
            if (xStepBC < xStepAC) {
                yA -= yB;
                yB -= yC;
                yC = offsets[yC];
                while (true) {
                    yB--;
                    if (yB < 0) {
                        while (true) {
                            yA--;
                            if (yA < 0) {
                                return;
                            }
                            drawTexturedAlphaScanline(SoftwareRaster::pixels, texels, yC, xB >> 16, xC >> 16, colorC, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
                            xB += xStepAB;
                            xC += xStepAC;
                            colorC += colorStepB;
                            yC += SoftwareRaster::width;
                            texVertA += texScanStepA;
                            texVertB += texScanStepB;
                            texVertC += texScanStepC;
                        }
                    }
                    drawTexturedAlphaScanline(SoftwareRaster::pixels, texels, yC, xA >> 16, xC >> 16, colorC, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
                    xA += xStepBC;
                    xC += xStepAC;
                    colorC += colorStepB;
                    yC += SoftwareRaster::width;
                    texVertA += texScanStepA;
                    texVertB += texScanStepB;
                    texVertC += texScanStepC;
                }
            } else {
                yA -= yB;
                yB -= yC;
                yC = offsets[yC];
                while (true) {
                    yB--;
                    if (yB < 0) {
                        while (true) {
                            yA--;
                            if (yA < 0) {
                                return;
                            }
                            drawTexturedAlphaScanline(SoftwareRaster::pixels, texels, yC, xC >> 16, xB >> 16, colorC, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
                            xB += xStepAB;
                            xC += xStepAC;
                            colorC += colorStepB;
                            yC += SoftwareRaster::width;
                            texVertA += texScanStepA;
                            texVertB += texScanStepB;
                            texVertC += texScanStepC;
                        }
                    }
                    drawTexturedAlphaScanline(SoftwareRaster::pixels, texels, yC, xC >> 16, xA >> 16, colorC, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
                    xA += xStepBC;
                    xC += xStepAC;
                    colorC += colorStepB;
                    yC += SoftwareRaster::width;
                    texVertA += texScanStepA;
                    texVertB += texScanStepB;
                    texVertC += texScanStepC;
                }
            }
        }
    }
}

int Rasteriser::getOffsetRemainder() {
    return jvm::irem(offsets[0], SoftwareRaster::width);
}

void Rasteriser::unpackTextures(jvm::Ref<TextureProvider> provider) {
    textureProvider = provider;
}

void Rasteriser::prepareOffsets() {
    centerX = width / 2;
    centerY = height / 2;
    screenLowerX = -centerX;
    screenUpperX = width - centerX;
    screenLowerY = -centerY;
    screenUpperY = height - centerY;
}

void Rasteriser::drawTexturedAlphaScanline(jvm::JArray<int> dst, jvm::JArray<int> texels, int offset, int xA, int xB, int lightnessA, int lightnessB, int verticalA, int verticalB, int verticalC, int horizontalA, int horizontalB, int horizontalC) {
    if (testX) {
        if (xB > width) {
            xB = width;
        }
        if (xA < 0) {
            xA = 0;
        }
    }
    if (xA >= xB) {
        return;
    }
    offset += xA;
    lightnessA += lightnessB * xA;
    int length = xB - xA;
    int lightness = 0;
    int uvStep = 0;
    int uA = 0;
    int vA = 0;
    int uB = 0;
    int vB = 0;
    int c = 0;
    int delta = 0;
    int color = 0;
    int uv = 0;
    if (!lowDetail) {
        delta = xA - centerX;
        verticalA += (horizontalA >> 3) * delta;
        verticalB += (horizontalB >> 3) * delta;
        verticalC += (horizontalC >> 3) * delta;
        c = verticalC >> 14;
        if (c == 0) {
            uA = 0;
            vA = 0;
        } else {
            uA = jvm::idiv(verticalA, c);
            vA = jvm::idiv(verticalB, c);
        }
        verticalA = verticalA + horizontalA;
        verticalB = verticalB + horizontalB;
        verticalC = verticalC + horizontalC;
        c = verticalC >> 14;
        if (c == 0) {
            uB = 0;
            vB = 0;
        } else {
            uB = jvm::idiv(verticalA, c);
            vB = jvm::idiv(verticalB, c);
        }
        uv = (uA << 18) + vA;
        uvStep = (((uB - uA) >> 3) << 18) + ((vB - vA) >> 3);
        length >>= 3;
        lightnessB <<= 3;
        lightness = lightnessA >> 8;
        if (opaque) {
            if (length > 0) {
                do {
                    color = texels[(uv & 0x3F80) + (jvm::iushr(uv, 25))];
                    dst[offset++] = ((((color & 0xFF00FF) * lightness) & -16711936) + (((color & 0xFF00) * lightness) & 0xFF0000)) >> 8;
                    uv += uvStep;
                    color = texels[(uv & 0x3F80) + (jvm::iushr(uv, 25))];
                    dst[offset++] = ((((color & 0xFF00FF) * lightness) & -16711936) + (((color & 0xFF00) * lightness) & 0xFF0000)) >> 8;
                    uv += uvStep;
                    color = texels[(uv & 0x3F80) + (jvm::iushr(uv, 25))];
                    dst[offset++] = ((((color & 0xFF00FF) * lightness) & -16711936) + (((color & 0xFF00) * lightness) & 0xFF0000)) >> 8;
                    uv += uvStep;
                    color = texels[(uv & 0x3F80) + (jvm::iushr(uv, 25))];
                    dst[offset++] = ((((color & 0xFF00FF) * lightness) & -16711936) + (((color & 0xFF00) * lightness) & 0xFF0000)) >> 8;
                    uv += uvStep;
                    color = texels[(uv & 0x3F80) + (jvm::iushr(uv, 25))];
                    dst[offset++] = ((((color & 0xFF00FF) * lightness) & -16711936) + (((color & 0xFF00) * lightness) & 0xFF0000)) >> 8;
                    uv += uvStep;
                    color = texels[(uv & 0x3F80) + (jvm::iushr(uv, 25))];
                    dst[offset++] = ((((color & 0xFF00FF) * lightness) & -16711936) + (((color & 0xFF00) * lightness) & 0xFF0000)) >> 8;
                    uv += uvStep;
                    color = texels[(uv & 0x3F80) + (jvm::iushr(uv, 25))];
                    dst[offset++] = ((((color & 0xFF00FF) * lightness) & -16711936) + (((color & 0xFF00) * lightness) & 0xFF0000)) >> 8;
                    uv += uvStep;
                    color = texels[(uv & 0x3F80) + (jvm::iushr(uv, 25))];
                    dst[offset++] = ((((color & 0xFF00FF) * lightness) & -16711936) + (((color & 0xFF00) * lightness) & 0xFF0000)) >> 8;
                    uA = uB;
                    vA = vB;
                    verticalA += horizontalA;
                    verticalB += horizontalB;
                    verticalC += horizontalC;
                    c = verticalC >> 14;
                    if (c == 0) {
                        uB = 0;
                        vB = 0;
                    } else {
                        uB = jvm::idiv(verticalA, c);
                        vB = jvm::idiv(verticalB, c);
                    }
                    uv = (uA << 18) + vA;
                    uvStep = (((uB - uA) >> 3) << 18) + ((vB - vA) >> 3);
                    lightnessA += lightnessB;
                    lightness = lightnessA >> 8;
                    length--;
                } while (length > 0);
            }
            length = (xB - xA) & 0x7;
            if (length > 0) {
                do {
                    color = texels[(uv & 0x3F80) + (jvm::iushr(uv, 25))];
                    dst[offset++] = ((((color & 0xFF00FF) * lightness) & -16711936) + (((color & 0xFF00) * lightness) & 0xFF0000)) >> 8;
                    uv += uvStep;
                    length--;
                } while (length > 0);
            }
        } else {
            if (length > 0) {
                do {
                    if ((color = texels[(uv & 0x3F80) + (jvm::iushr(uv, 25))]) != 0) {
                        dst[offset] = ((((color & 0xFF00FF) * lightness) & -16711936) + (((color & 0xFF00) * lightness) & 0xFF0000)) >> 8;
                    }
                    offset++;
                    uv += uvStep;
                    if ((color = texels[(uv & 0x3F80) + (jvm::iushr(uv, 25))]) != 0) {
                        dst[offset] = ((((color & 0xFF00FF) * lightness) & -16711936) + (((color & 0xFF00) * lightness) & 0xFF0000)) >> 8;
                    }
                    offset++;
                    uv += uvStep;
                    if ((color = texels[(uv & 0x3F80) + (jvm::iushr(uv, 25))]) != 0) {
                        dst[offset] = ((((color & 0xFF00FF) * lightness) & -16711936) + (((color & 0xFF00) * lightness) & 0xFF0000)) >> 8;
                    }
                    offset++;
                    uv += uvStep;
                    if ((color = texels[(uv & 0x3F80) + (jvm::iushr(uv, 25))]) != 0) {
                        dst[offset] = ((((color & 0xFF00FF) * lightness) & -16711936) + (((color & 0xFF00) * lightness) & 0xFF0000)) >> 8;
                    }
                    offset++;
                    uv += uvStep;
                    if ((color = texels[(uv & 0x3F80) + (jvm::iushr(uv, 25))]) != 0) {
                        dst[offset] = ((((color & 0xFF00FF) * lightness) & -16711936) + (((color & 0xFF00) * lightness) & 0xFF0000)) >> 8;
                    }
                    offset++;
                    uv += uvStep;
                    if ((color = texels[(uv & 0x3F80) + (jvm::iushr(uv, 25))]) != 0) {
                        dst[offset] = ((((color & 0xFF00FF) * lightness) & -16711936) + (((color & 0xFF00) * lightness) & 0xFF0000)) >> 8;
                    }
                    offset++;
                    uv += uvStep;
                    if ((color = texels[(uv & 0x3F80) + (jvm::iushr(uv, 25))]) != 0) {
                        dst[offset] = ((((color & 0xFF00FF) * lightness) & -16711936) + (((color & 0xFF00) * lightness) & 0xFF0000)) >> 8;
                    }
                    offset++;
                    uv += uvStep;
                    if ((color = texels[(uv & 0x3F80) + (jvm::iushr(uv, 25))]) != 0) {
                        dst[offset] = ((((color & 0xFF00FF) * lightness) & -16711936) + (((color & 0xFF00) * lightness) & 0xFF0000)) >> 8;
                    }
                    offset++;
                    uA = uB;
                    vA = vB;
                    verticalA += horizontalA;
                    verticalB += horizontalB;
                    verticalC += horizontalC;
                    c = verticalC >> 14;
                    if (c == 0) {
                        uB = 0;
                        vB = 0;
                    } else {
                        uB = jvm::idiv(verticalA, c);
                        vB = jvm::idiv(verticalB, c);
                    }
                    uv = (uA << 18) + vA;
                    uvStep = (((uB - uA) >> 3) << 18) + ((vB - vA) >> 3);
                    lightnessA += lightnessB;
                    lightness = lightnessA >> 8;
                    length--;
                } while (length > 0);
            }
            length = (xB - xA) & 0x7;
            if (length > 0) {
                do {
                    if ((color = texels[(uv & 0x3F80) + (jvm::iushr(uv, 25))]) != 0) {
                        dst[offset] = ((((color & 0xFF00FF) * lightness) & -16711936) + (((color & 0xFF00) * lightness) & 0xFF0000)) >> 8;
                    }
                    offset++;
                    uv += uvStep;
                    length--;
                } while (length > 0);
            }
        }
        return;
    }
    delta = xA - centerX;
    verticalA = verticalA + (horizontalA >> 3) * delta;
    verticalB = verticalB + (horizontalB >> 3) * delta;
    verticalC = verticalC + (horizontalC >> 3) * delta;
    c = verticalC >> 12;
    if (c == 0) {
        uA = 0;
        vA = 0;
    } else {
        uA = jvm::idiv(verticalA, c);
        vA = jvm::idiv(verticalB, c);
    }
    verticalA = verticalA + horizontalA;
    verticalB = verticalB + horizontalB;
    verticalC = verticalC + horizontalC;
    c = verticalC >> 12;
    if (c == 0) {
        uB = 0;
        vB = 0;
    } else {
        uB = jvm::idiv(verticalA, c);
        vB = jvm::idiv(verticalB, c);
    }
    uv = (uA << 20) + vA;
    uvStep = (((uB - uA) >> 3) << 20) + ((vB - vA) >> 3);
    length >>= 3;
    lightnessB <<= 3;
    lightness = lightnessA >> 8;
    if (opaque) {
        if (length > 0) {
            do {
                color = texels[(uv & 0xFC0) + (jvm::iushr(uv, 26))];
                dst[offset++] = ((((color & 0xFF00FF) * lightness) & -16711936) + (((color & 0xFF00) * lightness) & 0xFF0000)) >> 8;
                uv += uvStep;
                color = texels[(uv & 0xFC0) + (jvm::iushr(uv, 26))];
                dst[offset++] = ((((color & 0xFF00FF) * lightness) & -16711936) + (((color & 0xFF00) * lightness) & 0xFF0000)) >> 8;
                uv += uvStep;
                color = texels[(uv & 0xFC0) + (jvm::iushr(uv, 26))];
                dst[offset++] = ((((color & 0xFF00FF) * lightness) & -16711936) + (((color & 0xFF00) * lightness) & 0xFF0000)) >> 8;
                uv += uvStep;
                color = texels[(uv & 0xFC0) + (jvm::iushr(uv, 26))];
                dst[offset++] = ((((color & 0xFF00FF) * lightness) & -16711936) + (((color & 0xFF00) * lightness) & 0xFF0000)) >> 8;
                uv += uvStep;
                color = texels[(uv & 0xFC0) + (jvm::iushr(uv, 26))];
                dst[offset++] = ((((color & 0xFF00FF) * lightness) & -16711936) + (((color & 0xFF00) * lightness) & 0xFF0000)) >> 8;
                uv += uvStep;
                color = texels[(uv & 0xFC0) + (jvm::iushr(uv, 26))];
                dst[offset++] = ((((color & 0xFF00FF) * lightness) & -16711936) + (((color & 0xFF00) * lightness) & 0xFF0000)) >> 8;
                uv += uvStep;
                color = texels[(uv & 0xFC0) + (jvm::iushr(uv, 26))];
                dst[offset++] = ((((color & 0xFF00FF) * lightness) & -16711936) + (((color & 0xFF00) * lightness) & 0xFF0000)) >> 8;
                uv += uvStep;
                color = texels[(uv & 0xFC0) + (jvm::iushr(uv, 26))];
                dst[offset++] = ((((color & 0xFF00FF) * lightness) & -16711936) + (((color & 0xFF00) * lightness) & 0xFF0000)) >> 8;
                uA = uB;
                vA = vB;
                verticalA += horizontalA;
                verticalB += horizontalB;
                verticalC += horizontalC;
                c = verticalC >> 12;
                if (c == 0) {
                    uB = 0;
                    vB = 0;
                } else {
                    uB = jvm::idiv(verticalA, c);
                    vB = jvm::idiv(verticalB, c);
                }
                uv = (uA << 20) + vA;
                uvStep = (((uB - uA) >> 3) << 20) + ((vB - vA) >> 3);
                lightnessA += lightnessB;
                lightness = lightnessA >> 8;
                length--;
            } while (length > 0);
        }
        length = (xB - xA) & 0x7;
        if (length > 0) {
            do {
                color = texels[(uv & 0xFC0) + (jvm::iushr(uv, 26))];
                dst[offset++] = ((((color & 0xFF00FF) * lightness) & -16711936) + (((color & 0xFF00) * lightness) & 0xFF0000)) >> 8;
                uv += uvStep;
                length--;
            } while (length > 0);
        }
        return;
    }
    if (length > 0) {
        do {
            if ((color = texels[(uv & 0xFC0) + (jvm::iushr(uv, 26))]) != 0) {
                dst[offset] = ((((color & 0xFF00FF) * lightness) & -16711936) + (((color & 0xFF00) * lightness) & 0xFF0000)) >> 8;
            }
            offset++;
            uv += uvStep;
            if ((color = texels[(uv & 0xFC0) + (jvm::iushr(uv, 26))]) != 0) {
                dst[offset] = ((((color & 0xFF00FF) * lightness) & -16711936) + (((color & 0xFF00) * lightness) & 0xFF0000)) >> 8;
            }
            offset++;
            uv += uvStep;
            if ((color = texels[(uv & 0xFC0) + (jvm::iushr(uv, 26))]) != 0) {
                dst[offset] = ((((color & 0xFF00FF) * lightness) & -16711936) + (((color & 0xFF00) * lightness) & 0xFF0000)) >> 8;
            }
            offset++;
            uv += uvStep;
            if ((color = texels[(uv & 0xFC0) + (jvm::iushr(uv, 26))]) != 0) {
                dst[offset] = ((((color & 0xFF00FF) * lightness) & -16711936) + (((color & 0xFF00) * lightness) & 0xFF0000)) >> 8;
            }
            offset++;
            uv += uvStep;
            if ((color = texels[(uv & 0xFC0) + (jvm::iushr(uv, 26))]) != 0) {
                dst[offset] = ((((color & 0xFF00FF) * lightness) & -16711936) + (((color & 0xFF00) * lightness) & 0xFF0000)) >> 8;
            }
            offset++;
            uv += uvStep;
            if ((color = texels[(uv & 0xFC0) + (jvm::iushr(uv, 26))]) != 0) {
                dst[offset] = ((((color & 0xFF00FF) * lightness) & -16711936) + (((color & 0xFF00) * lightness) & 0xFF0000)) >> 8;
            }
            offset++;
            uv += uvStep;
            if ((color = texels[(uv & 0xFC0) + (jvm::iushr(uv, 26))]) != 0) {
                dst[offset] = ((((color & 0xFF00FF) * lightness) & -16711936) + (((color & 0xFF00) * lightness) & 0xFF0000)) >> 8;
            }
            offset++;
            uv += uvStep;
            if ((color = texels[(uv & 0xFC0) + (jvm::iushr(uv, 26))]) != 0) {
                dst[offset] = ((((color & 0xFF00FF) * lightness) & -16711936) + (((color & 0xFF00) * lightness) & 0xFF0000)) >> 8;
            }
            offset++;
            uA = uB;
            vA = vB;
            verticalA += horizontalA;
            verticalB += horizontalB;
            verticalC += horizontalC;
            c = verticalC >> 12;
            if (c == 0) {
                uB = 0;
                vB = 0;
            } else {
                uB = jvm::idiv(verticalA, c);
                vB = jvm::idiv(verticalB, c);
            }
            uv = (uA << 20) + vA;
            uvStep = (((uB - uA) >> 3) << 20) + ((vB - vA) >> 3);
            lightnessA += lightnessB;
            lightness = lightnessA >> 8;
            length--;
        } while (length > 0);
    }
    length = (xB - xA) & 0x7;
    if (length <= 0) {
        return;
    }
    do {
        if ((color = texels[(uv & 0xFC0) + (jvm::iushr(uv, 26))]) != 0) {
            dst[offset] = ((((color & 0xFF00FF) * lightness) & -16711936) + (((color & 0xFF00) * lightness) & 0xFF0000)) >> 8;
        }
        offset++;
        uv += uvStep;
        length--;
    } while (length > 0);
}

void Rasteriser::drawTexturedScanline(jvm::JArray<int> dst, jvm::JArray<int> texels, int offset, int xA, int xB, int lightnessA, int lightnessB, int verticalA, int verticalB, int verticalC, int horizontalA, int horizontalB, int horizontalC) {
    if (testX) {
        if (xB > width) {
            xB = width;
        }
        if (xA < 0) {
            xA = 0;
        }
    }
    if (xA >= xB) {
        return;
    }
    offset += xA;
    lightnessA += lightnessB * xA;
    int length = xB - xA;
    int lightness = 0;
    int uvStep = 0;
    int uA = 0;
    int vA = 0;
    int uB = 0;
    int vB = 0;
    int c = 0;
    int delta = 0;
    int color = 0;
    int uv = 0;
    if (!lowDetail) {
        delta = xA - centerX;
        verticalA += horizontalA * delta;
        verticalB += horizontalB * delta;
        verticalC += horizontalC * delta;
        c = verticalC >> 14;
        if (c == 0) {
            uA = 0;
            vA = 0;
        } else {
            uA = jvm::idiv(verticalA, c);
            vA = jvm::idiv(verticalB, c);
        }
        verticalA += horizontalA * length;
        verticalB += horizontalB * length;
        verticalC += horizontalC * length;
        c = verticalC >> 14;
        if (c == 0) {
            uB = 0;
            vB = 0;
        } else {
            uB = jvm::idiv(verticalA, c);
            vB = jvm::idiv(verticalB, c);
        }
        uv = (uA << 18) + vA;
        uvStep = ((jvm::idiv((uB - uA), length)) << 18) + jvm::idiv((vB - vA), length);
        length >>= 3;
        lightnessB <<= 3;
        lightness = lightnessA >> 8;
        if (opaque) {
            if (length > 0) {
                do {
                    color = texels[(uv & 0x3F80) + (jvm::iushr(uv, 25))];
                    dst[offset++] = ((((color & 0xFF00FF) * lightness) & -16711936) + (((color & 0xFF00) * lightness) & 0xFF0000)) >> 8;
                    uv += uvStep;
                    color = texels[(uv & 0x3F80) + (jvm::iushr(uv, 25))];
                    dst[offset++] = ((((color & 0xFF00FF) * lightness) & -16711936) + (((color & 0xFF00) * lightness) & 0xFF0000)) >> 8;
                    uv += uvStep;
                    color = texels[(uv & 0x3F80) + (jvm::iushr(uv, 25))];
                    dst[offset++] = ((((color & 0xFF00FF) * lightness) & -16711936) + (((color & 0xFF00) * lightness) & 0xFF0000)) >> 8;
                    uv += uvStep;
                    color = texels[(uv & 0x3F80) + (jvm::iushr(uv, 25))];
                    dst[offset++] = ((((color & 0xFF00FF) * lightness) & -16711936) + (((color & 0xFF00) * lightness) & 0xFF0000)) >> 8;
                    uv += uvStep;
                    color = texels[(uv & 0x3F80) + (jvm::iushr(uv, 25))];
                    dst[offset++] = ((((color & 0xFF00FF) * lightness) & -16711936) + (((color & 0xFF00) * lightness) & 0xFF0000)) >> 8;
                    uv += uvStep;
                    color = texels[(uv & 0x3F80) + (jvm::iushr(uv, 25))];
                    dst[offset++] = ((((color & 0xFF00FF) * lightness) & -16711936) + (((color & 0xFF00) * lightness) & 0xFF0000)) >> 8;
                    uv += uvStep;
                    color = texels[(uv & 0x3F80) + (jvm::iushr(uv, 25))];
                    dst[offset++] = ((((color & 0xFF00FF) * lightness) & -16711936) + (((color & 0xFF00) * lightness) & 0xFF0000)) >> 8;
                    uv += uvStep;
                    color = texels[(uv & 0x3F80) + (jvm::iushr(uv, 25))];
                    dst[offset++] = ((((color & 0xFF00FF) * lightness) & -16711936) + (((color & 0xFF00) * lightness) & 0xFF0000)) >> 8;
                    uv += uvStep;
                    lightnessA += lightnessB;
                    lightness = lightnessA >> 8;
                    length--;
                } while (length > 0);
            }
            length = (xB - xA) & 0x7;
            if (length > 0) {
                do {
                    color = texels[(uv & 0x3F80) + (jvm::iushr(uv, 25))];
                    dst[offset++] = ((((color & 0xFF00FF) * lightness) & -16711936) + (((color & 0xFF00) * lightness) & 0xFF0000)) >> 8;
                    uv += uvStep;
                    length--;
                } while (length > 0);
            }
        } else {
            if (length > 0) {
                do {
                    if ((color = texels[(uv & 0x3F80) + (jvm::iushr(uv, 25))]) != 0) {
                        dst[offset] = ((((color & 0xFF00FF) * lightness) & -16711936) + (((color & 0xFF00) * lightness) & 0xFF0000)) >> 8;
                    }
                    offset++;
                    uv += uvStep;
                    if ((color = texels[(uv & 0x3F80) + (jvm::iushr(uv, 25))]) != 0) {
                        dst[offset] = ((((color & 0xFF00FF) * lightness) & -16711936) + (((color & 0xFF00) * lightness) & 0xFF0000)) >> 8;
                    }
                    offset++;
                    uv += uvStep;
                    if ((color = texels[(uv & 0x3F80) + (jvm::iushr(uv, 25))]) != 0) {
                        dst[offset] = ((((color & 0xFF00FF) * lightness) & -16711936) + (((color & 0xFF00) * lightness) & 0xFF0000)) >> 8;
                    }
                    offset++;
                    uv += uvStep;
                    if ((color = texels[(uv & 0x3F80) + (jvm::iushr(uv, 25))]) != 0) {
                        dst[offset] = ((((color & 0xFF00FF) * lightness) & -16711936) + (((color & 0xFF00) * lightness) & 0xFF0000)) >> 8;
                    }
                    offset++;
                    uv += uvStep;
                    if ((color = texels[(uv & 0x3F80) + (jvm::iushr(uv, 25))]) != 0) {
                        dst[offset] = ((((color & 0xFF00FF) * lightness) & -16711936) + (((color & 0xFF00) * lightness) & 0xFF0000)) >> 8;
                    }
                    offset++;
                    uv += uvStep;
                    if ((color = texels[(uv & 0x3F80) + (jvm::iushr(uv, 25))]) != 0) {
                        dst[offset] = ((((color & 0xFF00FF) * lightness) & -16711936) + (((color & 0xFF00) * lightness) & 0xFF0000)) >> 8;
                    }
                    offset++;
                    uv += uvStep;
                    if ((color = texels[(uv & 0x3F80) + (jvm::iushr(uv, 25))]) != 0) {
                        dst[offset] = ((((color & 0xFF00FF) * lightness) & -16711936) + (((color & 0xFF00) * lightness) & 0xFF0000)) >> 8;
                    }
                    offset++;
                    uv += uvStep;
                    if ((color = texels[(uv & 0x3F80) + (jvm::iushr(uv, 25))]) != 0) {
                        dst[offset] = ((((color & 0xFF00FF) * lightness) & -16711936) + (((color & 0xFF00) * lightness) & 0xFF0000)) >> 8;
                    }
                    offset++;
                    uv += uvStep;
                    lightnessA += lightnessB;
                    lightness = lightnessA >> 8;
                    length--;
                } while (length > 0);
            }
            length = (xB - xA) & 0x7;
            if (length > 0) {
                do {
                    if ((color = texels[(uv & 0x3F80) + (jvm::iushr(uv, 25))]) != 0) {
                        dst[offset] = ((((color & 0xFF00FF) * lightness) & -16711936) + (((color & 0xFF00) * lightness) & 0xFF0000)) >> 8;
                    }
                    offset++;
                    uv += uvStep;
                    length--;
                } while (length > 0);
            }
        }
        return;
    }
    delta = xA - centerX;
    verticalA = verticalA + horizontalA * delta;
    verticalB = verticalB + horizontalB * delta;
    verticalC = verticalC + horizontalC * delta;
    c = verticalC >> 12;
    if (c == 0) {
        uA = 0;
        vA = 0;
    } else {
        uA = jvm::idiv(verticalA, c);
        vA = jvm::idiv(verticalB, c);
    }
    verticalA += horizontalA * length;
    verticalB += horizontalB * length;
    verticalC += horizontalC * length;
    c = verticalC >> 12;
    if (c == 0) {
        uB = 0;
        vB = 0;
    } else {
        uB = jvm::idiv(verticalA, c);
        vB = jvm::idiv(verticalB, c);
    }
    uv = (uA << 20) + vA;
    uvStep = ((jvm::idiv((uB - uA), length)) << 20) + jvm::idiv((vB - vA), length);
    length >>= 3;
    lightnessB = lightnessB << 3;
    lightness = lightnessA >> 8;
    if (opaque) {
        if (length > 0) {
            do {
                color = texels[(uv & 0xFC0) + (jvm::iushr(uv, 26))];
                dst[offset++] = ((((color & 0xFF00FF) * lightness) & -16711936) + (((color & 0xFF00) * lightness) & 0xFF0000)) >> 8;
                uv += uvStep;
                color = texels[(uv & 0xFC0) + (jvm::iushr(uv, 26))];
                dst[offset++] = ((((color & 0xFF00FF) * lightness) & -16711936) + (((color & 0xFF00) * lightness) & 0xFF0000)) >> 8;
                uv += uvStep;
                color = texels[(uv & 0xFC0) + (jvm::iushr(uv, 26))];
                dst[offset++] = ((((color & 0xFF00FF) * lightness) & -16711936) + (((color & 0xFF00) * lightness) & 0xFF0000)) >> 8;
                uv += uvStep;
                color = texels[(uv & 0xFC0) + (jvm::iushr(uv, 26))];
                dst[offset++] = ((((color & 0xFF00FF) * lightness) & -16711936) + (((color & 0xFF00) * lightness) & 0xFF0000)) >> 8;
                uv += uvStep;
                color = texels[(uv & 0xFC0) + (jvm::iushr(uv, 26))];
                dst[offset++] = ((((color & 0xFF00FF) * lightness) & -16711936) + (((color & 0xFF00) * lightness) & 0xFF0000)) >> 8;
                uv += uvStep;
                color = texels[(uv & 0xFC0) + (jvm::iushr(uv, 26))];
                dst[offset++] = ((((color & 0xFF00FF) * lightness) & -16711936) + (((color & 0xFF00) * lightness) & 0xFF0000)) >> 8;
                uv += uvStep;
                color = texels[(uv & 0xFC0) + (jvm::iushr(uv, 26))];
                dst[offset++] = ((((color & 0xFF00FF) * lightness) & -16711936) + (((color & 0xFF00) * lightness) & 0xFF0000)) >> 8;
                uv += uvStep;
                color = texels[(uv & 0xFC0) + (jvm::iushr(uv, 26))];
                dst[offset++] = ((((color & 0xFF00FF) * lightness) & -16711936) + (((color & 0xFF00) * lightness) & 0xFF0000)) >> 8;
                uv += uvStep;
                lightnessA += lightnessB;
                lightness = lightnessA >> 8;
                length--;
            } while (length > 0);
        }
        length = (xB - xA) & 0x7;
        if (length > 0) {
            do {
                color = texels[(uv & 0xFC0) + (jvm::iushr(uv, 26))];
                dst[offset++] = ((((color & 0xFF00FF) * lightness) & -16711936) + (((color & 0xFF00) * lightness) & 0xFF0000)) >> 8;
                uv += uvStep;
                length--;
            } while (length > 0);
        }
        return;
    }
    if (length > 0) {
        do {
            if ((color = texels[(uv & 0xFC0) + (jvm::iushr(uv, 26))]) != 0) {
                dst[offset] = ((((color & 0xFF00FF) * lightness) & -16711936) + (((color & 0xFF00) * lightness) & 0xFF0000)) >> 8;
            }
            offset++;
            uv += uvStep;
            if ((color = texels[(uv & 0xFC0) + (jvm::iushr(uv, 26))]) != 0) {
                dst[offset] = ((((color & 0xFF00FF) * lightness) & -16711936) + (((color & 0xFF00) * lightness) & 0xFF0000)) >> 8;
            }
            offset++;
            uv += uvStep;
            if ((color = texels[(uv & 0xFC0) + (jvm::iushr(uv, 26))]) != 0) {
                dst[offset] = ((((color & 0xFF00FF) * lightness) & -16711936) + (((color & 0xFF00) * lightness) & 0xFF0000)) >> 8;
            }
            offset++;
            uv += uvStep;
            if ((color = texels[(uv & 0xFC0) + (jvm::iushr(uv, 26))]) != 0) {
                dst[offset] = ((((color & 0xFF00FF) * lightness) & -16711936) + (((color & 0xFF00) * lightness) & 0xFF0000)) >> 8;
            }
            offset++;
            uv += uvStep;
            if ((color = texels[(uv & 0xFC0) + (jvm::iushr(uv, 26))]) != 0) {
                dst[offset] = ((((color & 0xFF00FF) * lightness) & -16711936) + (((color & 0xFF00) * lightness) & 0xFF0000)) >> 8;
            }
            offset++;
            uv += uvStep;
            if ((color = texels[(uv & 0xFC0) + (jvm::iushr(uv, 26))]) != 0) {
                dst[offset] = ((((color & 0xFF00FF) * lightness) & -16711936) + (((color & 0xFF00) * lightness) & 0xFF0000)) >> 8;
            }
            offset++;
            uv += uvStep;
            if ((color = texels[(uv & 0xFC0) + (jvm::iushr(uv, 26))]) != 0) {
                dst[offset] = ((((color & 0xFF00FF) * lightness) & -16711936) + (((color & 0xFF00) * lightness) & 0xFF0000)) >> 8;
            }
            offset++;
            uv += uvStep;
            if ((color = texels[(uv & 0xFC0) + (jvm::iushr(uv, 26))]) != 0) {
                dst[offset] = ((((color & 0xFF00FF) * lightness) & -16711936) + (((color & 0xFF00) * lightness) & 0xFF0000)) >> 8;
            }
            uv += uvStep;
            lightnessA += lightnessB;
            lightness = lightnessA >> 8;
            length--;
        } while (length > 0);
    }
    length = (xB - xA) & 0x7;
    if (length <= 0) {
        return;
    }
    do {
        if ((color = texels[(uv & 0xFC0) + (jvm::iushr(uv, 26))]) != 0) {
            dst[offset++] = ((((color & 0xFF00FF) * lightness) & -16711936) + (((color & 0xFF00) * lightness) & 0xFF0000)) >> 8;
        }
        uv += uvStep;
        length--;
    } while (length > 0);
}

void Rasteriser::fillTriangle(int yA, int yB, int yC, int xA, int xB, int xC, int color) {
    int mAB = 0;
    if (yB != yA) {
        mAB = jvm::idiv(((xB - xA) << 16), (yB - yA));
    }
    int mBC = 0;
    if (yC != yB) {
        mBC = jvm::idiv(((xC - xB) << 16), (yC - yB));
    }
    int mAC = 0;
    if (yC != yA) {
        mAC = jvm::idiv(((xA - xC) << 16), (yA - yC));
    }
    if (yA <= yB && yA <= yC) {
        if (yA < height) {
            if (yB > height) {
                yB = height;
            }
            if (yC > height) {
                yC = height;
            }
            if (yB < yC) {
                xC = xA <<= 16;
                if (yA < 0) {
                    xC -= mAC * yA;
                    xA -= mAB * yA;
                    yA = 0;
                }
                xB <<= 16;
                if (yB < 0) {
                    xB -= mBC * yB;
                    yB = 0;
                }
                if ((yA != yB && mAC < mAB) || (yA == yB && mAC > mBC)) {
                    yC -= yB;
                    yB -= yA;
                    yA = offsets[yA];
                    while (true) {
                        yB--;
                        if (yB < 0) {
                            while (true) {
                                yC--;
                                if (yC < 0) {
                                    return;
                                }
                                drawScanline(SoftwareRaster::pixels, yA, color, xC >> 16, xB >> 16);
                                xC += mAC;
                                xB += mBC;
                                yA += SoftwareRaster::width;
                            }
                        }
                        drawScanline(SoftwareRaster::pixels, yA, color, xC >> 16, xA >> 16);
                        xC += mAC;
                        xA += mAB;
                        yA += SoftwareRaster::width;
                    }
                } else {
                    yC -= yB;
                    yB -= yA;
                    yA = offsets[yA];
                    while (true) {
                        yB--;
                        if (yB < 0) {
                            while (true) {
                                yC--;
                                if (yC < 0) {
                                    return;
                                }
                                drawScanline(SoftwareRaster::pixels, yA, color, xB >> 16, xC >> 16);
                                xC += mAC;
                                xB += mBC;
                                yA += SoftwareRaster::width;
                            }
                        }
                        drawScanline(SoftwareRaster::pixels, yA, color, xA >> 16, xC >> 16);
                        xC += mAC;
                        xA += mAB;
                        yA += SoftwareRaster::width;
                    }
                }
            } else {
                xB = xA <<= 16;
                if (yA < 0) {
                    xB -= mAC * yA;
                    xA -= mAB * yA;
                    yA = 0;
                }
                xC <<= 16;
                if (yC < 0) {
                    xC -= mBC * yC;
                    yC = 0;
                }
                if ((yA != yC && mAC < mAB) || (yA == yC && mBC > mAB)) {
                    yB -= yC;
                    yC -= yA;
                    yA = offsets[yA];
                    while (true) {
                        yC--;
                        if (yC < 0) {
                            while (true) {
                                yB--;
                                if (yB < 0) {
                                    return;
                                }
                                drawScanline(SoftwareRaster::pixels, yA, color, xC >> 16, xA >> 16);
                                xC += mBC;
                                xA += mAB;
                                yA += SoftwareRaster::width;
                            }
                        }
                        drawScanline(SoftwareRaster::pixels, yA, color, xB >> 16, xA >> 16);
                        xB += mAC;
                        xA += mAB;
                        yA += SoftwareRaster::width;
                    }
                } else {
                    yB -= yC;
                    yC -= yA;
                    yA = offsets[yA];
                    while (true) {
                        yC--;
                        if (yC < 0) {
                            while (true) {
                                yB--;
                                if (yB < 0) {
                                    return;
                                }
                                drawScanline(SoftwareRaster::pixels, yA, color, xA >> 16, xC >> 16);
                                xC += mBC;
                                xA += mAB;
                                yA += SoftwareRaster::width;
                            }
                        }
                        drawScanline(SoftwareRaster::pixels, yA, color, xA >> 16, xB >> 16);
                        xB += mAC;
                        xA += mAB;
                        yA += SoftwareRaster::width;
                    }
                }
            }
        }
    } else if (yB <= yC) {
        if (yB < height) {
            if (yC > height) {
                yC = height;
            }
            if (yA > height) {
                yA = height;
            }
            if (yC < yA) {
                xA = xB <<= 16;
                if (yB < 0) {
                    xA -= mAB * yB;
                    xB -= mBC * yB;
                    yB = 0;
                }
                xC <<= 16;
                if (yC < 0) {
                    xC -= mAC * yC;
                    yC = 0;
                }
                if ((yB != yC && mAB < mBC) || (yB == yC && mAB > mAC)) {
                    yA -= yC;
                    yC -= yB;
                    yB = offsets[yB];
                    while (true) {
                        yC--;
                        if (yC < 0) {
                            while (true) {
                                yA--;
                                if (yA < 0) {
                                    return;
                                }
                                drawScanline(SoftwareRaster::pixels, yB, color, xA >> 16, xC >> 16);
                                xA += mAB;
                                xC += mAC;
                                yB += SoftwareRaster::width;
                            }
                        }
                        drawScanline(SoftwareRaster::pixels, yB, color, xA >> 16, xB >> 16);
                        xA += mAB;
                        xB += mBC;
                        yB += SoftwareRaster::width;
                    }
                } else {
                    yA -= yC;
                    yC -= yB;
                    yB = offsets[yB];
                    while (true) {
                        yC--;
                        if (yC < 0) {
                            while (true) {
                                yA--;
                                if (yA < 0) {
                                    return;
                                }
                                drawScanline(SoftwareRaster::pixels, yB, color, xC >> 16, xA >> 16);
                                xA += mAB;
                                xC += mAC;
                                yB += SoftwareRaster::width;
                            }
                        }
                        drawScanline(SoftwareRaster::pixels, yB, color, xB >> 16, xA >> 16);
                        xA += mAB;
                        xB += mBC;
                        yB += SoftwareRaster::width;
                    }
                }
            } else {
                xC = xB <<= 16;
                if (yB < 0) {
                    xC -= mAB * yB;
                    xB -= mBC * yB;
                    yB = 0;
                }
                xA <<= 16;
                if (yA < 0) {
                    xA -= mAC * yA;
                    yA = 0;
                }
                if (mAB < mBC) {
                    yC -= yA;
                    yA -= yB;
                    yB = offsets[yB];
                    while (true) {
                        yA--;
                        if (yA < 0) {
                            while (true) {
                                yC--;
                                if (yC < 0) {
                                    return;
                                }
                                drawScanline(SoftwareRaster::pixels, yB, color, xA >> 16, xB >> 16);
                                xA += mAC;
                                xB += mBC;
                                yB += SoftwareRaster::width;
                            }
                        }
                        drawScanline(SoftwareRaster::pixels, yB, color, xC >> 16, xB >> 16);
                        xC += mAB;
                        xB += mBC;
                        yB += SoftwareRaster::width;
                    }
                } else {
                    yC -= yA;
                    yA -= yB;
                    yB = offsets[yB];
                    while (true) {
                        yA--;
                        if (yA < 0) {
                            while (true) {
                                yC--;
                                if (yC < 0) {
                                    return;
                                }
                                drawScanline(SoftwareRaster::pixels, yB, color, xB >> 16, xA >> 16);
                                xA += mAC;
                                xB += mBC;
                                yB += SoftwareRaster::width;
                            }
                        }
                        drawScanline(SoftwareRaster::pixels, yB, color, xB >> 16, xC >> 16);
                        xC += mAB;
                        xB += mBC;
                        yB += SoftwareRaster::width;
                    }
                }
            }
        }
    } else if (yC < height) {
        if (yA > height) {
            yA = height;
        }
        if (yB > height) {
            yB = height;
        }
        if (yA < yB) {
            xB = xC <<= 16;
            if (yC < 0) {
                xB -= mBC * yC;
                xC -= mAC * yC;
                yC = 0;
            }
            xA <<= 16;
            if (yA < 0) {
                xA -= mAB * yA;
                yA = 0;
            }
            if (mBC < mAC) {
                yB -= yA;
                yA -= yC;
                yC = offsets[yC];
                while (true) {
                    yA--;
                    if (yA < 0) {
                        while (true) {
                            yB--;
                            if (yB < 0) {
                                return;
                            }
                            drawScanline(SoftwareRaster::pixels, yC, color, xB >> 16, xA >> 16);
                            xB += mBC;
                            xA += mAB;
                            yC += SoftwareRaster::width;
                        }
                    }
                    drawScanline(SoftwareRaster::pixels, yC, color, xB >> 16, xC >> 16);
                    xB += mBC;
                    xC += mAC;
                    yC += SoftwareRaster::width;
                }
            } else {
                yB -= yA;
                yA -= yC;
                yC = offsets[yC];
                while (true) {
                    yA--;
                    if (yA < 0) {
                        while (true) {
                            yB--;
                            if (yB < 0) {
                                return;
                            }
                            drawScanline(SoftwareRaster::pixels, yC, color, xA >> 16, xB >> 16);
                            xB += mBC;
                            xA += mAB;
                            yC += SoftwareRaster::width;
                        }
                    }
                    drawScanline(SoftwareRaster::pixels, yC, color, xC >> 16, xB >> 16);
                    xB += mBC;
                    xC += mAC;
                    yC += SoftwareRaster::width;
                }
            }
        } else {
            xA = xC <<= 16;
            if (yC < 0) {
                xA -= mBC * yC;
                xC -= mAC * yC;
                yC = 0;
            }
            xB <<= 16;
            if (yB < 0) {
                xB -= mAB * yB;
                yB = 0;
            }
            if (mBC < mAC) {
                yA -= yB;
                yB -= yC;
                yC = offsets[yC];
                while (true) {
                    yB--;
                    if (yB < 0) {
                        while (true) {
                            yA--;
                            if (yA < 0) {
                                return;
                            }
                            drawScanline(SoftwareRaster::pixels, yC, color, xB >> 16, xC >> 16);
                            xB += mAB;
                            xC += mAC;
                            yC += SoftwareRaster::width;
                        }
                    }
                    drawScanline(SoftwareRaster::pixels, yC, color, xA >> 16, xC >> 16);
                    xA += mBC;
                    xC += mAC;
                    yC += SoftwareRaster::width;
                }
            } else {
                yA -= yB;
                yB -= yC;
                yC = offsets[yC];
                while (true) {
                    yB--;
                    if (yB < 0) {
                        while (true) {
                            yA--;
                            if (yA < 0) {
                                return;
                            }
                            drawScanline(SoftwareRaster::pixels, yC, color, xC >> 16, xB >> 16);
                            xB += mAB;
                            xC += mAC;
                            yC += SoftwareRaster::width;
                        }
                    }
                    drawScanline(SoftwareRaster::pixels, yC, color, xC >> 16, xA >> 16);
                    xA += mBC;
                    xC += mAC;
                    yC += SoftwareRaster::width;
                }
            }
        }
    }
}

void Rasteriser::setBounds(int right, int bottom) {
    int offset = offsets[0];
    int top = jvm::idiv(offset, SoftwareRaster::width);
    int left = offset - top * SoftwareRaster::width;
    centerX = right - left;
    centerY = bottom - top;
    screenLowerX = -centerX;
    screenUpperX = width - centerX;
    screenLowerY = -centerY;
    screenUpperY = height - centerY;
}

void Rasteriser::drawGouraudScanline(jvm::JArray<int> pixels, int offset, int xA, int xB, int colorA, int colorStep) {
    if (testX) {
        if (xB > width) {
            xB = width;
        }
        if (xA < 0) {
            xA = 0;
        }
    }
    if (xA >= xB) {
        return;
    }
    offset += xA;
    colorA += colorStep * xA;
    int alpha = 0;
    int invAlpha = 0;
    int srcColor = 0;
    int length = 0;
    int color = 0;
    if (!jagged) {
        length = xB - xA;
        if (Rasteriser::alpha == 0) {
            do {
                pixels[offset++] = palette[colorA >> 8];
                colorA += colorStep;
                length--;
            } while (length > 0);
        } else {
            alpha = Rasteriser::alpha;
            invAlpha = 256 - Rasteriser::alpha;
            do {
                color = palette[colorA >> 8];
                colorA += colorStep;
                color = ((((color & 0xFF00FF) * invAlpha) >> 8) & 0xFF00FF) + ((((color & 0xFF00) * invAlpha) >> 8) & 0xFF00);
                srcColor = pixels[offset];
                pixels[offset++] = color + ((((srcColor & 0xFF00FF) * alpha) >> 8) & 0xFF00FF) + ((((srcColor & 0xFF00) * alpha) >> 8) & 0xFF00);
                length--;
            } while (length > 0);
        }
    } else {
        length = (xB - xA) >> 2;
        colorStep <<= 2;
        if (Rasteriser::alpha == 0) {
            if (length > 0) {
                do {
                    color = palette[colorA >> 8];
                    colorA += colorStep;
                    pixels[offset++] = color;
                    pixels[offset++] = color;
                    pixels[offset++] = color;
                    pixels[offset++] = color;
                    length--;
                } while (length > 0);
            }
            length = (xB - xA) & 0x3;
            if (length > 0) {
                color = palette[colorA >> 8];
                do {
                    pixels[offset++] = color;
                    length--;
                } while (length > 0);
            }
        } else {
            alpha = Rasteriser::alpha;
            invAlpha = 256 - Rasteriser::alpha;
            if (length > 0) {
                do {
                    color = palette[colorA >> 8];
                    colorA += colorStep;
                    color = ((((color & 0xFF00FF) * invAlpha) >> 8) & 0xFF00FF) + ((((color & 0xFF00) * invAlpha) >> 8) & 0xFF00);
                    srcColor = pixels[offset];
                    pixels[offset++] = color + ((((srcColor & 0xFF00FF) * alpha) >> 8) & 0xFF00FF) + ((((srcColor & 0xFF00) * alpha) >> 8) & 0xFF00);
                    srcColor = pixels[offset];
                    pixels[offset++] = color + ((((srcColor & 0xFF00FF) * alpha) >> 8) & 0xFF00FF) + ((((srcColor & 0xFF00) * alpha) >> 8) & 0xFF00);
                    srcColor = pixels[offset];
                    pixels[offset++] = color + ((((srcColor & 0xFF00FF) * alpha) >> 8) & 0xFF00FF) + ((((srcColor & 0xFF00) * alpha) >> 8) & 0xFF00);
                    srcColor = pixels[offset];
                    pixels[offset++] = color + ((((srcColor & 0xFF00FF) * alpha) >> 8) & 0xFF00FF) + ((((srcColor & 0xFF00) * alpha) >> 8) & 0xFF00);
                    length--;
                } while (length > 0);
            }
            length = (xB - xA) & 0x3;
            if (length <= 0) {
                return;
            }
            color = palette[colorA >> 8];
            color = ((((color & 0xFF00FF) * invAlpha) >> 8) & 0xFF00FF) + ((((color & 0xFF00) * invAlpha) >> 8) & 0xFF00);
            do {
                srcColor = pixels[offset];
                pixels[offset++] = color + ((((srcColor & 0xFF00FF) * alpha) >> 8) & 0xFF00FF) + ((((srcColor & 0xFF00) * alpha) >> 8) & 0xFF00);
                length--;
            } while (length > 0);
        }
    }
}

void Rasteriser::fillSpriteTriangle(jvm::JArray<int8_t> dst, int yA, int yB, int yC, int xA, int xB, int xC, int stride) {
    int xStepAB = 0;
    if (yB != yA) {
        xStepAB = jvm::idiv(((xB - xA) << 16), (yB - yA));
    }
    int xStepBC = 0;
    if (yC != yB) {
        xStepBC = jvm::idiv(((xC - xB) << 16), (yC - yB));
    }
    int xStepAC = 0;
    if (yC != yA) {
        xStepAC = jvm::idiv(((xA - xC) << 16), (yA - yC));
    }
    if (yA <= yB && yA <= yC) {
        if (yB < yC) {
            xC = xA <<= 16;
            if (yA < 0) {
                xC -= xStepAC * yA;
                xA -= xStepAB * yA;
                yA = 0;
            }
            xB <<= 16;
            if (yB < 0) {
                xB -= xStepBC * yB;
                yB = 0;
            }
            if (((yA == yB) || (xStepAC >= xStepAB)) && ((yA != yB) || (xStepAC <= xStepBC))) {
                yC -= yB;
                yB -= yA;
                yA *= stride;
                while (true) {
                    yB--;
                    if (yB < 0) {
                        while (true) {
                            yC--;
                            if (yC < 0) {
                                return;
                            }
                            drawSpriteScanline(dst, yA, xB >> 16, xC >> 16);
                            xC += xStepAC;
                            xB += xStepBC;
                            yA += stride;
                        }
                    }
                    drawSpriteScanline(dst, yA, xA >> 16, xC >> 16);
                    xC += xStepAC;
                    xA += xStepAB;
                    yA += stride;
                }
            } else {
                yC -= yB;
                yB -= yA;
                yA *= stride;
                while (true) {
                    yB--;
                    if (yB < 0) {
                        while (true) {
                            yC--;
                            if (yC < 0) {
                                return;
                            }
                            drawSpriteScanline(dst, yA, xC >> 16, xB >> 16);
                            xC += xStepAC;
                            xB += xStepBC;
                            yA += stride;
                        }
                    }
                    drawSpriteScanline(dst, yA, xC >> 16, xA >> 16);
                    xC += xStepAC;
                    xA += xStepAB;
                    yA += stride;
                }
            }
        } else {
            xB = xA <<= 16;
            if (yA < 0) {
                xB -= xStepAC * yA;
                xA -= xStepAB * yA;
                yA = 0;
            }
            xC <<= 16;
            if (yC < 0) {
                xC -= xStepBC * yC;
                yC = 0;
            }
            if (((yA == yC) || (xStepAC >= xStepAB)) && ((yA != yC) || (xStepBC <= xStepAB))) {
                yB -= yC;
                yC -= yA;
                yA *= stride;
                while (true) {
                    yC--;
                    if (yC < 0) {
                        while (true) {
                            yB--;
                            if (yB < 0) {
                                return;
                            }
                            drawSpriteScanline(dst, yA, xA >> 16, xC >> 16);
                            xC += xStepBC;
                            xA += xStepAB;
                            yA += stride;
                        }
                    }
                    drawSpriteScanline(dst, yA, xA >> 16, xB >> 16);
                    xB += xStepAC;
                    xA += xStepAB;
                    yA += stride;
                }
            } else {
                yB -= yC;
                yC -= yA;
                yA *= stride;
                while (true) {
                    yC--;
                    if (yC < 0) {
                        while (true) {
                            yB--;
                            if (yB < 0) {
                                return;
                            }
                            drawSpriteScanline(dst, yA, xC >> 16, xA >> 16);
                            xC += xStepBC;
                            xA += xStepAB;
                            yA += stride;
                        }
                    }
                    drawSpriteScanline(dst, yA, xB >> 16, xA >> 16);
                    xB += xStepAC;
                    xA += xStepAB;
                    yA += stride;
                }
            }
        }
    } else if (yB <= yC) {
        if (yC < yA) {
            xA = xB <<= 16;
            if (yB < 0) {
                xA -= xStepAB * yB;
                xB -= xStepBC * yB;
                yB = 0;
            }
            xC <<= 16;
            if (yC < 0) {
                xC -= xStepAC * yC;
                yC = 0;
            }
            if ((yB != yC && xStepAB < xStepBC) || (yB == yC && xStepAB > xStepAC)) {
                yA -= yC;
                yC -= yB;
                yB *= stride;
                while (true) {
                    yC--;
                    if (yC < 0) {
                        while (true) {
                            yA--;
                            if (yA < 0) {
                                return;
                            }
                            drawSpriteScanline(dst, yB, xA >> 16, xC >> 16);
                            xA += xStepAB;
                            xC += xStepAC;
                            yB += stride;
                        }
                    }
                    drawSpriteScanline(dst, yB, xA >> 16, xB >> 16);
                    xA += xStepAB;
                    xB += xStepBC;
                    yB += stride;
                }
            } else {
                yA -= yC;
                yC -= yB;
                yB *= stride;
                while (true) {
                    yC--;
                    if (yC < 0) {
                        while (true) {
                            yA--;
                            if (yA < 0) {
                                return;
                            }
                            drawSpriteScanline(dst, yB, xC >> 16, xA >> 16);
                            xA += xStepAB;
                            xC += xStepAC;
                            yB += stride;
                        }
                    }
                    drawSpriteScanline(dst, yB, xB >> 16, xA >> 16);
                    xA += xStepAB;
                    xB += xStepBC;
                    yB += stride;
                }
            }
        } else {
            xC = xB <<= 16;
            if (yB < 0) {
                xC -= xStepAB * yB;
                xB -= xStepBC * yB;
                yB = 0;
            }
            xA <<= 16;
            if (yA < 0) {
                xA -= xStepAC * yA;
                yA = 0;
            }
            if (xStepAB < xStepBC) {
                yC -= yA;
                yA -= yB;
                yB *= stride;
                while (true) {
                    yA--;
                    if (yA < 0) {
                        while (true) {
                            yC--;
                            if (yC < 0) {
                                return;
                            }
                            drawSpriteScanline(dst, yB, xA >> 16, xB >> 16);
                            xA += xStepAC;
                            xB += xStepBC;
                            yB += stride;
                        }
                    }
                    drawSpriteScanline(dst, yB, xC >> 16, xB >> 16);
                    xC += xStepAB;
                    xB += xStepBC;
                    yB += stride;
                }
            } else {
                yC -= yA;
                yA -= yB;
                yB *= stride;
                while (true) {
                    yA--;
                    if (yA < 0) {
                        while (true) {
                            yC--;
                            if (yC < 0) {
                                return;
                            }
                            drawSpriteScanline(dst, yB, xB >> 16, xA >> 16);
                            xA += xStepAC;
                            xB += xStepBC;
                            yB += stride;
                        }
                    }
                    drawSpriteScanline(dst, yB, xB >> 16, xC >> 16);
                    xC += xStepAB;
                    xB += xStepBC;
                    yB += stride;
                }
            }
        }
    } else if (yA < yB) {
        xB = xC <<= 16;
        if (yC < 0) {
            xB -= xStepBC * yC;
            xC -= xStepAC * yC;
            yC = 0;
        }
        xA <<= 16;
        if (yA < 0) {
            xA -= xStepAB * yA;
            yA = 0;
        }
        if (xStepBC < xStepAC) {
            yB -= yA;
            yA -= yC;
            yC *= stride;
            while (true) {
                yA--;
                if (yA < 0) {
                    while (true) {
                        yB--;
                        if (yB < 0) {
                            return;
                        }
                        drawSpriteScanline(dst, yC, xB >> 16, xA >> 16);
                        xB += xStepBC;
                        xA += xStepAB;
                        yC += stride;
                    }
                }
                drawSpriteScanline(dst, yC, xB >> 16, xC >> 16);
                xB += xStepBC;
                xC += xStepAC;
                yC += stride;
            }
        } else {
            yB -= yA;
            yA -= yC;
            yC *= stride;
            while (true) {
                yA--;
                if (yA < 0) {
                    while (true) {
                        yB--;
                        if (yB < 0) {
                            return;
                        }
                        drawSpriteScanline(dst, yC, xA >> 16, xB >> 16);
                        xB += xStepBC;
                        xA += xStepAB;
                        yC += stride;
                    }
                }
                drawSpriteScanline(dst, yC, xC >> 16, xB >> 16);
                xB += xStepBC;
                xC += xStepAC;
                yC += stride;
            }
        }
    } else {
        xA = xC <<= 16;
        if (yC < 0) {
            xA -= xStepBC * yC;
            xC -= xStepAC * yC;
            yC = 0;
        }
        xB <<= 16;
        if (yB < 0) {
            xB -= xStepAB * yB;
            yB = 0;
        }
        if (xStepBC < xStepAC) {
            yA -= yB;
            yB -= yC;
            yC *= stride;
            while (true) {
                yB--;
                if (yB < 0) {
                    while (true) {
                        yA--;
                        if (yA < 0) {
                            return;
                        }
                        drawSpriteScanline(dst, yC, xB >> 16, xC >> 16);
                        xB += xStepAB;
                        xC += xStepAC;
                        yC += stride;
                    }
                }
                drawSpriteScanline(dst, yC, xA >> 16, xC >> 16);
                xA += xStepBC;
                xC += xStepAC;
                yC += stride;
            }
        } else {
            yA -= yB;
            yB -= yC;
            yC *= stride;
            while (true) {
                yB--;
                if (yB < 0) {
                    while (true) {
                        yA--;
                        if (yA < 0) {
                            return;
                        }
                        drawSpriteScanline(dst, yC, xC >> 16, xB >> 16);
                        xB += xStepAB;
                        xC += xStepAC;
                        yC += stride;
                    }
                }
                drawSpriteScanline(dst, yC, xC >> 16, xA >> 16);
                xA += xStepBC;
                xC += xStepAC;
                yC += stride;
            }
        }
    }
}

void Rasteriser::testPoints(int a, int b, int c) {
    testX = (a < 0) || (a > width) || (b < 0) || (b > width) || (c < 0) || (c > width);
}

void Rasteriser::drawScanline(jvm::JArray<int> pixels, int offset, int color, int xA, int xB) {
    if (testX) {
        if (xB > width) {
            xB = width;
        }
        if (xA < 0) {
            xA = 0;
        }
    }
    if (xA >= xB) {
        return;
    }
    offset += xA;
    int length = (xB - xA) >> 2;
    if (Rasteriser::alpha == 0) {
        while (true) {
            length--;
            if (length < 0) {
                length = (xB - xA) & 0x3;
                while (true) {
                    length--;
                    if (length < 0) {
                        return;
                    }
                    pixels[offset++] = color;
                }
            }
            pixels[offset++] = color;
            pixels[offset++] = color;
            pixels[offset++] = color;
            pixels[offset++] = color;
        }
    } else if (Rasteriser::alpha == 254) {
        while (true) {
            length--;
            if (length < 0) {
                length = (xB - xA) & 0x3;
                while (true) {
                    length--;
                    if (length < 0) {
                        return;
                    }
                    [&]() -> int { int seq1 = offset++; return pixels[seq1] = pixels[offset]; }();
                }
            }
            pixels[offset++] = color;
            pixels[offset++] = color;
            pixels[offset++] = color;
            pixels[offset++] = color;
        }
    } else {
        int alpha = Rasteriser::alpha;
        int invAlpha = 256 - Rasteriser::alpha;
        int sample = ((((color & 0xFF00FF) * invAlpha) >> 8) & 0xFF00FF) + ((((color & 0xFF00) * invAlpha) >> 8) & 0xFF00);
        while (true) {
            length--;
            int srcColor = 0;
            if (length < 0) {
                length = (xB - xA) & 0x3;
                while (true) {
                    length--;
                    if (length < 0) {
                        return;
                    }
                    srcColor = pixels[offset];
                    pixels[offset++] = sample + ((((srcColor & 0xFF00FF) * alpha) >> 8) & 0xFF00FF) + ((((srcColor & 0xFF00) * alpha) >> 8) & 0xFF00);
                }
            }
            srcColor = pixels[offset];
            pixels[offset++] = sample + ((((srcColor & 0xFF00FF) * alpha) >> 8) & 0xFF00FF) + ((((srcColor & 0xFF00) * alpha) >> 8) & 0xFF00);
            srcColor = pixels[offset];
            pixels[offset++] = sample + ((((srcColor & 0xFF00FF) * alpha) >> 8) & 0xFF00FF) + ((((srcColor & 0xFF00) * alpha) >> 8) & 0xFF00);
            srcColor = pixels[offset];
            pixels[offset++] = sample + ((((srcColor & 0xFF00FF) * alpha) >> 8) & 0xFF00FF) + ((((srcColor & 0xFF00) * alpha) >> 8) & 0xFF00);
            srcColor = pixels[offset];
            pixels[offset++] = sample + ((((srcColor & 0xFF00FF) * alpha) >> 8) & 0xFF00FF) + ((((srcColor & 0xFF00) * alpha) >> 8) & 0xFF00);
        }
    }
}

void Rasteriser::calculateBrightness() {
    int offset = 0;
    for (int y = 0; y < 512; y++) {
        double hue = (double)(y >> 3) / 64.0 + 0.0078125;
        double saturation = (double)(y & 0x7) / 8.0 + 0.0625;
        for (int x = 0; x < 128; x++) {
            double lightness = (double)x / 128.0;
            double r = lightness;
            double g = lightness;
            double b = lightness;
            if (saturation != 0.0) {
                double q = 0;
                if (lightness < 0.5) {
                    q = lightness * (saturation + 1.0);
                } else {
                    q = lightness + saturation - lightness * saturation;
                }
                double p = lightness * 2.0 - q;
                double t = hue + 0.3333333333333333;
                if (t > 1.0) {
                    t--;
                }
                double d11 = hue - 0.3333333333333333;
                if (d11 < 0.0) {
                    d11++;
                }
                if (t * 6.0 < 1.0) {
                    r = p + (q - p) * 6.0 * t;
                } else if (t * 2.0 < 1.0) {
                    r = q;
                } else if (t * 3.0 < 2.0) {
                    r = p + (q - p) * (0.6666666666666666 - t) * 6.0;
                } else {
                    r = p;
                }
                if (hue * 6.0 < 1.0) {
                    g = p + (q - p) * 6.0 * hue;
                } else if (hue * 2.0 < 1.0) {
                    g = q;
                } else if (hue * 3.0 < 2.0) {
                    g = p + (q - p) * (0.6666666666666666 - hue) * 6.0;
                } else {
                    g = p;
                }
                if (d11 * 6.0 < 1.0) {
                    b = p + (q - p) * 6.0 * d11;
                } else if (d11 * 2.0 < 1.0) {
                    b = q;
                } else if (d11 * 3.0 < 2.0) {
                    b = p + (q - p) * (0.6666666666666666 - d11) * 6.0;
                } else {
                    b = p;
                }
            }
            r = std::pow(r, (double)brightness);
            g = std::pow(g, (double)brightness);
            b = std::pow(b, (double)brightness);
            int intR = jvm::d2i((r * 256.0));
            int intG = jvm::d2i((g * 256.0));
            int intB = jvm::d2i((b * 256.0));
            int rgb = (intR << 16) + (intG << 8) + intB;
            if (rgb == 0) {
                rgb = 1;
            }
            palette[offset++] = rgb;
        }
    }
}

void Rasteriser::prepareOffsets(int left, int top, int right, int bottom) {
    width = right - left;
    height = bottom - top;
    prepareOffsets();
    if (offsets.length() < height) {
        offsets = jvm::JArray<int>(IntUtils::clp2(height));
    }
    int x = top * SoftwareRaster::width + left;
    for (int y = 0; y < height; y++) {
        offsets[y] = x;
        x += SoftwareRaster::width;
    }
}

void Rasteriser::randBrightness(float start) {
    brightness = start;
    brightness = (float)((double)brightness + jvm::mathRandom() * 0.03 - 0.015);
}

int Rasteriser::getOffset() {
    return jvm::idiv(offsets[0], SoftwareRaster::width);
}

void Rasteriser::fillGouraudTriangle(int yA, int yB, int yC, int xA, int xB, int xC, int colorA, int colorB, int colorC) {
    int dxAB = xB - xA;
    int dyAB = yB - yA;
    int dxAC = xC - xA;
    int dyAC = yC - yA;
    int colorStepAB = colorB - colorA;
    int colorStepAC = colorC - colorA;
    int xStepBC = 0;
    if (yC == yB) {
        xStepBC = 0;
    } else {
        xStepBC = jvm::idiv(((xC - xB) << 16), (yC - yB));
    }
    int xStepAB = 0;
    if (yB == yA) {
        xStepAB = 0;
    } else {
        xStepAB = jvm::idiv((dxAB << 16), dyAB);
    }
    int xStepAC = 0;
    if (yC == yA) {
        xStepAC = 0;
    } else {
        xStepAC = jvm::idiv((dxAC << 16), dyAC);
    }
    int length = dxAB * dyAC - dxAC * dyAB;
    if (length == 0) {
        return;
    }
    int colorStepA = jvm::idiv(((colorStepAB * dyAC - colorStepAC * dyAB) << 8), length);
    int colorStepB = jvm::idiv(((colorStepAC * dxAB - colorStepAB * dxAC) << 8), length);
    if (yA <= yB && yA <= yC) {
        if (yA < height) {
            if (yB > height) {
                yB = height;
            }
            if (yC > height) {
                yC = height;
            }
            colorA = (colorA << 8) + colorStepA - colorStepA * xA;
            if (yB < yC) {
                xC = xA <<= 16;
                if (yA < 0) {
                    xC -= xStepAC * yA;
                    xA -= xStepAB * yA;
                    colorA -= colorStepB * yA;
                    yA = 0;
                }
                xB <<= 16;
                if (yB < 0) {
                    xB -= xStepBC * yB;
                    yB = 0;
                }
                if (((yA == yB) || (xStepAC >= xStepAB)) && ((yA != yB) || (xStepAC <= xStepBC))) {
                    yC -= yB;
                    yB -= yA;
                    yA = offsets[yA];
                    while (true) {
                        yB--;
                        if (yB < 0) {
                            while (true) {
                                yC--;
                                if (yC < 0) {
                                    return;
                                }
                                drawGouraudScanline(SoftwareRaster::pixels, yA, xB >> 16, xC >> 16, colorA, colorStepA);
                                xC += xStepAC;
                                xB += xStepBC;
                                colorA += colorStepB;
                                yA += SoftwareRaster::width;
                            }
                        }
                        drawGouraudScanline(SoftwareRaster::pixels, yA, xA >> 16, xC >> 16, colorA, colorStepA);
                        xC += xStepAC;
                        xA += xStepAB;
                        colorA += colorStepB;
                        yA += SoftwareRaster::width;
                    }
                } else {
                    yC -= yB;
                    yB -= yA;
                    yA = offsets[yA];
                    while (true) {
                        yB--;
                        if (yB < 0) {
                            while (true) {
                                yC--;
                                if (yC < 0) {
                                    return;
                                }
                                drawGouraudScanline(SoftwareRaster::pixels, yA, xC >> 16, xB >> 16, colorA, colorStepA);
                                xC += xStepAC;
                                xB += xStepBC;
                                colorA += colorStepB;
                                yA += SoftwareRaster::width;
                            }
                        }
                        drawGouraudScanline(SoftwareRaster::pixels, yA, xC >> 16, xA >> 16, colorA, colorStepA);
                        xC += xStepAC;
                        xA += xStepAB;
                        colorA += colorStepB;
                        yA += SoftwareRaster::width;
                    }
                }
            } else {
                xB = xA <<= 16;
                if (yA < 0) {
                    xB -= xStepAC * yA;
                    xA -= xStepAB * yA;
                    colorA -= colorStepB * yA;
                    yA = 0;
                }
                xC <<= 16;
                if (yC < 0) {
                    xC -= xStepBC * yC;
                    yC = 0;
                }
                if ((yA != yC && xStepAC < xStepAB) || (yA == yC && xStepBC > xStepAB)) {
                    yB -= yC;
                    yC -= yA;
                    yA = offsets[yA];
                    while (true) {
                        yC--;
                        if (yC < 0) {
                            while (true) {
                                yB--;
                                if (yB < 0) {
                                    return;
                                }
                                drawGouraudScanline(SoftwareRaster::pixels, yA, xC >> 16, xA >> 16, colorA, colorStepA);
                                xC += xStepBC;
                                xA += xStepAB;
                                colorA += colorStepB;
                                yA += SoftwareRaster::width;
                            }
                        }
                        drawGouraudScanline(SoftwareRaster::pixels, yA, xB >> 16, xA >> 16, colorA, colorStepA);
                        xB += xStepAC;
                        xA += xStepAB;
                        colorA += colorStepB;
                        yA += SoftwareRaster::width;
                    }
                } else {
                    yB -= yC;
                    yC -= yA;
                    yA = offsets[yA];
                    while (true) {
                        yC--;
                        if (yC < 0) {
                            while (true) {
                                yB--;
                                if (yB < 0) {
                                    return;
                                }
                                drawGouraudScanline(SoftwareRaster::pixels, yA, xA >> 16, xC >> 16, colorA, colorStepA);
                                xC += xStepBC;
                                xA += xStepAB;
                                colorA += colorStepB;
                                yA += SoftwareRaster::width;
                            }
                        }
                        drawGouraudScanline(SoftwareRaster::pixels, yA, xA >> 16, xB >> 16, colorA, colorStepA);
                        xB += xStepAC;
                        xA += xStepAB;
                        colorA += colorStepB;
                        yA += SoftwareRaster::width;
                    }
                }
            }
        }
    } else if (yB <= yC) {
        if (yB < height) {
            if (yC > height) {
                yC = height;
            }
            if (yA > height) {
                yA = height;
            }
            colorB = (colorB << 8) + colorStepA - colorStepA * xB;
            if (yC < yA) {
                xA = xB <<= 16;
                if (yB < 0) {
                    xA -= xStepAB * yB;
                    xB -= xStepBC * yB;
                    colorB -= colorStepB * yB;
                    yB = 0;
                }
                xC <<= 16;
                if (yC < 0) {
                    xC -= xStepAC * yC;
                    yC = 0;
                }
                if (((yB == yC) || (xStepAB >= xStepBC)) && ((yB != yC) || (xStepAB <= xStepAC))) {
                    yA -= yC;
                    yC -= yB;
                    yB = offsets[yB];
                    while (true) {
                        yC--;
                        if (yC < 0) {
                            while (true) {
                                yA--;
                                if (yA < 0) {
                                    return;
                                }
                                drawGouraudScanline(SoftwareRaster::pixels, yB, xC >> 16, xA >> 16, colorB, colorStepA);
                                xA += xStepAB;
                                xC += xStepAC;
                                colorB += colorStepB;
                                yB += SoftwareRaster::width;
                            }
                        }
                        drawGouraudScanline(SoftwareRaster::pixels, yB, xB >> 16, xA >> 16, colorB, colorStepA);
                        xA += xStepAB;
                        xB += xStepBC;
                        colorB += colorStepB;
                        yB += SoftwareRaster::width;
                    }
                } else {
                    yA -= yC;
                    yC -= yB;
                    yB = offsets[yB];
                    while (true) {
                        yC--;
                        if (yC < 0) {
                            while (true) {
                                yA--;
                                if (yA < 0) {
                                    return;
                                }
                                drawGouraudScanline(SoftwareRaster::pixels, yB, xA >> 16, xC >> 16, colorB, colorStepA);
                                xA += xStepAB;
                                xC += xStepAC;
                                colorB += colorStepB;
                                yB += SoftwareRaster::width;
                            }
                        }
                        drawGouraudScanline(SoftwareRaster::pixels, yB, xA >> 16, xB >> 16, colorB, colorStepA);
                        xA += xStepAB;
                        xB += xStepBC;
                        colorB += colorStepB;
                        yB += SoftwareRaster::width;
                    }
                }
            } else {
                xC = xB <<= 16;
                if (yB < 0) {
                    xC -= xStepAB * yB;
                    xB -= xStepBC * yB;
                    colorB -= colorStepB * yB;
                    yB = 0;
                }
                xA <<= 16;
                if (yA < 0) {
                    xA -= xStepAC * yA;
                    yA = 0;
                }
                if (xStepAB < xStepBC) {
                    yC -= yA;
                    yA -= yB;
                    yB = offsets[yB];
                    while (true) {
                        yA--;
                        if (yA < 0) {
                            while (true) {
                                yC--;
                                if (yC < 0) {
                                    return;
                                }
                                drawGouraudScanline(SoftwareRaster::pixels, yB, xA >> 16, xB >> 16, colorB, colorStepA);
                                xA += xStepAC;
                                xB += xStepBC;
                                colorB += colorStepB;
                                yB += SoftwareRaster::width;
                            }
                        }
                        drawGouraudScanline(SoftwareRaster::pixels, yB, xC >> 16, xB >> 16, colorB, colorStepA);
                        xC += xStepAB;
                        xB += xStepBC;
                        colorB += colorStepB;
                        yB += SoftwareRaster::width;
                    }
                } else {
                    yC -= yA;
                    yA -= yB;
                    yB = offsets[yB];
                    while (true) {
                        yA--;
                        if (yA < 0) {
                            while (true) {
                                yC--;
                                if (yC < 0) {
                                    return;
                                }
                                drawGouraudScanline(SoftwareRaster::pixels, yB, xB >> 16, xA >> 16, colorB, colorStepA);
                                xA += xStepAC;
                                xB += xStepBC;
                                colorB += colorStepB;
                                yB += SoftwareRaster::width;
                            }
                        }
                        drawGouraudScanline(SoftwareRaster::pixels, yB, xB >> 16, xC >> 16, colorB, colorStepA);
                        xC += xStepAB;
                        xB += xStepBC;
                        colorB += colorStepB;
                        yB += SoftwareRaster::width;
                    }
                }
            }
        }
    } else if (yC < height) {
        if (yA > height) {
            yA = height;
        }
        if (yB > height) {
            yB = height;
        }
        colorC = (colorC << 8) + colorStepA - colorStepA * xC;
        if (yA < yB) {
            xB = xC <<= 16;
            if (yC < 0) {
                xB -= xStepBC * yC;
                xC -= xStepAC * yC;
                colorC -= colorStepB * yC;
                yC = 0;
            }
            xA <<= 16;
            if (yA < 0) {
                xA -= xStepAB * yA;
                yA = 0;
            }
            if (xStepBC < xStepAC) {
                yB -= yA;
                yA -= yC;
                yC = offsets[yC];
                while (true) {
                    yA--;
                    if (yA < 0) {
                        while (true) {
                            yB--;
                            if (yB < 0) {
                                return;
                            }
                            drawGouraudScanline(SoftwareRaster::pixels, yC, xB >> 16, xA >> 16, colorC, colorStepA);
                            xB += xStepBC;
                            xA += xStepAB;
                            colorC += colorStepB;
                            yC += SoftwareRaster::width;
                        }
                    }
                    drawGouraudScanline(SoftwareRaster::pixels, yC, xB >> 16, xC >> 16, colorC, colorStepA);
                    xB += xStepBC;
                    xC += xStepAC;
                    colorC += colorStepB;
                    yC += SoftwareRaster::width;
                }
            } else {
                yB -= yA;
                yA -= yC;
                yC = offsets[yC];
                while (true) {
                    yA--;
                    if (yA < 0) {
                        while (true) {
                            yB--;
                            if (yB < 0) {
                                return;
                            }
                            drawGouraudScanline(SoftwareRaster::pixels, yC, xA >> 16, xB >> 16, colorC, colorStepA);
                            xB += xStepBC;
                            xA += xStepAB;
                            colorC += colorStepB;
                            yC += SoftwareRaster::width;
                        }
                    }
                    drawGouraudScanline(SoftwareRaster::pixels, yC, xC >> 16, xB >> 16, colorC, colorStepA);
                    xB += xStepBC;
                    xC += xStepAC;
                    colorC += colorStepB;
                    yC += SoftwareRaster::width;
                }
            }
        } else {
            xA = xC <<= 16;
            if (yC < 0) {
                xA -= xStepBC * yC;
                xC -= xStepAC * yC;
                colorC -= colorStepB * yC;
                yC = 0;
            }
            xB <<= 16;
            if (yB < 0) {
                xB -= xStepAB * yB;
                yB = 0;
            }
            if (xStepBC < xStepAC) {
                yA -= yB;
                yB -= yC;
                yC = offsets[yC];
                while (true) {
                    yB--;
                    if (yB < 0) {
                        while (true) {
                            yA--;
                            if (yA < 0) {
                                return;
                            }
                            drawGouraudScanline(SoftwareRaster::pixels, yC, xB >> 16, xC >> 16, colorC, colorStepA);
                            xB += xStepAB;
                            xC += xStepAC;
                            colorC += colorStepB;
                            yC += SoftwareRaster::width;
                        }
                    }
                    drawGouraudScanline(SoftwareRaster::pixels, yC, xA >> 16, xC >> 16, colorC, colorStepA);
                    xA += xStepBC;
                    xC += xStepAC;
                    colorC += colorStepB;
                    yC += SoftwareRaster::width;
                }
            } else {
                yA -= yB;
                yB -= yC;
                yC = offsets[yC];
                while (true) {
                    yB--;
                    if (yB < 0) {
                        while (true) {
                            yA--;
                            if (yA < 0) {
                                return;
                            }
                            drawGouraudScanline(SoftwareRaster::pixels, yC, xC >> 16, xB >> 16, colorC, colorStepA);
                            xB += xStepAB;
                            xC += xStepAC;
                            colorC += colorStepB;
                            yC += SoftwareRaster::width;
                        }
                    }
                    drawGouraudScanline(SoftwareRaster::pixels, yC, xC >> 16, xA >> 16, colorC, colorStepA);
                    xA += xStepBC;
                    xC += xStepAC;
                    colorC += colorStepB;
                    yC += SoftwareRaster::width;
                }
            }
        }
    }
}

void Rasteriser::drawSpriteScanline(jvm::JArray<int8_t> dst, int off, int yB, int yC) {
    if (yB >= yC) {
        return;
    }
    off += yB;
    int count = (yC - yB) >> 2;
    while (true) {
        count--;
        if (count < 0) {
            count = (yC - yB) & 0x3;
            while (true) {
                count--;
                if (count < 0) {
                    return;
                }
                dst[off++] = (int8_t)1;
            }
        }
        dst[off++] = (int8_t)1;
        dst[off++] = (int8_t)1;
        dst[off++] = (int8_t)1;
        dst[off++] = (int8_t)1;
    }
}

// static initializers, in Java's textual order
void Rasteriser::clinit() {
    palette = jvm::JArray<int>(65536);
    offsets = jvm::JArray<int>(1024);
}

} // namespace rt4
