// The texture operation that draws lines, curves, rectangles and ellipses.
#include <algorithm>
#include <memory>
#include <utility>
#include <vector>

#include "core/Arithmetic.h"
#include "core/Errors.h"
#include "core/Buffer.h"
#include "core/IntUtils.h"
#include "graphics/ops/TextureOp.h"

namespace rt4 {

namespace {

// What the shapes are drawn on. Anything outside is left out.
class Canvas {
public:
    Canvas(int width, int height, std::vector<int*> rows) : right(width - 1), bottom(height - 1), rows_(std::move(rows)) {}

    const int right, bottom;  // the last column and row

    int clampX(int x) const { return ints::clamp(x, 0, right); }
    int clampY(int y) const { return ints::clamp(y, 0, bottom); }

    void setPixel(int x, int y, int color) {
        if (x >= 0 && x <= right && y >= 0 && y <= bottom) rows_[y][x] = color;
    }
    // Up to, but not with, x1; so nothing is ever drawn in the last column.
    void drawSpan(int y, int x0, int x1, int color) {
        x0 = clampX(x0);
        x1 = clampX(x1);
        if (y >= 0 && y <= bottom && x0 < x1) std::fill(rows_[y] + x0, rows_[y] + x1, color);
    }
    // A span with an outline to the left and right
    void drawSpan(int y, int x0, int inner0, int inner1, int x1, int fill, int outline) {
        drawSpan(y, x0, inner0, outline);
        drawSpan(y, inner0, inner1, fill);
        drawSpan(y, inner1, x1, outline);
    }

    void drawLine(int x0, int y0, int x1, int y1, int color);

private:
    void plotLine(int x0, int y0, int x1, int y1, int color);

    std::vector<int*> rows_;
};

void Canvas::drawLine(int x0, int y0, int x1, int y1, int color) {
    if (x0 == x1) {
        for (int y = clampY(std::min(y0, y1)), end = clampY(std::max(y0, y1)); y < end; y++) setPixel(x0, y, color);
        return;
    }
    if (y0 == y1) {
        drawSpan(y0, std::min(x0, x1), std::max(x0, x1), color);
        return;
    }
    // Only what is on the canvas
    const int slope = divide((y1 - y0) << 12, x1 - x0);
    const int start = y0 - ((slope * x0) >> 12);  // y where x is 0
    const auto clip = [&](int& x, int& y) {
        if (x < 0 || x > right) {
            x = clampX(x);
            y = ((x * slope) >> 12) + start;
        }
        if (y < 0 || y > bottom) {
            y = clampY(y);
            x = divide((y - start) << 12, slope);
        }
    };
    clip(x0, y0);
    clip(x1, y1);
    plotLine(x0, y0, x1, y1, color);
}

void Canvas::plotLine(int x0, int y0, int x1, int y1, int color) {
    if (x0 == x1 || y0 == y1) {
        if (x0 != x1) drawSpan(y0, std::min(x0, x1), std::max(x0, x1), color);
        for (int y = std::min(y0, y1); y < std::max(y0, y1); y++) setPixel(x0, y, color);
        return;
    }
    const bool steep = std::abs(y1 - y0) > std::abs(x1 - x0);
    if (steep) {
        std::swap(x0, y0);
        std::swap(x1, y1);
    }
    if (x1 < x0) {
        std::swap(x0, x1);
        std::swap(y0, y1);
    }
    const int distance = x1 - x0, rise = std::abs(y1 - y0);
    int error = -(distance >> 1);
    int y = y0;
    for (int x = x0; x <= x1; x++) {
        if (steep) setPixel(y, x, color);
        else setPixel(x, y, color);
        error += rise;
        if (error > 0) {
            y += y1 <= y0 ? -1 : 1;
            error -= distance;
        }
    }
}

// ---- shapes ----------------------------------------------------------------------------------

// Positions and lengths are from 0 to 4096 of the texture's size.
class Shape {
public:
    virtual ~Shape() = default;
    virtual void draw(Canvas& canvas) const = 0;

protected:
    static int onX(const Canvas& canvas, int part) { return (part * (canvas.right + 1)) >> 12; }
    static int onY(const Canvas& canvas, int part) { return (part * (canvas.bottom + 1)) >> 12; }
};

struct Point {
    explicit Point(Buffer& data) {
        x = data.g2b();
        y = data.g2b();
    }
    int x, y;
};

class Line : public Shape {
public:
    explicit Line(Buffer& data) : from(data), to(data) {
        color = data.g3();
        data.g1();  // a width, which isn't used
    }
    void draw(Canvas& canvas) const override {
        canvas.drawLine(onX(canvas, from.x), onY(canvas, from.y), onX(canvas, to.x), onY(canvas, to.y), color);
    }

private:
    Point from, to;
    int color;
};

// A Bezier curve
class Curve : public Shape {
public:
    explicit Curve(Buffer& data) : from(data), control1(data), control2(data), to(data) {
        color = data.g3();
        data.g1();  // a width, which isn't used
    }
    void draw(Canvas& canvas) const override {
        const Polynomial x(onX(canvas, from.x), onX(canvas, control1.x), onX(canvas, control2.x), onX(canvas, to.x));
        const Polynomial y(onY(canvas, from.y), onY(canvas, control1.y), onY(canvas, control2.y), onY(canvas, to.y));
        if (x.isStraight && y.isStraight) {
            canvas.drawLine(x.start, y.start, x.end, y.end, color);
            return;
        }
        int lastX = x.start, lastY = y.start;
        for (int t = 128; t <= 4096; t += 128) {
            const int nextX = x.at(t), nextY = y.at(t);
            canvas.drawLine(lastX, lastY, nextX, nextY, color);
            lastX = nextX;
            lastY = nextY;
        }
    }

private:
    struct Polynomial {
        Polynomial(int p0, int p1, int p2, int p3)
            : start(p0), end(p3), isStraight(p0 == p1 && p2 == p3), a(p3 + 3 * p1 - 3 * p2 - p0), b(3 * p0 + 3 * p2 - 6 * p1), c(3 * p1 - 3 * p0) {}
        int at(int t) const {
            const int squared = (t * t) >> 12, cubed = (t * squared) >> 12;
            return start + ((a * cubed + b * squared + c * t) >> 12);
        }
        const int start, end;
        const bool isStraight;
        const int a, b, c;
    };

