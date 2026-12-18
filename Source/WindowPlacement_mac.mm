#include "WindowPlacementNative.h"

#include <cmath>

// JUCE's public headers do not import AppKit. This file is Objective-C++ and
// is only compiled on macOS, so the Windows build never sees it.
#import <Cocoa/Cocoa.h>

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

    JUCE_AUTORELEASEPOOL
    {
        auto* view = (NSView*) editor.getWindowHandle();
        if (view == nil)
            return m;

        NSWindow* window = [view window];
        if (window == nil)
            return m;

        m.minimized = [window isMiniaturized];
        const bool fullscreen = ([window styleMask] & NSWindowStyleMaskFullScreen) != 0;
        m.handsOff = m.minimized || fullscreen;
        m.systemSized = [window isZoomed] && ! fullscreen;
        if (m.handsOff || [window inLiveResize])
            return m;

        NSRect viewInWindow = [view convertRect: [view bounds] toView: nil];
        NSRect viewScreen = [window convertRectToScreen: viewInWindow];
        NSRect frame = [window frame];

        if (! finitePositive (viewScreen.size.width) || ! finitePositive (viewScreen.size.height)
            || ! finitePositive (frame.size.width) || ! finitePositive (frame.size.height))
            return m;

        // Anchor the Cocoa frame to the editor's logical screen bounds. The
        // ratio is 1 on a 1x desktop and the global scale otherwise; it is not
        // the retina backing scale, which userBounds are also not divided by.
        const double ratioX = (double) m.content.getWidth() / (double) viewScreen.size.width;
        const double ratioY = (double) m.content.getHeight() / (double) viewScreen.size.height;
        m.scaleX = (ratioX > 0.2 && ratioX < 5.0) ? ratioX : 1.0;
        m.scaleY = (ratioY > 0.2 && ratioY < 5.0) ? ratioY : 1.0;

        const double viewTop = (double) viewScreen.origin.y + (double) viewScreen.size.height;
        const double frameTop = (double) frame.origin.y + (double) frame.size.height;
        const double above = (frameTop - viewTop) * m.scaleY;
        const double below = ((double) viewScreen.origin.y - (double) frame.origin.y) * m.scaleY;
        const double left = ((double) viewScreen.origin.x - (double) frame.origin.x) * m.scaleX;
        const double right = (((double) frame.origin.x + (double) frame.size.width)
                              - ((double) viewScreen.origin.x + (double) viewScreen.size.width))
                             * m.scaleX;

        const int chromeT = (int) std::lround (above);
        const int chromeB = (int) std::lround (below);
        const int chromeL = (int) std::lround (left);
        const int chromeR = (int) std::lround (right);

        m.frame = { m.content.getX() - chromeL,
                    m.content.getY() - chromeT,
                    m.content.getWidth() + chromeL + chromeR,
                    m.content.getHeight() + chromeT + chromeB };
        m.nativeX = (double) frame.origin.x;
        m.nativeY = (double) frame.origin.y;
        m.nativeW = (double) frame.size.width;
        m.nativeH = (double) frame.size.height;
        m.native = (void*) window;
        m.dedicated = isDedicatedPluginWindow (m.frame, m.content);
        m.valid = ! m.frame.isEmpty();
    }

    return m;
}

void moveTopLevelWindow (const MeasuredWindow& measured, juce::Rectangle<int> targetFrame)
{
    if (! measured.valid || measured.native == nullptr || measured.minimized)
        return;
    if (targetFrame.isEmpty() || measured.scaleX < 0.05 || measured.scaleY < 0.05)
        return;

    const double dx = (double) (targetFrame.getX() - measured.frame.getX()) / measured.scaleX;
    const double dy = (double) (targetFrame.getY() - measured.frame.getY()) / measured.scaleY;
    const double dw = (double) (targetFrame.getWidth() - measured.frame.getWidth()) / measured.scaleX;
    const double dh = (double) (targetFrame.getHeight() - measured.frame.getHeight()) / measured.scaleY;

    if (! std::isfinite (dx) || ! std::isfinite (dy) || ! std::isfinite (dw) || ! std::isfinite (dh))
        return;

    JUCE_AUTORELEASEPOOL
    {
        auto* window = (NSWindow*) measured.native;
        if (window == nil)
            return;

        // Cocoa's origin is the bottom-left. Growing the height or moving the
        // top edge down both move that origin down.
        NSRect target = NSMakeRect ((CGFloat) (measured.nativeX + dx),
                                    (CGFloat) (measured.nativeY - dy - dh),
                                    (CGFloat) (measured.nativeW + dw),
                                    (CGFloat) (measured.nativeH + dh));
        if (target.size.width < 1.0 || target.size.height < 1.0)
            return;

        // Position-only moves skip a full frame change so the editor does not
        // relayout twice. animate is off either way: the correction is one jump.
        if (std::abs (dw) < 0.5 && std::abs (dh) < 0.5)
            [window setFrameOrigin: target.origin];
        else
            [window setFrame: target display: YES animate: NO];
    }
}

} // namespace an77
