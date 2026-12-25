#include "rt4/TextureOpMandelbrot.h"

#include "rt4/Buffer.h"
#include "rt4/ColorImageCache.h"
#include "rt4/Texture.h"
#include "rt4/TextureOp.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

TextureOpMandelbrot::TextureOpMandelbrot() : TextureOp(0, true) {
}

TextureOpMandelbrot::~TextureOpMandelbrot() {
}

void TextureOpMandelbrot::decode(int opcode, jvm::Ref<Buffer> buffer) {
    if (opcode == 0) {
        zoom = buffer->g2();
    } else if (opcode == 1) {
        maxIterations = buffer->g2();
    } else if (opcode == 2) {
        offsetX = buffer->g2();
    } else if (opcode == 3) {
        offsetY = buffer->g2();
    }
}

jvm::JArray<int> TextureOpMandelbrot::getMonochromeOutput(int row) {
    jvm::JArray<int> output = monochromeImageCache->get(row);
    if (monochromeImageCache->invalid) {
        for (int i = 0; i < Texture::width; i++) {
            int cy = offsetY + jvm::idiv((Texture::heightFractions[row] << 12), zoom);
            int cx = offsetX + jvm::idiv((Texture::widthFractions[i] << 12), zoom);
            int zx = cx;
            int zy = cy;
            int iteration = 0;
            int zxSq = (cx * cx) >> 12;
            int zySq = (cy * cy) >> 12;
            while (zxSq + zySq < 16384 && maxIterations > iteration) {
                zy = ((zx * zy) >> 12) * 2 + cy;
                iteration++;
                zx = zxSq + cx - zySq;
                zySq = (zy * zy) >> 12;
                zxSq = (zx * zx) >> 12;
            }
            output[i] = iteration >= maxIterations - 1 ? 0 : jvm::idiv((iteration << 12), maxIterations);
        }
    }
    return output;
}

} // namespace rt4