    Point from, control1, control2, to;
    int color;
};

class Rectangle : public Shape {
public:
    explicit Rectangle(Buffer& data) : from(data), to(data) {
        fill = data.g3();
        outline = data.g3();
        width = data.g1();
    }
    void draw(Canvas& canvas) const override {
        const int left = onX(canvas, from.x), top = onY(canvas, from.y), right = onX(canvas, to.x), bottom = onY(canvas, to.y);
        const int innerTop = canvas.clampY(top + width), innerBottom = canvas.clampY(bottom - width);
        for (int y = canvas.clampY(top); y < innerTop; y++) canvas.drawSpan(y, left, right, outline);
        for (int y = canvas.clampY(bottom); y > innerBottom; y--) canvas.drawSpan(y, left, right, outline);
        for (int y = innerTop; y <= innerBottom; y++) canvas.drawSpan(y, left, left + width, right - width, right, fill, outline);
    }

private:
    Point from, to;
    int fill, outline, width;
};

// How wide an ellipse is at each row, going from its top or bottom to its middle
class EllipseEdge {
public:
    EllipseEdge(int radiusX, int radiusY) : rxSquared_(radiusX * radiusX), rySquared_(radiusY * radiusY) {
        error1_ = rySquared_ * 2 + rxSquared_ * (1 - radiusY * 2);
        error2_ = rySquared_ - (radiusY * 2 - 1) * rxSquared_ * 2;
        right1_ = rySquared_ * 6;
        right2_ = rySquared_ * 4;
        down1_ = (radiusY - 1) * rxSquared_ * 4;
        down2_ = (radiusY * 2 - 3) * rxSquared_ * 2;
    }
    int next() {
        while (error1_ < 0) moveRight();
        if (error2_ < 0) moveRight();
        error1_ -= down1_;
        error2_ -= down2_;
        down1_ -= rxSquared_ * 4;
        down2_ -= rxSquared_ * 4;
        return x_;
    }

private:
    void moveRight() {
        x_++;
        error1_ += right1_;
        error2_ += right2_;
        right1_ += rySquared_ * 4;
        right2_ += rySquared_ * 4;
    }
    const int rxSquared_, rySquared_;
    int x_ = 0;
    int error1_, error2_, right1_, right2_, down1_, down2_;
};

class Ellipse : public Shape {
public:
    explicit Ellipse(Buffer& data) : center(data), radius(data) {
        fill = data.g3();
        outline = data.g3();
        width = data.g1();
    }
    void draw(Canvas& canvas) const override {
        const int x = onX(canvas, center.x), y = onY(canvas, center.y);
        const int radiusX = onX(canvas, radius.x), radiusY = onY(canvas, radius.y);
        if (radiusX == radiusY) drawCircle(canvas, x, y, radiusX);
        else drawEllipse(canvas, x, y, radiusX, radiusY);
    }

private:
    void drawEllipse(Canvas& canvas, int x, int y, int radiusX, int radiusY) const {
        const int innerX = radiusX - width, innerY = radiusY - width;
        canvas.drawSpan(y, x - radiusX, x - innerX, x + innerX, x + radiusX, fill, outline);
        EllipseEdge outer(radiusX, radiusY), inner(innerX, innerY);
        for (int row = radiusY; row > 0; row--) {
            const int half = outer.next();
            const bool hasInner = row <= innerY;
            const int innerHalf = hasInner ? inner.next() : 0;
            for (int at : {y - row + 1, y + row - 1}) {
                if (hasInner) canvas.drawSpan(at, x - half, x - innerHalf, x + innerHalf, x + half, fill, outline);
                else canvas.drawSpan(at, x - half, x + half, outline);
            }
        }
    }

