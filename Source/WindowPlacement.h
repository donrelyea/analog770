#pragma once

// Screen-fit decisions for the plugin editor and the standalone window.
// Pure geometry so it can be tested without a display or a JUCE peer.

namespace an77
{

struct PxRect
{
    int x = 0;
    int y = 0;
    int w = 0;
    int h = 0;

    int right() const { return x + w; }
    int bottom() const { return y + h; }
    bool isEmpty() const { return w <= 0 || h <= 0; }
    long long area() const { return isEmpty() ? 0 : (long long) w * (long long) h; }

    PxRect intersection (PxRect o) const
    {
        const int x1 = x > o.x ? x : o.x;
        const int y1 = y > o.y ? y : o.y;
        const int x2 = right() < o.right() ? right() : o.right();
        const int y2 = bottom() < o.bottom() ? bottom() : o.bottom();
        if (x2 <= x1 || y2 <= y1)
            return {};
        return { x1, y1, x2 - x1, y2 - y1 };
    }
};

struct WorkArea
{
    PxRect bounds;
    bool primary = false;
};

struct WindowFitInput
{
    PxRect window;
    PxRect content;
    const WorkArea* areas = nullptr;
    int areaCount = 0;
    // Content width / height. The panel keeps this ratio when it has to shrink.
    double contentAspect = 2.0;
    int minContentW = 1;
    int minContentH = 1;
    int maxContentW = 100000;
    int maxContentH = 100000;
    // Draggable strip at the top of `window`, in the same pixels as the rects.
    int titleBarHeight = 24;
    bool allowMove = true;
    bool allowResize = true;
};

struct WindowFit
{
    PxRect window;
    PxRect content;
    bool moved = false;
    bool resized = false;
    // True when the title strip already has a grabbable overlap with a work area.
    bool titleReachable = false;
};

// Move `window` onto a connected work area when its title bar is off-screen or
// only a sliver is grabbable, and shrink `content` (keeping contentAspect) when
// it does not fit the display it lands on. A window whose title bar is already
// grabbable on a connected display is left where it is, including a secondary
// monitor. `allowMove` / `allowResize` let the caller skip a correction it must
// not apply (embedded host UI, or a size the user already changed).
WindowFit fitWindowToWorkAreas (const WindowFitInput& in);

} // namespace an77
