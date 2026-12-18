#include "WindowPlacement.h"

#include <algorithm>
#include <cmath>

namespace an77
{
namespace
{
int clampInt (int v, int lo, int hi)
{
    if (hi < lo)
        return lo;
    if (v < lo)
        return lo;
    if (v > hi)
        return hi;
    return v;
}

long long dist2 (PxRect window, PxRect area)
{
    const long long cx = (long long) window.x + (long long) window.w / 2;
    const long long cy = (long long) window.y + (long long) window.h / 2;
    const long long qx = cx < area.x ? area.x : (cx > area.right() ? area.right() : cx);
    const long long qy = cy < area.y ? area.y : (cy > area.bottom() ? area.bottom() : cy);
    const long long dx = cx - qx;
    const long long dy = cy - qy;
    return dx * dx + dy * dy;
}

struct Chrome
{
    int left = 0;
    int top = 0;
    int right = 0;
    int bottom = 0;
};

Chrome chromeOf (PxRect window, PxRect content)
{
    Chrome c;
    c.left = content.x - window.x;
    c.top = content.y - window.y;
    c.right = window.right() - content.right();
    c.bottom = window.bottom() - content.bottom();
    if (c.left < 0)
        c.left = 0;
    if (c.top < 0)
        c.top = 0;
    if (c.right < 0)
        c.right = 0;
    if (c.bottom < 0)
        c.bottom = 0;
    return c;
}

bool titleReachable (PxRect window, PxRect area, int barH)
{
    if (window.isEmpty() || area.isEmpty() || barH < 1)
        return false;
    if (barH > window.h)
        barH = window.h;
    const PxRect bar { window.x, window.y, window.w, barH };
    const PxRect hit = bar.intersection (area);
    // A couple of pixels under the menu bar, or a thin edge on the bezel,
    // is not enough to grab. Most of the title strip has to sit on the work
    // area, and enough of its width to actually drag.
    const int needW = bar.w < 160 ? bar.w : 160;
    const int needH = barH <= 8 ? barH : std::max (8, barH - 4);
    return hit.w >= needW && hit.h >= needH;
}

PxRect fittedContent (const WindowFitInput& in, Chrome chrome, PxRect work)
{
    int maxW = work.w - chrome.left - chrome.right;
    int maxH = work.h - chrome.top - chrome.bottom;
    if (maxW < 1)
        maxW = 1;
    if (maxH < 1)
        maxH = 1;
    if (in.maxContentW > 0)
        maxW = std::min (maxW, in.maxContentW);
    if (in.maxContentH > 0)
        maxH = std::min (maxH, in.maxContentH);

    int w = in.content.w;
    int h = in.content.h;
    if (w <= maxW && h <= maxH)
        return { in.content.x, in.content.y, std::max (1, w), std::max (1, h) };

    if (in.contentAspect > 0.05)
    {
        w = maxW;
        h = (int) std::lround ((double) w / in.contentAspect);
        if (h > maxH || h < 1)
        {
            h = std::max (1, maxH);
            w = (int) std::lround ((double) h * in.contentAspect);
        }
        w = clampInt (w, 1, maxW);
        h = clampInt (h, 1, maxH);

        const int minW = std::max (1, in.minContentW);
        const int minH = std::max (1, in.minContentH);
        const int aspectMinW = std::max (minW, (int) std::lround ((double) minH * in.contentAspect));
        const int aspectMinH = std::max (minH, (int) std::lround ((double) aspectMinW / in.contentAspect));
        if (aspectMinW <= maxW && aspectMinH <= maxH && (w < aspectMinW || h < aspectMinH))
        {
            w = aspectMinW;
            h = aspectMinH;
        }
    }

    w = clampInt (w, 1, maxW);
    h = clampInt (h, 1, maxH);
    return { in.content.x, in.content.y, w, h };
}

bool contentFits (PxRect content, Chrome chrome, PxRect work)
{
    const int maxW = std::max (1, work.w - chrome.left - chrome.right);
    const int maxH = std::max (1, work.h - chrome.top - chrome.bottom);
    return content.w <= maxW && content.h <= maxH && content.w > 0 && content.h > 0;
}
} // namespace

WindowFit fitWindowToWorkAreas (const WindowFitInput& in)
{
    WindowFit out;
    out.window = in.window;
    out.content = in.content;

    if (in.areaCount <= 0 || in.areas == nullptr || in.window.isEmpty() || in.content.isEmpty())
        return out;

    const Chrome chrome = chromeOf (in.window, in.content);
    int barH = in.titleBarHeight > 0 ? in.titleBarHeight : std::max (12, chrome.top);
    if (barH < 12)
        barH = std::min (in.window.h, 12);
    if (barH > in.window.h)
        barH = in.window.h;

    bool comfortable = false;
    int titleDisplay = -1;
    long long titleScore = -1;
    int overlapDisplay = -1;
    long long overlapScore = -1;
    int nearest = -1;
    long long nearestD = 0;
    bool haveNearest = false;

    for (int i = 0; i < in.areaCount; ++i)
    {
        const PxRect area = in.areas[i].bounds;
        if (area.isEmpty())
            continue;

        if (titleReachable (in.window, area, barH))
        {
            comfortable = true;
            const long long score = PxRect { in.window.x, in.window.y, in.window.w, barH }.intersection (area).area();
            if (score > titleScore)
            {
                titleScore = score;
                titleDisplay = i;
            }
        }

        const long long overlap = in.window.intersection (area).area();
        if (overlap > overlapScore)
        {
            overlapScore = overlap;
            overlapDisplay = i;
        }

        const long long d = dist2 (in.window, area);
        if (! haveNearest || d < nearestD || (d == nearestD && in.areas[i].primary))
        {
            haveNearest = true;
            nearestD = d;
            nearest = i;
        }
    }

    if (! haveNearest)
        return out;

    int chosen = nearest;
    if (comfortable && titleDisplay >= 0)
        chosen = titleDisplay;
    else if (overlapScore > 0 && overlapDisplay >= 0)
        chosen = overlapDisplay;

    const PxRect work = in.areas[chosen].bounds;
    const bool sizeFits = contentFits (in.content, chrome, work);
    out.titleReachable = comfortable;

    if (! in.allowMove)
    {
        if (! in.allowResize || sizeFits)
            return out;
        PxRect fitted = fittedContent (in, chrome, work);
        fitted.x = in.content.x;
        fitted.y = in.content.y;
        out.content = fitted;
        out.resized = fitted.w != in.content.w || fitted.h != in.content.h;
        return out;
    }

    // Reachable on a connected display: leave the position alone. Still shrink
    // when this display cannot hold the current size. A zoomed window passes
    // allowResize false so a reachable zoom is not pulled back in.
    if (comfortable && (sizeFits || ! in.allowResize))
        return out;

    PxRect content = in.content;
    if (! sizeFits && in.allowResize)
        content = fittedContent (in, chrome, work);

    int nw = content.w + chrome.left + chrome.right;
    int nh = content.h + chrome.top + chrome.bottom;
    if (in.allowResize)
    {
        if (nw > work.w)
        {
            nw = work.w;
            content.w = std::max (1, nw - chrome.left - chrome.right);
        }
        if (nh > work.h)
        {
            nh = work.h;
            content.h = std::max (1, nh - chrome.top - chrome.bottom);
        }
    }

    int nx = in.window.x;
    int ny = in.window.y;
    const bool slide = ! comfortable || ! sizeFits;
    if (slide)
    {
        // Keep the title on the work area. A window that is still taller than
        // the display (resize not allowed) pins to the top rather than the bottom,
        // so the draggable strip does not end up above the screen.
        const int maxX = std::max (work.x, work.right() - std::min (nw, work.w));
        const int maxY = std::max (work.y, work.bottom() - std::min (nh, work.h));
        nx = clampInt (nx, work.x, maxX);
        ny = clampInt (ny, work.y, maxY);
    }

    content.x = nx + chrome.left;
    content.y = ny + chrome.top;
    out.window = { nx, ny, nw, nh };
    out.content = content;
    out.moved = nx != in.window.x || ny != in.window.y;
    out.resized = content.w != in.content.w || content.h != in.content.h;
    return out;
}

} // namespace an77
