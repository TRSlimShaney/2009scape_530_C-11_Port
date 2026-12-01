// rt4/Rasteriser.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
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

// ---- Rasteriser ------------------------------------------------------------

jint Rasteriser::centerY;
jvm::Ref<TextureProvider> Rasteriser::textureProvider;
jint Rasteriser::screenLowerX;
jint Rasteriser::screenUpperX;
jint Rasteriser::screenLowerY;
jint Rasteriser::screenUpperY;
jint Rasteriser::height;
jint Rasteriser::centerX;
jint Rasteriser::width;
jvm::JArray<jint> Rasteriser::palette;
jvm::JArray<jint> Rasteriser::offsets;
jboolean Rasteriser::textureHasTransparency = false;
jboolean Rasteriser::opaque = false;
jboolean Rasteriser::jagged = true;
jboolean Rasteriser::lowDetail = false;
jfloat Rasteriser::brightness = 1.0f;
jboolean Rasteriser::testX = false;
jint Rasteriser::alpha = 0;

Rasteriser::Rasteriser() {
}

Rasteriser::~Rasteriser() {
}

// client!hf.a ()V
void Rasteriser::prepare() {
    Rasteriser::prepareOffsets(SoftwareRaster::clipLeft, SoftwareRaster::clipTop, SoftwareRaster::clipRight, SoftwareRaster::clipBottom);
}

