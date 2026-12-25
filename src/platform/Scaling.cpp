// See Scaling.h.
#include "platform/Scaling.h"

#include <algorithm>
#include <atomic>
#include "platform/Overlay.h"

namespace platform {

namespace {

std::atomic<bool> g_on(false);  // until the client's preferences are read
std::atomic<bool> g_fill(false);

int down(long long a, int b) { return (int)(a >= 0 ? a / b : -((-a + b - 1) / b)); }

} // namespace

void Scaling::enable(bool on) {
    if (g_on.exchange(on) != on) overlayChanged();
}

bool Scaling::enabled() { return g_on; }

void Scaling::fillWindow(bool on) { g_fill = on; }

bool Scaling::fillsWindow() { return g_fill; }

Scaling::Box Scaling::fit(int windowWidth, int windowHeight, const Box& canvas) {
    Box r = {0, 0, windowWidth, windowHeight};
    if (canvas.width <= 0 || canvas.height <= 0 || windowWidth <= 0 || windowHeight <= 0) return r;
    if ((long long)windowWidth * canvas.height > (long long)windowHeight * canvas.width)
        r.width = std::max(1, (int)(((long long)windowHeight * canvas.width + canvas.height / 2) / canvas.height));
    else
        r.height = std::max(1, (int)(((long long)windowWidth * canvas.height + canvas.width / 2) / canvas.width));
    r.x = (windowWidth - r.width) / 2;
    r.y = (windowHeight - r.height) / 2;
    return r;
}

int Scaling::repeat(const Box& canvas, const Box& shown) {
    if (canvas.width <= 0 || canvas.height <= 0) return 1;
    // the larger way up; a rounded side may be a pixel over a multiple
    const int n = std::max((shown.width - 1 + canvas.width - 1) / canvas.width, (shown.height - 1 + canvas.height - 1) / canvas.height);
    return std::max(1, std::min(8, n));
}

void Scaling::toCanvas(const Box& canvas, const Box& shown, int& x, int& y) {
    if (shown.width <= 0 || shown.height <= 0) return;
    // by the middle of the window's pixel
    x = canvas.x + down((2LL * (x - shown.x) + 1) * canvas.width, 2 * shown.width);
    y = canvas.y + down((2LL * (y - shown.y) + 1) * canvas.height, 2 * shown.height);
}

} // namespace platform
