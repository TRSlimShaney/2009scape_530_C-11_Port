// rt4/BufferedImageFrameBuffer.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/BufferedImageFrameBuffer.h"

#include "rt4/FrameBuffer.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- BufferedImageFrameBuffer ----------------------------------------------

BufferedImageFrameBuffer::BufferedImageFrameBuffer() {
}

BufferedImageFrameBuffer::~BufferedImageFrameBuffer() {
}

// client!ti.a (IILjava/awt/Graphics;I)V
void BufferedImageFrameBuffer::draw(jvm::Ref<jext::java_awt_Graphics> graphics) {
    RT4_NOT_PORTED("BufferedImageFrameBuffer.draw(Graphics)");
    /* Java:
    {
        graphics.drawImage(this.image, 0, 0, this.component);
    }
    */
}

// client!ti.a (IZILjava/awt/Component;)V
void BufferedImageFrameBuffer::init(jint height, jint width, jvm::Ref<jext::java_awt_Component> component) {
    RT4_NOT_PORTED("BufferedImageFrameBuffer.init(int, int, Component)");
    /* Java:
    {
        this.pixels = new int[width * height + 1];
        this.height = height;
        this.width = width;
        DataBufferInt buffer = new DataBufferInt(this.pixels, this.pixels.length);
        DirectColorModel model = new DirectColorModel(32, 16711680, 65280, 255);
        WritableRaster raster = Raster.createWritableRaster(model.createCompatibleSampleModel(this.width, this.height), buffer, null);
        this.image = new BufferedImage(model, raster, false, new Hashtable());
        this.component = component;
        this.makeTarget();
    }
    */
}

// client!ti.a (IIIILjava/awt/Graphics;I)V
void BufferedImageFrameBuffer::drawAt(jint width, jint x, jint height, jvm::Ref<jext::java_awt_Graphics> graphics, jint y) {
    RT4_NOT_PORTED("BufferedImageFrameBuffer.drawAt(int, int, int, Graphics, int)");
    /* Java:
    {
        Shape clip = graphics.getClip();
        graphics.clipRect(x, y, width, height);
        graphics.drawImage(this.image, 0, 0, this.component);
        graphics.setClip(clip);
    }
    */
}


} // namespace rt4