// client!hf.a (IIIIIIIIIIIIIIIIIII)V
void Rasteriser::fillTexturedTriangle(jint yA, jint yB, jint yC, jint xA, jint xB, jint xC, jint colorA, jint colorB, jint colorC, jint viewXA, jint viewXB, jint viewXC, jint viewYA, jint viewYB, jint viewYC, jint viewZA, jint viewZB, jint viewZC, jint textureId) {
    jvm::JArray<jint> texels = Rasteriser::textureProvider->getAnimatedPixels(textureId, Rasteriser::brightness);
    if (texels == nullptr) {
        jint averageColor = Rasteriser::textureProvider->getAverageColor(textureId);
        Rasteriser::fillGouraudTriangle(yA, yB, yC, xA, xB, xC, ColorUtils::multiplyLightness(averageColor, colorA), ColorUtils::multiplyLightness(averageColor, colorB), ColorUtils::multiplyLightness(averageColor, colorC));
        return;
    }
    Rasteriser::lowDetail = Rasteriser::textureProvider->isLowDetail(textureId);
    Rasteriser::opaque = Rasteriser::textureProvider->isOpaque(textureId);
    jint dxAB = xB - xA;
    jint dyAB = yB - yA;
    jint dxAC = xC - xA;
    jint dyAC = yC - yA;
    jint colorStepAB = colorB - colorA;
    jint colorStepAC = colorC - colorA;
    jint xStepAB = 0;
    if (yB != yA) {
        xStepAB = jvm::idiv(((xB - xA) << 16), (yB - yA));
    }
    jint xStepBC = 0;
    if (yC != yB) {
        xStepBC = jvm::idiv(((xC - xB) << 16), (yC - yB));
    }
    jint xStepAC = 0;
    if (yC != yA) {
        xStepAC = jvm::idiv(((xA - xC) << 16), (yA - yC));
    }
    jint length = dxAB * dyAC - dxAC * dyAB;
    if (length == 0) {
        return;
    }
    jint colorStepA = jvm::idiv(((colorStepAB * dyAC - colorStepAC * dyAB) << 9), length);
    jint colorStepB = jvm::idiv(((colorStepAC * dxAB - colorStepAB * dxAC) << 9), length);
    jint edgeABx = viewXA - viewXB;
    jint edgeABy = viewYA - viewYB;
    jint edgeABz = viewZA - viewZB;
    jint edgeACx = viewXC - viewXA;
    jint edgeACy = viewYC - viewYA;
    jint edgeACz = viewZC - viewZA;
    jint texVertA = (edgeACx * viewYA - edgeACy * viewXA) << 14;
    jint texHorizA = (edgeACy * viewZA - edgeACz * viewYA) << 5;
    jint texScanStepA = (edgeACz * viewXA - edgeACx * viewZA) << 5;
    jint texVertB = (edgeABx * viewYA - edgeABy * viewXA) << 14;
    jint texHorizB = (edgeABy * viewZA - edgeABz * viewYA) << 5;
    jint texScanStepB = (edgeABz * viewXA - edgeABx * viewZA) << 5;
    jint texVertC = (edgeABy * edgeACx - edgeABx * edgeACy) << 14;
    jint texHorizC = (edgeABz * edgeACy - edgeABy * edgeACz) << 5;
    jint texScanStepC = (edgeABx * edgeACz - edgeABz * edgeACx) << 5;
    jint yOffset = 0;
    if (yA <= yB && yA <= yC) {
        if (yA < Rasteriser::height) {
            if (yB > Rasteriser::height) {
                yB = Rasteriser::height;
            }
            if (yC > Rasteriser::height) {
                yC = Rasteriser::height;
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
                yOffset = yA - Rasteriser::centerY;
                texVertA += texScanStepA * yOffset;
                texVertB += texScanStepB * yOffset;
                texVertC += texScanStepC * yOffset;
                if ((yA != yB && xStepAC < xStepAB) || (yA == yB && xStepAC > xStepBC)) {
                    yC -= yB;
                    yB -= yA;
                    yA = Rasteriser::offsets[yA];
                    while (true) {
                        yB--;
                        if (yB < 0) {
                            while (true) {
                                yC--;
                                if (yC < 0) {
                                    return;
                                }
                                Rasteriser::drawTexturedScanline(SoftwareRaster::pixels, texels, yA, xC >> 16, xB >> 16, colorA, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
                                xC += xStepAC;
                                xB += xStepBC;
                                colorA += colorStepB;
                                yA += SoftwareRaster::width;
                                texVertA += texScanStepA;
                                texVertB += texScanStepB;
                                texVertC += texScanStepC;
                            }
                        }
                        Rasteriser::drawTexturedScanline(SoftwareRaster::pixels, texels, yA, xC >> 16, xA >> 16, colorA, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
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
                    yA = Rasteriser::offsets[yA];
                    while (true) {
                        yB--;
                        if (yB < 0) {
                            while (true) {
                                yC--;
                                if (yC < 0) {
                                    return;
                                }
                                Rasteriser::drawTexturedScanline(SoftwareRaster::pixels, texels, yA, xB >> 16, xC >> 16, colorA, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
                                xC += xStepAC;
                                xB += xStepBC;
                                colorA += colorStepB;
                                yA += SoftwareRaster::width;
                                texVertA += texScanStepA;
                                texVertB += texScanStepB;
                                texVertC += texScanStepC;
                            }
                        }
                        Rasteriser::drawTexturedScanline(SoftwareRaster::pixels, texels, yA, xA >> 16, xC >> 16, colorA, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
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
                yOffset = yA - Rasteriser::centerY;
                texVertA += texScanStepA * yOffset;
                texVertB += texScanStepB * yOffset;
                texVertC += texScanStepC * yOffset;
                if (((yA == yC) || (xStepAC >= xStepAB)) && ((yA != yC) || (xStepBC <= xStepAB))) {
                    yB -= yC;
                    yC -= yA;
                    yA = Rasteriser::offsets[yA];
                    while (true) {
                        yC--;
                        if (yC < 0) {
                            while (true) {
                                yB--;
                                if (yB < 0) {
                                    return;
                                }
                                Rasteriser::drawTexturedScanline(SoftwareRaster::pixels, texels, yA, xA >> 16, xC >> 16, colorA, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
                                xC += xStepBC;
                                xA += xStepAB;
                                colorA += colorStepB;
                                yA += SoftwareRaster::width;
                                texVertA += texScanStepA;
                                texVertB += texScanStepB;
                                texVertC += texScanStepC;
                            }
                        }
                        Rasteriser::drawTexturedScanline(SoftwareRaster::pixels, texels, yA, xA >> 16, xB >> 16, colorA, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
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
                    yA = Rasteriser::offsets[yA];
                    while (true) {
                        yC--;
                        if (yC < 0) {
                            while (true) {
                                yB--;
                                if (yB < 0) {
                                    return;
                                }
                                Rasteriser::drawTexturedScanline(SoftwareRaster::pixels, texels, yA, xC >> 16, xA >> 16, colorA, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
                                xC += xStepBC;
                                xA += xStepAB;
                                colorA += colorStepB;
                                yA += SoftwareRaster::width;
                                texVertA += texScanStepA;
                                texVertB += texScanStepB;
                                texVertC += texScanStepC;
                            }
                        }
                        Rasteriser::drawTexturedScanline(SoftwareRaster::pixels, texels, yA, xB >> 16, xA >> 16, colorA, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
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
        if (yB < Rasteriser::height) {
            if (yC > Rasteriser::height) {
                yC = Rasteriser::height;
            }
            if (yA > Rasteriser::height) {
                yA = Rasteriser::height;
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
                yOffset = yB - Rasteriser::centerY;
                texVertA += texScanStepA * yOffset;
                texVertB += texScanStepB * yOffset;
                texVertC += texScanStepC * yOffset;
                if ((yB != yC && xStepAB < xStepBC) || (yB == yC && xStepAB > xStepAC)) {
                    yA -= yC;
                    yC -= yB;
                    yB = Rasteriser::offsets[yB];
                    while (true) {
                        yC--;
                        if (yC < 0) {
                            while (true) {
                                yA--;
                                if (yA < 0) {
                                    return;
                                }
                                Rasteriser::drawTexturedScanline(SoftwareRaster::pixels, texels, yB, xA >> 16, xC >> 16, colorB, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
                                xA += xStepAB;
                                xC += xStepAC;
                                colorB += colorStepB;
                                yB += SoftwareRaster::width;
                                texVertA += texScanStepA;
                                texVertB += texScanStepB;
                                texVertC += texScanStepC;
                            }
                        }
                        Rasteriser::drawTexturedScanline(SoftwareRaster::pixels, texels, yB, xA >> 16, xB >> 16, colorB, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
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
                    yB = Rasteriser::offsets[yB];
                    while (true) {
                        yC--;
                        if (yC < 0) {
                            while (true) {
                                yA--;
                                if (yA < 0) {
                                    return;
                                }
                                Rasteriser::drawTexturedScanline(SoftwareRaster::pixels, texels, yB, xC >> 16, xA >> 16, colorB, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
                                xA += xStepAB;
                                xC += xStepAC;
                                colorB += colorStepB;
                                yB += SoftwareRaster::width;
                                texVertA += texScanStepA;
                                texVertB += texScanStepB;
                                texVertC += texScanStepC;
                            }
                        }
                        Rasteriser::drawTexturedScanline(SoftwareRaster::pixels, texels, yB, xB >> 16, xA >> 16, colorB, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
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
                yOffset = yB - Rasteriser::centerY;
                texVertA += texScanStepA * yOffset;
                texVertB += texScanStepB * yOffset;
                texVertC += texScanStepC * yOffset;
                if (xStepAB < xStepBC) {
                    yC -= yA;
                    yA -= yB;
                    yB = Rasteriser::offsets[yB];
                    while (true) {
                        yA--;
                        if (yA < 0) {
                            while (true) {
                                yC--;
                                if (yC < 0) {
                                    return;
                                }
                                Rasteriser::drawTexturedScanline(SoftwareRaster::pixels, texels, yB, xA >> 16, xB >> 16, colorB, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
                                xA += xStepAC;
                                xB += xStepBC;
                                colorB += colorStepB;
                                yB += SoftwareRaster::width;
                                texVertA += texScanStepA;
                                texVertB += texScanStepB;
                                texVertC += texScanStepC;
                            }
                        }
                        Rasteriser::drawTexturedScanline(SoftwareRaster::pixels, texels, yB, xC >> 16, xB >> 16, colorB, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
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
                    yB = Rasteriser::offsets[yB];
                    while (true) {
                        yA--;
                        if (yA < 0) {
                            while (true) {
                                yC--;
                                if (yC < 0) {
                                    return;
                                }
                                Rasteriser::drawTexturedScanline(SoftwareRaster::pixels, texels, yB, xB >> 16, xA >> 16, colorB, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
                                xA += xStepAC;
                                xB += xStepBC;
                                colorB += colorStepB;
                                yB += SoftwareRaster::width;
                                texVertA += texScanStepA;
                                texVertB += texScanStepB;
                                texVertC += texScanStepC;
                            }
                        }
                        Rasteriser::drawTexturedScanline(SoftwareRaster::pixels, texels, yB, xB >> 16, xC >> 16, colorB, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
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
    } else if (yC < Rasteriser::height) {
        if (yA > Rasteriser::height) {
            yA = Rasteriser::height;
        }
        if (yB > Rasteriser::height) {
            yB = Rasteriser::height;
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
            yOffset = yC - Rasteriser::centerY;
            texVertA += texScanStepA * yOffset;
            texVertB += texScanStepB * yOffset;
            texVertC += texScanStepC * yOffset;
            if (xStepBC < xStepAC) {
                yB -= yA;
                yA -= yC;
                yC = Rasteriser::offsets[yC];
                while (true) {
                    yA--;
                    if (yA < 0) {
                        while (true) {
                            yB--;
                            if (yB < 0) {
                                return;
                            }
                            Rasteriser::drawTexturedScanline(SoftwareRaster::pixels, texels, yC, xB >> 16, xA >> 16, colorC, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
                            xB += xStepBC;
                            xA += xStepAB;
                            colorC += colorStepB;
                            yC += SoftwareRaster::width;
                            texVertA += texScanStepA;
                            texVertB += texScanStepB;
                            texVertC += texScanStepC;
                        }
                    }
                    Rasteriser::drawTexturedScanline(SoftwareRaster::pixels, texels, yC, xB >> 16, xC >> 16, colorC, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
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
                yC = Rasteriser::offsets[yC];
                while (true) {
                    yA--;
                    if (yA < 0) {
                        while (true) {
                            yB--;
                            if (yB < 0) {
                                return;
                            }
                            Rasteriser::drawTexturedScanline(SoftwareRaster::pixels, texels, yC, xA >> 16, xB >> 16, colorC, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
                            xB += xStepBC;
                            xA += xStepAB;
                            colorC += colorStepB;
                            yC += SoftwareRaster::width;
                            texVertA += texScanStepA;
                            texVertB += texScanStepB;
                            texVertC += texScanStepC;
                        }
                    }
                    Rasteriser::drawTexturedScanline(SoftwareRaster::pixels, texels, yC, xC >> 16, xB >> 16, colorC, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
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
            yOffset = yC - Rasteriser::centerY;
            texVertA += texScanStepA * yOffset;
            texVertB += texScanStepB * yOffset;
            texVertC += texScanStepC * yOffset;
            if (xStepBC < xStepAC) {
                yA -= yB;
                yB -= yC;
                yC = Rasteriser::offsets[yC];
                while (true) {
                    yB--;
                    if (yB < 0) {
                        while (true) {
                            yA--;
                            if (yA < 0) {
                                return;
                            }
                            Rasteriser::drawTexturedScanline(SoftwareRaster::pixels, texels, yC, xB >> 16, xC >> 16, colorC, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
                            xB += xStepAB;
                            xC += xStepAC;
                            colorC += colorStepB;
                            yC += SoftwareRaster::width;
                            texVertA += texScanStepA;
                            texVertB += texScanStepB;
                            texVertC += texScanStepC;
                        }
                    }
                    Rasteriser::drawTexturedScanline(SoftwareRaster::pixels, texels, yC, xA >> 16, xC >> 16, colorC, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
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
                yC = Rasteriser::offsets[yC];
                while (true) {
                    yB--;
                    if (yB < 0) {
                        while (true) {
                            yA--;
                            if (yA < 0) {
                                return;
                            }
                            Rasteriser::drawTexturedScanline(SoftwareRaster::pixels, texels, yC, xC >> 16, xB >> 16, colorC, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
                            xB += xStepAB;
                            xC += xStepAC;
                            colorC += colorStepB;
                            yC += SoftwareRaster::width;
                            texVertA += texScanStepA;
                            texVertB += texScanStepB;
                            texVertC += texScanStepC;
                        }
                    }
                    Rasteriser::drawTexturedScanline(SoftwareRaster::pixels, texels, yC, xC >> 16, xA >> 16, colorC, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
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

// client!hf.a (F)V
void Rasteriser::setBrightness(jfloat brightness) {
    Rasteriser::randBrightness(brightness);
    Rasteriser::calculateBrightness();
}

// client!hf.b (IIIIIIIIIIIIIIIIIII)V
void Rasteriser::fillTexturedAlphaTriangle(jint yA, jint yB, jint yC, jint xA, jint xB, jint xC, jint colorA, jint colorB, jint colorC, jint viewXA, jint viewXB, jint viewXC, jint viewYA, jint viewYB, jint viewYC, jint viewZA, jint viewZB, jint viewZC, jint textureId) {
    jvm::JArray<jint> texels = Rasteriser::textureProvider->getAnimatedPixels(textureId, Rasteriser::brightness);
    if ((texels == nullptr) || (Rasteriser::alpha > 10)) {
        jint average = Rasteriser::textureProvider->getAverageColor(textureId);
        Rasteriser::textureHasTransparency = true;
        Rasteriser::fillGouraudTriangle(yA, yB, yC, xA, xB, xC, ColorUtils::multiplyLightness(average, colorA), ColorUtils::multiplyLightness(average, colorB), ColorUtils::multiplyLightness(average, colorC));
        return;
    }
    Rasteriser::lowDetail = Rasteriser::textureProvider->isLowDetail(textureId);
    Rasteriser::opaque = Rasteriser::textureProvider->isOpaque(textureId);
    jint dxAB = xB - xA;
    jint dyAB = yB - yA;
    jint dxAC = xC - xA;
    jint dyAC = yC - yA;
    jint colorStepAB = colorB - colorA;
    jint colorStepAC = colorC - colorA;
    jint xStepAB = 0;
    if (yB != yA) {
        xStepAB = jvm::idiv(((xB - xA) << 16), (yB - yA));
    }
    jint xStepBC = 0;
    if (yC != yB) {
        xStepBC = jvm::idiv(((xC - xB) << 16), (yC - yB));
    }
    jint xStepAC = 0;
    if (yC != yA) {
        xStepAC = jvm::idiv(((xA - xC) << 16), (yA - yC));
    }
    jint length = dxAB * dyAC - dxAC * dyAB;
    if (length == 0) {
        return;
    }
    jint colorStepA = jvm::idiv(((colorStepAB * dyAC - colorStepAC * dyAB) << 9), length);
    jint colorStepB = jvm::idiv(((colorStepAC * dxAB - colorStepAB * dxAC) << 9), length);
    jint edgeABx = viewXA - viewXB;
    jint edgeABy = viewYA - viewYB;
    jint edgeABz = viewZA - viewZB;
    jint edgeACx = viewXC - viewXA;
    jint edgeACy = viewYC - viewYA;
    jint edgeACz = viewZC - viewZA;
    jint texVertA = (edgeACx * viewYA - edgeACy * viewXA) << 14;
    jint texHorizA = (edgeACy * viewZA - edgeACz * viewYA) << 8;
    jint texScanStepA = (edgeACz * viewXA - edgeACx * viewZA) << 5;
    jint texVertB = (edgeABx * viewYA - edgeABy * viewXA) << 14;
    jint texHorizB = (edgeABy * viewZA - edgeABz * viewYA) << 8;
    jint texScanStepB = (edgeABz * viewXA - edgeABx * viewZA) << 5;
    jint texVertC = (edgeABy * edgeACx - edgeABx * edgeACy) << 14;
    jint texHorizC = (edgeABz * edgeACy - edgeABy * edgeACz) << 8;
    jint texScanStepC = (edgeABx * edgeACz - edgeABz * edgeACx) << 5;
    jint yOffset = 0;
    if (yA <= yB && yA <= yC) {
        if (yA < Rasteriser::height) {
            if (yB > Rasteriser::height) {
                yB = Rasteriser::height;
            }
            if (yC > Rasteriser::height) {
                yC = Rasteriser::height;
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
                yOffset = yA - Rasteriser::centerY;
                texVertA += texScanStepA * yOffset;
                texVertB += texScanStepB * yOffset;
                texVertC += texScanStepC * yOffset;
                if ((yA != yB && xStepAC < xStepAB) || (yA == yB && xStepAC > xStepBC)) {
                    yC -= yB;
                    yB -= yA;
                    yA = Rasteriser::offsets[yA];
                    while (true) {
                        yB--;
                        if (yB < 0) {
                            while (true) {
                                yC--;
                                if (yC < 0) {
                                    return;
                                }
                                Rasteriser::drawTexturedAlphaScanline(SoftwareRaster::pixels, texels, yA, xC >> 16, xB >> 16, colorA, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
                                xC += xStepAC;
                                xB += xStepBC;
                                colorA += colorStepB;
                                yA += SoftwareRaster::width;
                                texVertA += texScanStepA;
                                texVertB += texScanStepB;
                                texVertC += texScanStepC;
                            }
                        }
                        Rasteriser::drawTexturedAlphaScanline(SoftwareRaster::pixels, texels, yA, xC >> 16, xA >> 16, colorA, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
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
                    yA = Rasteriser::offsets[yA];
                    while (true) {
                        yB--;
                        if (yB < 0) {
                            while (true) {
                                yC--;
                                if (yC < 0) {
                                    return;
                                }
                                Rasteriser::drawTexturedAlphaScanline(SoftwareRaster::pixels, texels, yA, xB >> 16, xC >> 16, colorA, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
                                xC += xStepAC;
                                xB += xStepBC;
                                colorA += colorStepB;
                                yA += SoftwareRaster::width;
                                texVertA += texScanStepA;
                                texVertB += texScanStepB;
                                texVertC += texScanStepC;
                            }
                        }
                        Rasteriser::drawTexturedAlphaScanline(SoftwareRaster::pixels, texels, yA, xA >> 16, xC >> 16, colorA, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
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
                yOffset = yA - Rasteriser::centerY;
                texVertA += texScanStepA * yOffset;
                texVertB += texScanStepB * yOffset;
                texVertC += texScanStepC * yOffset;
                if (((yA == yC) || (xStepAC >= xStepAB)) && ((yA != yC) || (xStepBC <= xStepAB))) {
                    yB -= yC;
                    yC -= yA;
                    yA = Rasteriser::offsets[yA];
                    while (true) {
                        yC--;
                        if (yC < 0) {
                            while (true) {
                                yB--;
                                if (yB < 0) {
                                    return;
                                }
                                Rasteriser::drawTexturedAlphaScanline(SoftwareRaster::pixels, texels, yA, xA >> 16, xC >> 16, colorA, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
                                xC += xStepBC;
                                xA += xStepAB;
                                colorA += colorStepB;
                                yA += SoftwareRaster::width;
                                texVertA += texScanStepA;
                                texVertB += texScanStepB;
                                texVertC += texScanStepC;
                            }
                        }
                        Rasteriser::drawTexturedAlphaScanline(SoftwareRaster::pixels, texels, yA, xA >> 16, xB >> 16, colorA, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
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
                    yA = Rasteriser::offsets[yA];
                    while (true) {
                        yC--;
                        if (yC < 0) {
                            while (true) {
                                yB--;
                                if (yB < 0) {
                                    return;
                                }
                                Rasteriser::drawTexturedAlphaScanline(SoftwareRaster::pixels, texels, yA, xC >> 16, xA >> 16, colorA, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
                                xC += xStepBC;
                                xA += xStepAB;
                                colorA += colorStepB;
                                yA += SoftwareRaster::width;
                                texVertA += texScanStepA;
                                texVertB += texScanStepB;
                                texVertC += texScanStepC;
                            }
                        }
                        Rasteriser::drawTexturedAlphaScanline(SoftwareRaster::pixels, texels, yA, xB >> 16, xA >> 16, colorA, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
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
        if (yB < Rasteriser::height) {
            if (yC > Rasteriser::height) {
                yC = Rasteriser::height;
            }
            if (yA > Rasteriser::height) {
                yA = Rasteriser::height;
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
                yOffset = yB - Rasteriser::centerY;
                texVertA += texScanStepA * yOffset;
                texVertB += texScanStepB * yOffset;
                texVertC += texScanStepC * yOffset;
                if ((yB != yC && xStepAB < xStepBC) || (yB == yC && xStepAB > xStepAC)) {
                    yA -= yC;
                    yC -= yB;
                    yB = Rasteriser::offsets[yB];
                    while (true) {
                        yC--;
                        if (yC < 0) {
                            while (true) {
                                yA--;
                                if (yA < 0) {
                                    return;
                                }
                                Rasteriser::drawTexturedAlphaScanline(SoftwareRaster::pixels, texels, yB, xA >> 16, xC >> 16, colorB, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
                                xA += xStepAB;
                                xC += xStepAC;
                                colorB += colorStepB;
                                yB += SoftwareRaster::width;
                                texVertA += texScanStepA;
                                texVertB += texScanStepB;
                                texVertC += texScanStepC;
                            }
                        }
                        Rasteriser::drawTexturedAlphaScanline(SoftwareRaster::pixels, texels, yB, xA >> 16, xB >> 16, colorB, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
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
                    yB = Rasteriser::offsets[yB];
                    while (true) {
                        yC--;
                        if (yC < 0) {
                            while (true) {
                                yA--;
                                if (yA < 0) {
                                    return;
                                }
                                Rasteriser::drawTexturedAlphaScanline(SoftwareRaster::pixels, texels, yB, xC >> 16, xA >> 16, colorB, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
                                xA += xStepAB;
                                xC += xStepAC;
                                colorB += colorStepB;
                                yB += SoftwareRaster::width;
                                texVertA += texScanStepA;
                                texVertB += texScanStepB;
                                texVertC += texScanStepC;
                            }
                        }
                        Rasteriser::drawTexturedAlphaScanline(SoftwareRaster::pixels, texels, yB, xB >> 16, xA >> 16, colorB, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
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
                yOffset = yB - Rasteriser::centerY;
                texVertA += texScanStepA * yOffset;
                texVertB += texScanStepB * yOffset;
                texVertC += texScanStepC * yOffset;
                if (xStepAB < xStepBC) {
                    yC -= yA;
                    yA -= yB;
                    yB = Rasteriser::offsets[yB];
                    while (true) {
                        yA--;
                        if (yA < 0) {
                            while (true) {
                                yC--;
                                if (yC < 0) {
                                    return;
                                }
                                Rasteriser::drawTexturedAlphaScanline(SoftwareRaster::pixels, texels, yB, xA >> 16, xB >> 16, colorB, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
                                xA += xStepAC;
                                xB += xStepBC;
                                colorB += colorStepB;
                                yB += SoftwareRaster::width;
                                texVertA += texScanStepA;
                                texVertB += texScanStepB;
                                texVertC += texScanStepC;
                            }
                        }
                        Rasteriser::drawTexturedAlphaScanline(SoftwareRaster::pixels, texels, yB, xC >> 16, xB >> 16, colorB, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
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
                    yB = Rasteriser::offsets[yB];
                    while (true) {
                        yA--;
                        if (yA < 0) {
                            while (true) {
                                yC--;
                                if (yC < 0) {
                                    return;
                                }
                                Rasteriser::drawTexturedAlphaScanline(SoftwareRaster::pixels, texels, yB, xB >> 16, xA >> 16, colorB, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
                                xA += xStepAC;
                                xB += xStepBC;
                                colorB += colorStepB;
                                yB += SoftwareRaster::width;
                                texVertA += texScanStepA;
                                texVertB += texScanStepB;
                                texVertC += texScanStepC;
                            }
                        }
                        Rasteriser::drawTexturedAlphaScanline(SoftwareRaster::pixels, texels, yB, xB >> 16, xC >> 16, colorB, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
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
    } else if (yC < Rasteriser::height) {
        if (yA > Rasteriser::height) {
            yA = Rasteriser::height;
        }
        if (yB > Rasteriser::height) {
            yB = Rasteriser::height;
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
            yOffset = yC - Rasteriser::centerY;
            texVertA += texScanStepA * yOffset;
            texVertB += texScanStepB * yOffset;
            texVertC += texScanStepC * yOffset;
            if (xStepBC < xStepAC) {
                yB -= yA;
                yA -= yC;
                yC = Rasteriser::offsets[yC];
                while (true) {
                    yA--;
                    if (yA < 0) {
                        while (true) {
                            yB--;
                            if (yB < 0) {
                                return;
                            }
                            Rasteriser::drawTexturedAlphaScanline(SoftwareRaster::pixels, texels, yC, xB >> 16, xA >> 16, colorC, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
                            xB += xStepBC;
                            xA += xStepAB;
                            colorC += colorStepB;
                            yC += SoftwareRaster::width;
                            texVertA += texScanStepA;
                            texVertB += texScanStepB;
                            texVertC += texScanStepC;
                        }
                    }
                    Rasteriser::drawTexturedAlphaScanline(SoftwareRaster::pixels, texels, yC, xB >> 16, xC >> 16, colorC, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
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
                yC = Rasteriser::offsets[yC];
                while (true) {
                    yA--;
                    if (yA < 0) {
                        while (true) {
                            yB--;
                            if (yB < 0) {
                                return;
                            }
                            Rasteriser::drawTexturedAlphaScanline(SoftwareRaster::pixels, texels, yC, xA >> 16, xB >> 16, colorC, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
                            xB += xStepBC;
                            xA += xStepAB;
                            colorC += colorStepB;
                            yC += SoftwareRaster::width;
                            texVertA += texScanStepA;
                            texVertB += texScanStepB;
                            texVertC += texScanStepC;
                        }
                    }
                    Rasteriser::drawTexturedAlphaScanline(SoftwareRaster::pixels, texels, yC, xC >> 16, xB >> 16, colorC, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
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
            yOffset = yC - Rasteriser::centerY;
            texVertA += texScanStepA * yOffset;
            texVertB += texScanStepB * yOffset;
            texVertC += texScanStepC * yOffset;
            if (xStepBC < xStepAC) {
                yA -= yB;
                yB -= yC;
                yC = Rasteriser::offsets[yC];
                while (true) {
                    yB--;
                    if (yB < 0) {
                        while (true) {
                            yA--;
                            if (yA < 0) {
                                return;
                            }
                            Rasteriser::drawTexturedAlphaScanline(SoftwareRaster::pixels, texels, yC, xB >> 16, xC >> 16, colorC, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
                            xB += xStepAB;
                            xC += xStepAC;
                            colorC += colorStepB;
                            yC += SoftwareRaster::width;
                            texVertA += texScanStepA;
                            texVertB += texScanStepB;
                            texVertC += texScanStepC;
                        }
                    }
                    Rasteriser::drawTexturedAlphaScanline(SoftwareRaster::pixels, texels, yC, xA >> 16, xC >> 16, colorC, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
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
                yC = Rasteriser::offsets[yC];
                while (true) {
                    yB--;
                    if (yB < 0) {
                        while (true) {
                            yA--;
                            if (yA < 0) {
                                return;
                            }
                            Rasteriser::drawTexturedAlphaScanline(SoftwareRaster::pixels, texels, yC, xC >> 16, xB >> 16, colorC, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
                            xB += xStepAB;
                            xC += xStepAC;
                            colorC += colorStepB;
                            yC += SoftwareRaster::width;
                            texVertA += texScanStepA;
                            texVertB += texScanStepB;
                            texVertC += texScanStepC;
                        }
                    }
                    Rasteriser::drawTexturedAlphaScanline(SoftwareRaster::pixels, texels, yC, xC >> 16, xA >> 16, colorC, colorStepA, texVertA, texVertB, texVertC, texHorizA, texHorizB, texHorizC);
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

// client!hf.b ()I
jint Rasteriser::getOffsetRemainder() {
    return jvm::irem(Rasteriser::offsets[0], SoftwareRaster::width);
}

// client!hf.a (Lclient!m;)V
void Rasteriser::unpackTextures(jvm::Ref<TextureProvider> provider) {
    Rasteriser::textureProvider = provider;
}

// client!hf.c ()V
void Rasteriser::prepareOffsets() {
    Rasteriser::centerX = Rasteriser::width / 2;
    Rasteriser::centerY = Rasteriser::height / 2;
    Rasteriser::screenLowerX = -Rasteriser::centerX;
    Rasteriser::screenUpperX = Rasteriser::width - Rasteriser::centerX;
    Rasteriser::screenLowerY = -Rasteriser::centerY;
    Rasteriser::screenUpperY = Rasteriser::height - Rasteriser::centerY;
}

// client!hf.a ([I[IIIIIIIIIIIIII)V
void Rasteriser::drawTexturedAlphaScanline(jvm::JArray<jint> dst, jvm::JArray<jint> texels, jint offset, jint xA, jint xB, jint lightnessA, jint lightnessB, jint verticalA, jint verticalB, jint verticalC, jint horizontalA, jint horizontalB, jint horizontalC) {
    if (Rasteriser::testX) {
        if (xB > Rasteriser::width) {
            xB = Rasteriser::width;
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
    jint length = xB - xA;
    jint lightness = 0;
    jint uvStep = 0;
    jint uA = 0;
    jint vA = 0;
    jint uB = 0;
    jint vB = 0;
    jint c = 0;
    jint delta = 0;
    jint color = 0;
    jint uv = 0;
    if (!Rasteriser::lowDetail) {
        delta = xA - Rasteriser::centerX;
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
        if (Rasteriser::opaque) {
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
    delta = xA - Rasteriser::centerX;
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
    if (Rasteriser::opaque) {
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

// client!hf.b ([I[IIIIIIIIIIIIII)V
void Rasteriser::drawTexturedScanline(jvm::JArray<jint> dst, jvm::JArray<jint> texels, jint offset, jint xA, jint xB, jint lightnessA, jint lightnessB, jint verticalA, jint verticalB, jint verticalC, jint horizontalA, jint horizontalB, jint horizontalC) {
    if (Rasteriser::testX) {
        if (xB > Rasteriser::width) {
            xB = Rasteriser::width;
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
    jint length = xB - xA;
    jint lightness = 0;
    jint uvStep = 0;
    jint uA = 0;
    jint vA = 0;
    jint uB = 0;
    jint vB = 0;
    jint c = 0;
    jint delta = 0;
    jint color = 0;
    jint uv = 0;
    if (!Rasteriser::lowDetail) {
        delta = xA - Rasteriser::centerX;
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
        if (Rasteriser::opaque) {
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
    delta = xA - Rasteriser::centerX;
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
    if (Rasteriser::opaque) {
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

// client!hf.a (IIIIIII)V
void Rasteriser::fillTriangle(jint yA, jint yB, jint yC, jint xA, jint xB, jint xC, jint color) {
    jint mAB = 0;
    if (yB != yA) {
        mAB = jvm::idiv(((xB - xA) << 16), (yB - yA));
    }
    jint mBC = 0;
    if (yC != yB) {
        mBC = jvm::idiv(((xC - xB) << 16), (yC - yB));
    }
    jint mAC = 0;
    if (yC != yA) {
        mAC = jvm::idiv(((xA - xC) << 16), (yA - yC));
    }
    if (yA <= yB && yA <= yC) {
        if (yA < Rasteriser::height) {
            if (yB > Rasteriser::height) {
                yB = Rasteriser::height;
            }
            if (yC > Rasteriser::height) {
                yC = Rasteriser::height;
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
                    yA = Rasteriser::offsets[yA];
                    while (true) {
                        yB--;
                        if (yB < 0) {
                            while (true) {
                                yC--;
                                if (yC < 0) {
                                    return;
                                }
                                Rasteriser::drawScanline(SoftwareRaster::pixels, yA, color, xC >> 16, xB >> 16);
                                xC += mAC;
                                xB += mBC;
                                yA += SoftwareRaster::width;
                            }
                        }
                        Rasteriser::drawScanline(SoftwareRaster::pixels, yA, color, xC >> 16, xA >> 16);
                        xC += mAC;
                        xA += mAB;
                        yA += SoftwareRaster::width;
                    }
                } else {
                    yC -= yB;
                    yB -= yA;
                    yA = Rasteriser::offsets[yA];
                    while (true) {
                        yB--;
                        if (yB < 0) {
                            while (true) {
                                yC--;
                                if (yC < 0) {
                                    return;
                                }
                                Rasteriser::drawScanline(SoftwareRaster::pixels, yA, color, xB >> 16, xC >> 16);
                                xC += mAC;
                                xB += mBC;
                                yA += SoftwareRaster::width;
                            }
                        }
                        Rasteriser::drawScanline(SoftwareRaster::pixels, yA, color, xA >> 16, xC >> 16);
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
                    yA = Rasteriser::offsets[yA];
                    while (true) {
                        yC--;
                        if (yC < 0) {
                            while (true) {
                                yB--;
                                if (yB < 0) {
                                    return;
                                }
                                Rasteriser::drawScanline(SoftwareRaster::pixels, yA, color, xC >> 16, xA >> 16);
                                xC += mBC;
                                xA += mAB;
                                yA += SoftwareRaster::width;
                            }
                        }
                        Rasteriser::drawScanline(SoftwareRaster::pixels, yA, color, xB >> 16, xA >> 16);
                        xB += mAC;
                        xA += mAB;
                        yA += SoftwareRaster::width;
                    }
                } else {
                    yB -= yC;
                    yC -= yA;
                    yA = Rasteriser::offsets[yA];
                    while (true) {
                        yC--;
                        if (yC < 0) {
                            while (true) {
                                yB--;
                                if (yB < 0) {
                                    return;
                                }
                                Rasteriser::drawScanline(SoftwareRaster::pixels, yA, color, xA >> 16, xC >> 16);
                                xC += mBC;
                                xA += mAB;
                                yA += SoftwareRaster::width;
                            }
                        }
                        Rasteriser::drawScanline(SoftwareRaster::pixels, yA, color, xA >> 16, xB >> 16);
                        xB += mAC;
                        xA += mAB;
                        yA += SoftwareRaster::width;
                    }
                }
            }
        }
    } else if (yB <= yC) {
        if (yB < Rasteriser::height) {
            if (yC > Rasteriser::height) {
                yC = Rasteriser::height;
            }
            if (yA > Rasteriser::height) {
                yA = Rasteriser::height;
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
                    yB = Rasteriser::offsets[yB];
                    while (true) {
                        yC--;
                        if (yC < 0) {
                            while (true) {
                                yA--;
                                if (yA < 0) {
                                    return;
                                }
                                Rasteriser::drawScanline(SoftwareRaster::pixels, yB, color, xA >> 16, xC >> 16);
                                xA += mAB;
                                xC += mAC;
                                yB += SoftwareRaster::width;
                            }
                        }
                        Rasteriser::drawScanline(SoftwareRaster::pixels, yB, color, xA >> 16, xB >> 16);
                        xA += mAB;
                        xB += mBC;
                        yB += SoftwareRaster::width;
                    }
                } else {
                    yA -= yC;
                    yC -= yB;
                    yB = Rasteriser::offsets[yB];
                    while (true) {
                        yC--;
                        if (yC < 0) {
                            while (true) {
                                yA--;
                                if (yA < 0) {
                                    return;
                                }
                                Rasteriser::drawScanline(SoftwareRaster::pixels, yB, color, xC >> 16, xA >> 16);
                                xA += mAB;
                                xC += mAC;
                                yB += SoftwareRaster::width;
                            }
                        }
                        Rasteriser::drawScanline(SoftwareRaster::pixels, yB, color, xB >> 16, xA >> 16);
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
                    yB = Rasteriser::offsets[yB];
                    while (true) {
                        yA--;
                        if (yA < 0) {
                            while (true) {
                                yC--;
                                if (yC < 0) {
                                    return;
                                }
                                Rasteriser::drawScanline(SoftwareRaster::pixels, yB, color, xA >> 16, xB >> 16);
                                xA += mAC;
                                xB += mBC;
                                yB += SoftwareRaster::width;
                            }
                        }
                        Rasteriser::drawScanline(SoftwareRaster::pixels, yB, color, xC >> 16, xB >> 16);
                        xC += mAB;
                        xB += mBC;
                        yB += SoftwareRaster::width;
                    }
                } else {
                    yC -= yA;
                    yA -= yB;
                    yB = Rasteriser::offsets[yB];
                    while (true) {
                        yA--;
                        if (yA < 0) {
                            while (true) {
                                yC--;
                                if (yC < 0) {
                                    return;
                                }
                                Rasteriser::drawScanline(SoftwareRaster::pixels, yB, color, xB >> 16, xA >> 16);
                                xA += mAC;
                                xB += mBC;
                                yB += SoftwareRaster::width;
                            }
                        }
                        Rasteriser::drawScanline(SoftwareRaster::pixels, yB, color, xB >> 16, xC >> 16);
                        xC += mAB;
                        xB += mBC;
                        yB += SoftwareRaster::width;
                    }
                }
            }
        }
    } else if (yC < Rasteriser::height) {
        if (yA > Rasteriser::height) {
            yA = Rasteriser::height;
        }
        if (yB > Rasteriser::height) {
            yB = Rasteriser::height;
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
                yC = Rasteriser::offsets[yC];
                while (true) {
                    yA--;
                    if (yA < 0) {
                        while (true) {
                            yB--;
                            if (yB < 0) {
                                return;
                            }
                            Rasteriser::drawScanline(SoftwareRaster::pixels, yC, color, xB >> 16, xA >> 16);
                            xB += mBC;
                            xA += mAB;
                            yC += SoftwareRaster::width;
                        }
                    }
                    Rasteriser::drawScanline(SoftwareRaster::pixels, yC, color, xB >> 16, xC >> 16);
                    xB += mBC;
                    xC += mAC;
                    yC += SoftwareRaster::width;
                }
            } else {
                yB -= yA;
                yA -= yC;
                yC = Rasteriser::offsets[yC];
                while (true) {
                    yA--;
                    if (yA < 0) {
                        while (true) {
                            yB--;
                            if (yB < 0) {
                                return;
                            }
                            Rasteriser::drawScanline(SoftwareRaster::pixels, yC, color, xA >> 16, xB >> 16);
                            xB += mBC;
                            xA += mAB;
                            yC += SoftwareRaster::width;
                        }
                    }
                    Rasteriser::drawScanline(SoftwareRaster::pixels, yC, color, xC >> 16, xB >> 16);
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
                yC = Rasteriser::offsets[yC];
                while (true) {
                    yB--;
                    if (yB < 0) {
                        while (true) {
                            yA--;
                            if (yA < 0) {
                                return;
                            }
                            Rasteriser::drawScanline(SoftwareRaster::pixels, yC, color, xB >> 16, xC >> 16);
                            xB += mAB;
                            xC += mAC;
                            yC += SoftwareRaster::width;
                        }
                    }
                    Rasteriser::drawScanline(SoftwareRaster::pixels, yC, color, xA >> 16, xC >> 16);
                    xA += mBC;
                    xC += mAC;
                    yC += SoftwareRaster::width;
                }
            } else {
                yA -= yB;
                yB -= yC;
                yC = Rasteriser::offsets[yC];
                while (true) {
                    yB--;
                    if (yB < 0) {
                        while (true) {
                            yA--;
                            if (yA < 0) {
                                return;
                            }
                            Rasteriser::drawScanline(SoftwareRaster::pixels, yC, color, xC >> 16, xB >> 16);
                            xB += mAB;
                            xC += mAC;
                            yC += SoftwareRaster::width;
                        }
                    }
                    Rasteriser::drawScanline(SoftwareRaster::pixels, yC, color, xC >> 16, xA >> 16);
                    xA += mBC;
                    xC += mAC;
                    yC += SoftwareRaster::width;
                }
            }
        }
    }
}

// client!hf.b (II)V
void Rasteriser::setBounds(jint right, jint bottom) {
    jint offset = Rasteriser::offsets[0];
    jint top = jvm::idiv(offset, SoftwareRaster::width);
    jint left = offset - top * SoftwareRaster::width;
    Rasteriser::centerX = right - left;
    Rasteriser::centerY = bottom - top;
    Rasteriser::screenLowerX = -Rasteriser::centerX;
    Rasteriser::screenUpperX = Rasteriser::width - Rasteriser::centerX;
    Rasteriser::screenLowerY = -Rasteriser::centerY;
    Rasteriser::screenUpperY = Rasteriser::height - Rasteriser::centerY;
}

// client!hf.a ([IIIIIIII)V
void Rasteriser::drawGouraudScanline(jvm::JArray<jint> pixels, jint offset, jint xA, jint xB, jint colorA, jint colorStep) {
    if (Rasteriser::testX) {
        if (xB > Rasteriser::width) {
            xB = Rasteriser::width;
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
    jint alpha = 0;
    jint invAlpha = 0;
    jint srcColor = 0;
    jint length = 0;
    jint color = 0;
    if (!Rasteriser::jagged) {
        length = xB - xA;
        if (Rasteriser::alpha == 0) {
            do {
                pixels[offset++] = Rasteriser::palette[colorA >> 8];
                colorA += colorStep;
                length--;
            } while (length > 0);
        } else {
            alpha = Rasteriser::alpha;
            invAlpha = 256 - Rasteriser::alpha;
            do {
                color = Rasteriser::palette[colorA >> 8];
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
                    color = Rasteriser::palette[colorA >> 8];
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
                color = Rasteriser::palette[colorA >> 8];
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
                    color = Rasteriser::palette[colorA >> 8];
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
            color = Rasteriser::palette[colorA >> 8];
            color = ((((color & 0xFF00FF) * invAlpha) >> 8) & 0xFF00FF) + ((((color & 0xFF00) * invAlpha) >> 8) & 0xFF00);
            do {
                srcColor = pixels[offset];
                pixels[offset++] = color + ((((srcColor & 0xFF00FF) * alpha) >> 8) & 0xFF00FF) + ((((srcColor & 0xFF00) * alpha) >> 8) & 0xFF00);
                length--;
            } while (length > 0);
        }
    }
}

// client!hf.a ([BIIIIIII)V
void Rasteriser::fillSpriteTriangle(jvm::JArray<jbyte> dst, jint yA, jint yB, jint yC, jint xA, jint xB, jint xC, jint stride) {
    jint xStepAB = 0;
    if (yB != yA) {
        xStepAB = jvm::idiv(((xB - xA) << 16), (yB - yA));
    }
    jint xStepBC = 0;
    if (yC != yB) {
        xStepBC = jvm::idiv(((xC - xB) << 16), (yC - yB));
    }
    jint xStepAC = 0;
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
                            Rasteriser::drawSpriteScanline(dst, yA, xB >> 16, xC >> 16);
                            xC += xStepAC;
                            xB += xStepBC;
                            yA += stride;
                        }
                    }
                    Rasteriser::drawSpriteScanline(dst, yA, xA >> 16, xC >> 16);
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
                            Rasteriser::drawSpriteScanline(dst, yA, xC >> 16, xB >> 16);
                            xC += xStepAC;
                            xB += xStepBC;
                            yA += stride;
                        }
                    }
                    Rasteriser::drawSpriteScanline(dst, yA, xC >> 16, xA >> 16);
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
                            Rasteriser::drawSpriteScanline(dst, yA, xA >> 16, xC >> 16);
                            xC += xStepBC;
                            xA += xStepAB;
                            yA += stride;
                        }
                    }
                    Rasteriser::drawSpriteScanline(dst, yA, xA >> 16, xB >> 16);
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
                            Rasteriser::drawSpriteScanline(dst, yA, xC >> 16, xA >> 16);
                            xC += xStepBC;
                            xA += xStepAB;
                            yA += stride;
                        }
                    }
                    Rasteriser::drawSpriteScanline(dst, yA, xB >> 16, xA >> 16);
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
                            Rasteriser::drawSpriteScanline(dst, yB, xA >> 16, xC >> 16);
                            xA += xStepAB;
                            xC += xStepAC;
                            yB += stride;
                        }
                    }
                    Rasteriser::drawSpriteScanline(dst, yB, xA >> 16, xB >> 16);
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
                            Rasteriser::drawSpriteScanline(dst, yB, xC >> 16, xA >> 16);
                            xA += xStepAB;
                            xC += xStepAC;
                            yB += stride;
                        }
                    }
                    Rasteriser::drawSpriteScanline(dst, yB, xB >> 16, xA >> 16);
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
                            Rasteriser::drawSpriteScanline(dst, yB, xA >> 16, xB >> 16);
                            xA += xStepAC;
                            xB += xStepBC;
                            yB += stride;
                        }
                    }
                    Rasteriser::drawSpriteScanline(dst, yB, xC >> 16, xB >> 16);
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
                            Rasteriser::drawSpriteScanline(dst, yB, xB >> 16, xA >> 16);
                            xA += xStepAC;
                            xB += xStepBC;
                            yB += stride;
                        }
                    }
                    Rasteriser::drawSpriteScanline(dst, yB, xB >> 16, xC >> 16);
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
                        Rasteriser::drawSpriteScanline(dst, yC, xB >> 16, xA >> 16);
                        xB += xStepBC;
                        xA += xStepAB;
                        yC += stride;
                    }
                }
                Rasteriser::drawSpriteScanline(dst, yC, xB >> 16, xC >> 16);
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
                        Rasteriser::drawSpriteScanline(dst, yC, xA >> 16, xB >> 16);
                        xB += xStepBC;
                        xA += xStepAB;
                        yC += stride;
                    }
                }
                Rasteriser::drawSpriteScanline(dst, yC, xC >> 16, xB >> 16);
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
                        Rasteriser::drawSpriteScanline(dst, yC, xB >> 16, xC >> 16);
                        xB += xStepAB;
                        xC += xStepAC;
                        yC += stride;
                    }
                }
                Rasteriser::drawSpriteScanline(dst, yC, xA >> 16, xC >> 16);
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
                        Rasteriser::drawSpriteScanline(dst, yC, xC >> 16, xB >> 16);
                        xB += xStepAB;
                        xC += xStepAC;
                        yC += stride;
                    }
                }
                Rasteriser::drawSpriteScanline(dst, yC, xC >> 16, xA >> 16);
                xA += xStepBC;
                xC += xStepAC;
                yC += stride;
            }
        }
    }
}

// client!hf.a (III)V
void Rasteriser::testPoints(jint a, jint b, jint c) {
    Rasteriser::testX = (a < 0) || (a > Rasteriser::width) || (b < 0) || (b > Rasteriser::width) || (c < 0) || (c > Rasteriser::width);
}

// client!hf.a ([IIIIII)V
void Rasteriser::drawScanline(jvm::JArray<jint> pixels, jint offset, jint color, jint xA, jint xB) {
    if (Rasteriser::testX) {
        if (xB > Rasteriser::width) {
            xB = Rasteriser::width;
        }
        if (xA < 0) {
            xA = 0;
        }
    }
    if (xA >= xB) {
        return;
    }
    offset += xA;
    jint length = (xB - xA) >> 2;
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
                    [&]() -> jint { jint seq1 = offset++; return pixels[seq1] = pixels[offset]; }();
                }
            }
            pixels[offset++] = color;
            pixels[offset++] = color;
            pixels[offset++] = color;
            pixels[offset++] = color;
        }
    } else {
        jint alpha = Rasteriser::alpha;
        jint invAlpha = 256 - Rasteriser::alpha;
        jint sample = ((((color & 0xFF00FF) * invAlpha) >> 8) & 0xFF00FF) + ((((color & 0xFF00) * invAlpha) >> 8) & 0xFF00);
        while (true) {
            length--;
            jint srcColor = 0;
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

// client!hf.c (II)V
void Rasteriser::calculateBrightness() {
    jint offset = 0;
    for (jint y = 0; y < 512; y++) {
        jdouble hue = (jdouble)(y >> 3) / 64.0 + 0.0078125;
        jdouble saturation = (jdouble)(y & 0x7) / 8.0 + 0.0625;
        for (jint x = 0; x < 128; x++) {
            jdouble lightness = (jdouble)x / 128.0;
            jdouble r = lightness;
            jdouble g = lightness;
            jdouble b = lightness;
            if (saturation != 0.0) {
                jdouble q = 0;
                if (lightness < 0.5) {
                    q = lightness * (saturation + 1.0);
                } else {
                    q = lightness + saturation - lightness * saturation;
                }
                jdouble p = lightness * 2.0 - q;
                jdouble t = hue + 0.3333333333333333;
                if (t > 1.0) {
                    t--;
                }
                jdouble d11 = hue - 0.3333333333333333;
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
            r = std::pow(r, (jdouble)Rasteriser::brightness);
            g = std::pow(g, (jdouble)Rasteriser::brightness);
            b = std::pow(b, (jdouble)Rasteriser::brightness);
            jint intR = jvm::d2i((r * 256.0));
            jint intG = jvm::d2i((g * 256.0));
            jint intB = jvm::d2i((b * 256.0));
            jint rgb = (intR << 16) + (intG << 8) + intB;
            if (rgb == 0) {
                rgb = 1;
            }
            Rasteriser::palette[offset++] = rgb;
        }
    }
}

// client!hf.a (IIII)V
void Rasteriser::prepareOffsets(jint left, jint top, jint right, jint bottom) {
    Rasteriser::width = right - left;
    Rasteriser::height = bottom - top;
    Rasteriser::prepareOffsets();
    if (Rasteriser::offsets.length() < Rasteriser::height) {
        Rasteriser::offsets = jvm::JArray<jint>(IntUtils::clp2(Rasteriser::height));
    }
    jint x = top * SoftwareRaster::width + left;
    for (jint y = 0; y < Rasteriser::height; y++) {
        Rasteriser::offsets[y] = x;
        x += SoftwareRaster::width;
    }
}

// client!hf.b (F)V
void Rasteriser::randBrightness(jfloat start) {
    Rasteriser::brightness = start;
    Rasteriser::brightness = (jfloat)((jdouble)Rasteriser::brightness + jvm::mathRandom() * 0.03 - 0.015);
}

// client!hf.d ()I
jint Rasteriser::getOffset() {
    return jvm::idiv(Rasteriser::offsets[0], SoftwareRaster::width);
}

// client!hf.a (IIIIIIIII)V
void Rasteriser::fillGouraudTriangle(jint yA, jint yB, jint yC, jint xA, jint xB, jint xC, jint colorA, jint colorB, jint colorC) {
    jint dxAB = xB - xA;
    jint dyAB = yB - yA;
    jint dxAC = xC - xA;
    jint dyAC = yC - yA;
    jint colorStepAB = colorB - colorA;
    jint colorStepAC = colorC - colorA;
    jint xStepBC = 0;
    if (yC == yB) {
        xStepBC = 0;
    } else {
        xStepBC = jvm::idiv(((xC - xB) << 16), (yC - yB));
    }
    jint xStepAB = 0;
    if (yB == yA) {
        xStepAB = 0;
    } else {
        xStepAB = jvm::idiv((dxAB << 16), dyAB);
    }
    jint xStepAC = 0;
    if (yC == yA) {
        xStepAC = 0;
    } else {
        xStepAC = jvm::idiv((dxAC << 16), dyAC);
    }
    jint length = dxAB * dyAC - dxAC * dyAB;
    if (length == 0) {
        return;
    }
    jint colorStepA = jvm::idiv(((colorStepAB * dyAC - colorStepAC * dyAB) << 8), length);
    jint colorStepB = jvm::idiv(((colorStepAC * dxAB - colorStepAB * dxAC) << 8), length);
    if (yA <= yB && yA <= yC) {
        if (yA < Rasteriser::height) {
            if (yB > Rasteriser::height) {
                yB = Rasteriser::height;
            }
            if (yC > Rasteriser::height) {
                yC = Rasteriser::height;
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
                    yA = Rasteriser::offsets[yA];
                    while (true) {
                        yB--;
                        if (yB < 0) {
                            while (true) {
                                yC--;
                                if (yC < 0) {
                                    return;
                                }
                                Rasteriser::drawGouraudScanline(SoftwareRaster::pixels, yA, xB >> 16, xC >> 16, colorA, colorStepA);
                                xC += xStepAC;
                                xB += xStepBC;
                                colorA += colorStepB;
                                yA += SoftwareRaster::width;
                            }
                        }
                        Rasteriser::drawGouraudScanline(SoftwareRaster::pixels, yA, xA >> 16, xC >> 16, colorA, colorStepA);
                        xC += xStepAC;
                        xA += xStepAB;
                        colorA += colorStepB;
                        yA += SoftwareRaster::width;
                    }
                } else {
                    yC -= yB;
                    yB -= yA;
                    yA = Rasteriser::offsets[yA];
                    while (true) {
                        yB--;
                        if (yB < 0) {
                            while (true) {
                                yC--;
                                if (yC < 0) {
                                    return;
                                }
                                Rasteriser::drawGouraudScanline(SoftwareRaster::pixels, yA, xC >> 16, xB >> 16, colorA, colorStepA);
                                xC += xStepAC;
                                xB += xStepBC;
                                colorA += colorStepB;
                                yA += SoftwareRaster::width;
                            }
                        }
                        Rasteriser::drawGouraudScanline(SoftwareRaster::pixels, yA, xC >> 16, xA >> 16, colorA, colorStepA);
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
                    yA = Rasteriser::offsets[yA];
                    while (true) {
                        yC--;
                        if (yC < 0) {
                            while (true) {
                                yB--;
                                if (yB < 0) {
                                    return;
                                }
                                Rasteriser::drawGouraudScanline(SoftwareRaster::pixels, yA, xC >> 16, xA >> 16, colorA, colorStepA);
                                xC += xStepBC;
                                xA += xStepAB;
                                colorA += colorStepB;
                                yA += SoftwareRaster::width;
                            }
                        }
                        Rasteriser::drawGouraudScanline(SoftwareRaster::pixels, yA, xB >> 16, xA >> 16, colorA, colorStepA);
                        xB += xStepAC;
                        xA += xStepAB;
                        colorA += colorStepB;
                        yA += SoftwareRaster::width;
                    }
                } else {
                    yB -= yC;
                    yC -= yA;
                    yA = Rasteriser::offsets[yA];
                    while (true) {
                        yC--;
                        if (yC < 0) {
                            while (true) {
                                yB--;
                                if (yB < 0) {
                                    return;
                                }
                                Rasteriser::drawGouraudScanline(SoftwareRaster::pixels, yA, xA >> 16, xC >> 16, colorA, colorStepA);
                                xC += xStepBC;
                                xA += xStepAB;
                                colorA += colorStepB;
                                yA += SoftwareRaster::width;
                            }
                        }
                        Rasteriser::drawGouraudScanline(SoftwareRaster::pixels, yA, xA >> 16, xB >> 16, colorA, colorStepA);
                        xB += xStepAC;
                        xA += xStepAB;
                        colorA += colorStepB;
                        yA += SoftwareRaster::width;
                    }
                }
            }
        }
    } else if (yB <= yC) {
        if (yB < Rasteriser::height) {
            if (yC > Rasteriser::height) {
                yC = Rasteriser::height;
            }
            if (yA > Rasteriser::height) {
                yA = Rasteriser::height;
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
                    yB = Rasteriser::offsets[yB];
                    while (true) {
                        yC--;
                        if (yC < 0) {
                            while (true) {
                                yA--;
                                if (yA < 0) {
                                    return;
                                }
                                Rasteriser::drawGouraudScanline(SoftwareRaster::pixels, yB, xC >> 16, xA >> 16, colorB, colorStepA);
                                xA += xStepAB;
                                xC += xStepAC;
                                colorB += colorStepB;
                                yB += SoftwareRaster::width;
                            }
                        }
                        Rasteriser::drawGouraudScanline(SoftwareRaster::pixels, yB, xB >> 16, xA >> 16, colorB, colorStepA);
                        xA += xStepAB;
                        xB += xStepBC;
                        colorB += colorStepB;
                        yB += SoftwareRaster::width;
                    }
                } else {
                    yA -= yC;
                    yC -= yB;
                    yB = Rasteriser::offsets[yB];
                    while (true) {
                        yC--;
                        if (yC < 0) {
                            while (true) {
                                yA--;
                                if (yA < 0) {
                                    return;
                                }
                                Rasteriser::drawGouraudScanline(SoftwareRaster::pixels, yB, xA >> 16, xC >> 16, colorB, colorStepA);
                                xA += xStepAB;
                                xC += xStepAC;
                                colorB += colorStepB;
                                yB += SoftwareRaster::width;
                            }
                        }
                        Rasteriser::drawGouraudScanline(SoftwareRaster::pixels, yB, xA >> 16, xB >> 16, colorB, colorStepA);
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
                    yB = Rasteriser::offsets[yB];
                    while (true) {
                        yA--;
                        if (yA < 0) {
                            while (true) {
                                yC--;
                                if (yC < 0) {
                                    return;
                                }
                                Rasteriser::drawGouraudScanline(SoftwareRaster::pixels, yB, xA >> 16, xB >> 16, colorB, colorStepA);
                                xA += xStepAC;
                                xB += xStepBC;
                                colorB += colorStepB;
                                yB += SoftwareRaster::width;
                            }
                        }
                        Rasteriser::drawGouraudScanline(SoftwareRaster::pixels, yB, xC >> 16, xB >> 16, colorB, colorStepA);
                        xC += xStepAB;
                        xB += xStepBC;
                        colorB += colorStepB;
                        yB += SoftwareRaster::width;
                    }
                } else {
                    yC -= yA;
                    yA -= yB;
                    yB = Rasteriser::offsets[yB];
                    while (true) {
                        yA--;
                        if (yA < 0) {
                            while (true) {
                                yC--;
                                if (yC < 0) {
                                    return;
                                }
                                Rasteriser::drawGouraudScanline(SoftwareRaster::pixels, yB, xB >> 16, xA >> 16, colorB, colorStepA);
                                xA += xStepAC;
                                xB += xStepBC;
                                colorB += colorStepB;
                                yB += SoftwareRaster::width;
                            }
                        }
                        Rasteriser::drawGouraudScanline(SoftwareRaster::pixels, yB, xB >> 16, xC >> 16, colorB, colorStepA);
                        xC += xStepAB;
                        xB += xStepBC;
                        colorB += colorStepB;
                        yB += SoftwareRaster::width;
                    }
                }
            }
        }
    } else if (yC < Rasteriser::height) {
        if (yA > Rasteriser::height) {
            yA = Rasteriser::height;
        }
        if (yB > Rasteriser::height) {
            yB = Rasteriser::height;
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
                yC = Rasteriser::offsets[yC];
                while (true) {
                    yA--;
                    if (yA < 0) {
                        while (true) {
                            yB--;
                            if (yB < 0) {
                                return;
                            }
                            Rasteriser::drawGouraudScanline(SoftwareRaster::pixels, yC, xB >> 16, xA >> 16, colorC, colorStepA);
                            xB += xStepBC;
                            xA += xStepAB;
                            colorC += colorStepB;
                            yC += SoftwareRaster::width;
                        }
                    }
                    Rasteriser::drawGouraudScanline(SoftwareRaster::pixels, yC, xB >> 16, xC >> 16, colorC, colorStepA);
                    xB += xStepBC;
                    xC += xStepAC;
                    colorC += colorStepB;
                    yC += SoftwareRaster::width;
                }
            } else {
                yB -= yA;
                yA -= yC;
                yC = Rasteriser::offsets[yC];
                while (true) {
                    yA--;
                    if (yA < 0) {
                        while (true) {
                            yB--;
                            if (yB < 0) {
                                return;
                            }
                            Rasteriser::drawGouraudScanline(SoftwareRaster::pixels, yC, xA >> 16, xB >> 16, colorC, colorStepA);
                            xB += xStepBC;
                            xA += xStepAB;
                            colorC += colorStepB;
                            yC += SoftwareRaster::width;
                        }
                    }
                    Rasteriser::drawGouraudScanline(SoftwareRaster::pixels, yC, xC >> 16, xB >> 16, colorC, colorStepA);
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
                yC = Rasteriser::offsets[yC];
                while (true) {
                    yB--;
                    if (yB < 0) {
                        while (true) {
                            yA--;
                            if (yA < 0) {
                                return;
                            }
                            Rasteriser::drawGouraudScanline(SoftwareRaster::pixels, yC, xB >> 16, xC >> 16, colorC, colorStepA);
                            xB += xStepAB;
                            xC += xStepAC;
                            colorC += colorStepB;
                            yC += SoftwareRaster::width;
                        }
                    }
                    Rasteriser::drawGouraudScanline(SoftwareRaster::pixels, yC, xA >> 16, xC >> 16, colorC, colorStepA);
                    xA += xStepBC;
                    xC += xStepAC;
                    colorC += colorStepB;
                    yC += SoftwareRaster::width;
                }
            } else {
                yA -= yB;
                yB -= yC;
                yC = Rasteriser::offsets[yC];
                while (true) {
                    yB--;
                    if (yB < 0) {
                        while (true) {
                            yA--;
                            if (yA < 0) {
                                return;
                            }
                            Rasteriser::drawGouraudScanline(SoftwareRaster::pixels, yC, xC >> 16, xB >> 16, colorC, colorStepA);
                            xB += xStepAB;
                            xC += xStepAC;
                            colorC += colorStepB;
                            yC += SoftwareRaster::width;
                        }
                    }
                    Rasteriser::drawGouraudScanline(SoftwareRaster::pixels, yC, xC >> 16, xA >> 16, colorC, colorStepA);
                    xA += xStepBC;
                    xC += xStepAC;
                    colorC += colorStepB;
                    yC += SoftwareRaster::width;
                }
            }
        }
    }
}

// client!hf.a ([BIIII)V
void Rasteriser::drawSpriteScanline(jvm::JArray<jbyte> dst, jint off, jint yB, jint yC) {
    if (yB >= yC) {
        return;
    }
    off += yB;
    jint count = (yC - yB) >> 2;
    while (true) {
        count--;
        if (count < 0) {
            count = (yC - yB) & 0x3;
            while (true) {
                count--;
                if (count < 0) {
                    return;
                }
                dst[off++] = (jbyte)1;
            }
        }
        dst[off++] = (jbyte)1;
        dst[off++] = (jbyte)1;
        dst[off++] = (jbyte)1;
        dst[off++] = (jbyte)1;
    }
}

// static initializers, in Java's textual order
void Rasteriser::clinit() {
    palette = jvm::JArray<jint>(65536);
    offsets = jvm::JArray<jint>(1024);
}


} // namespace rt4