    void drawCircle(Canvas& canvas, int x, int y, int radius) const {
        // Goes around an eighth of both circles at once, and keeps how wide the inner one is.
        const bool isInside = x - radius >= 0 && x + radius <= canvas.right && y - radius >= 0 && y + radius <= canvas.bottom;
        const int innerRadius = std::max(0, radius - width);
        // Kept from circle to circle, as in the original
        static int largest = -1;
        static std::vector<int> innerWidths;
        if (radius > largest) {
            largest = radius;
            innerWidths.assign(radius + 1, 0);
        }
        const auto drawRows = [&](int distance, int half, int innerHalf) {
            for (int at : {y + distance, y - distance}) {
                if (distance >= innerRadius) canvas.drawSpan(at, x - half, x + half, outline);
                else canvas.drawSpan(at, x - half, x - innerHalf, x + innerHalf, x + half, fill, outline);
            }
        };

        canvas.drawSpan(y, x - radius, x - innerRadius, x + innerRadius, x + radius, fill, outline);
        int half = radius, error = -radius;
        int innerHalf = innerRadius, innerError = -innerRadius;
        for (int i = 0; i < half;) {
            innerError += i * 2 + 1;
            if (innerError >= 0 && innerHalf >= 1) {
                // A circle that isn't wholly on the canvas has these one off.
                if (isInside) innerWidths[innerHalf] = i;
                innerHalf--;
                if (!isInside) innerWidths[innerHalf] = i;
                innerError -= innerHalf * 2;
            }
            error += i * 2 + 1;
            i++;
            if (error >= 0) {
                half--;
                error -= half * 2;
                drawRows(half, i, half < innerRadius ? innerWidths[half] : 0);
            }
            drawRows(i, half, i <= innerHalf ? innerHalf : i < innerRadius ? innerWidths[i] : 0);
        }
    }

    Point center, radius;
    int fill, outline, width;
};

class ShapesOp : public TextureOp {
public:
    ShapesOp() : TextureOp(0, true) {}

private:
    std::vector<std::unique_ptr<Shape>> shapes;

    static Shape* read(Buffer& data) {
        switch (data.g1()) {
            case 0: return new Line(data);
            case 1: return new Curve(data);
            case 2: return new Rectangle(data);
            case 3: return new Ellipse(data);
            default: throw Error("unknown shape");
        }
    }

    void decode(int parameter, Buffer& data) override {
        if (parameter == 0) {
            shapes.clear();
            for (int count = data.g1(); count > 0; count--) shapes.emplace_back(read(data));
        } else if (parameter == 1) {
            monochrome = data.g1() == 1;
        }
    }

    void drawShapes(const std::vector<int*>& rows) {
        Canvas canvas(size().width, size().height, rows);
        for (const std::unique_ptr<Shape>& shape : shapes) shape->draw(canvas);
    }

    void draw(int, int*) override {
        takeAllRows();
        std::vector<int*> rows;
        for (int y = 0; y < size().height; y++) rows.push_back(rowOf(y));
        drawShapes(rows);
    }

    void draw(int, int* const*) override {
        takeAllRows();
        std::vector<int> colors((size_t)size().width * size().height);
        std::vector<int*> rows;
        for (int y = 0; y < size().height; y++) rows.push_back(&colors[(size_t)y * size().width]);
        drawShapes(rows);
        for (int y = 0; y < size().height; y++) {
            int *const red = rowOf(y, 0), *const green = rowOf(y, 1), *const blue = rowOf(y, 2);
            for (int x = 0; x < size().width; x++) {
                red[x] = red4096(rows[y][x]);
                green[x] = green4096(rows[y][x]);
                blue[x] = blue4096(rows[y][x]);
            }
        }
    }
};

} // namespace

TextureOp* createShapesOp() { return new ShapesOp(); }

} // namespace rt4
