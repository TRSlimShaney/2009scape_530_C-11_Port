#include "graphics/ops/TextureOpMandelbrot.h"

#include "core/Buffer.h"
#include "graphics/ColorImageCache.h"
#include "graphics/ops/TextureOp.h"
#include "graphics/Texture.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

TextureOpMandelbrot::TextureOpMandelbrot() : TextureOp(0, true) {
}

void TextureOpMandelbrot::decode(int opcode, Ref<Buffer> buffer) {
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

Array<int> TextureOpMandelbrot::getMonochromeOutput(int row) {
    Array<int> output = monochromeImageCache->get(row);
    if (monochromeImageCache->invalid) {
        for (int i = 0; i < Texture::width; i++) {
            int cy = offsetY + divide(Texture::heightFractions[row] << 12, zoom);
            int cx = offsetX + divide(Texture::widthFractions[i] << 12, zoom);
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
            output[i] = iteration >= maxIterations - 1 ? 0 : divide(iteration << 12, maxIterations);
        }
    }
    return output;
}

} // namespace rt4
