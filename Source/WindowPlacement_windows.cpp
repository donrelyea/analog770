#include "WindowPlacementNative.h"

#include <cmath>

#if ! JUCE_WINDOWS
 #error "WindowPlacement_windows.cpp is Windows-only"
#endif

// JUCE's public headers do not include the Win32 window API. Keep this include
// in the Windows file so the macOS build never sees it, and block the min/max
// macros before they can reach any later standard-library use.
#ifndef NOMINMAX
 #define NOMINMAX
#endif
#include <windows.h>

namespace an77
{
namespace
{
bool finitePositive (double v)
{
    return std::isfinite (v) && v > 0.5;
}
} // namespace

MeasuredWindow measureTopLevelWindow (juce::Component& editor)
{
    MeasuredWindow m;
    m.content = editor.getScreenBounds();
    if (m.content.isEmpty())
        return m;

    auto* view = (HWND) editor.getWindowHandle();
    if (view == nullptr || ! IsWindow (view))
        return m;

    HWND root = GetAncestor (view, GA_ROOT);
    if (root == nullptr)
        root = view;
    if (! IsWindow (root))
        return m;

    m.minimized = IsIconic (root) != FALSE;
    m.handsOff = m.minimized;
    m.systemSized = IsZoomed (root) != FALSE;
    if (m.handsOff)
        return m;

    RECT viewRect {};
    RECT frameRect {};
    if (! GetWindowRect (view, &viewRect) || ! GetWindowRect (root, &frameRect))
        return m;

    const double viewW = (double) (viewRect.right - viewRect.left);
    const double viewH = (double) (viewRect.bottom - viewRect.top);
    const double frameW = (double) (frameRect.right - frameRect.left);
    const double frameH = (double) (frameRect.bottom - frameRect.top);
    if (! finitePositive (viewW) || ! finitePositive (viewH) || ! finitePositive (frameW) || ! finitePositive (frameH))
        return m;

    // GetWindowRect is in whatever pixel space this thread is DPI-aware for.
    // Comparing it with the editor's logical screen bounds absorbs that, so
    // the frame we return lines up with Displays::userBounds.
    const double ratioX = (double) m.content.getWidth() / viewW;
    const double ratioY = (double) m.content.getHeight() / viewH;
    m.scaleX = (ratioX > 0.2 && ratioX < 5.0) ? ratioX : 1.0;
    m.scaleY = (ratioY > 0.2 && ratioY < 5.0) ? ratioY : 1.0;

    const int chromeL = (int) std::lround (((double) viewRect.left - (double) frameRect.left) * m.scaleX);
    const int chromeT = (int) std::lround (((double) viewRect.top - (double) frameRect.top) * m.scaleY);
    const int chromeR = (int) std::lround (((double) frameRect.right - (double) viewRect.right) * m.scaleX);
    const int chromeB = (int) std::lround (((double) frameRect.bottom - (double) viewRect.bottom) * m.scaleY);

    m.frame = { m.content.getX() - chromeL,
                m.content.getY() - chromeT,
                m.content.getWidth() + chromeL + chromeR,
                m.content.getHeight() + chromeT + chromeB };
    m.nativeX = (double) frameRect.left;
    m.nativeY = (double) frameRect.top;
    m.nativeW = frameW;
    m.nativeH = frameH;
    m.native = (void*) root;
    m.dedicated = isDedicatedPluginWindow (m.frame, m.content);
    m.valid = ! m.frame.isEmpty();
    return m;
}

void moveTopLevelWindow (const MeasuredWindow& measured, juce::Rectangle<int> targetFrame)
{
    if (! measured.valid || measured.native == nullptr || measured.minimized)
        return;
    if (targetFrame.isEmpty() || measured.scaleX < 0.05 || measured.scaleY < 0.05)
        return;

    auto* root = (HWND) measured.native;
    if (! IsWindow (root))
        return;

    const bool sameSpace = std::abs (measured.scaleX - 1.0) < 0.08
                        && std::abs (measured.scaleY - 1.0) < 0.08;

    int x = 0, y = 0, w = 0, h = 0;
    if (sameSpace)
    {
        // GetWindowRect is already in the same pixels as the logical frame
        // (a 96 DPI desktop, or a process whose coordinates are virtualised).
        const double dx = (double) (targetFrame.getX() - measured.frame.getX()) / measured.scaleX;
        const double dy = (double) (targetFrame.getY() - measured.frame.getY()) / measured.scaleY;
        const double dw = (double) (targetFrame.getWidth() - measured.frame.getWidth()) / measured.scaleX;
        const double dh = (double) (targetFrame.getHeight() - measured.frame.getHeight()) / measured.scaleY;
        if (! std::isfinite (dx) || ! std::isfinite (dy) || ! std::isfinite (dw) || ! std::isfinite (dh))
            return;

        x = (int) std::lround (measured.nativeX + dx);
        y = (int) std::lround (measured.nativeY + dy);
        w = (int) std::lround (measured.nativeW + dw);
        h = (int) std::lround (measured.nativeH + dh);
    }
    else
    {
        // Per-monitor DPI: GetWindowRect is physical. Place the logical target
        // with the display map instead of one scale taken from the old monitor.
        const auto physical = juce::Desktop::getInstance().getDisplays().logicalToPhysical (targetFrame);
        x = physical.getX();
        y = physical.getY();
        w = physical.getWidth();
        h = physical.getHeight();
    }

    if (w < 1 || h < 1)
        return;

    // A maximised window ignores a normal SetWindowPos until it is restored.
    if (IsZoomed (root))
        ShowWindow (root, SW_RESTORE);

    SetWindowPos (root, nullptr, x, y, w, h,
                  SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOOWNERZORDER);
}

} // namespace an77
