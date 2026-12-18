#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace an77
{

// Top-level native window (the host's floating wrapper, or the standalone
// window) measured in the same logical pixels as Component::getScreenBounds
// and Displays::Display::userBounds.
struct MeasuredWindow
{
    juce::Rectangle<int> frame;
    juce::Rectangle<int> content;
    bool valid = false;
    bool dedicated = false;
    bool minimized = false;
    // Zoomed or maximised, but not an exclusive fullscreen space. A reachable
    // zoom is left alone; an unreachable one is pulled back onto a display.
    bool systemSized = false;
    // Minimised, or exclusive fullscreen. Nothing about the saved frame is adjusted.
    bool handsOff = false;
    double scaleX = 1.0;
    double scaleY = 1.0;
    double nativeX = 0.0;
    double nativeY = 0.0;
    double nativeW = 0.0;
    double nativeH = 0.0;
    void* native = nullptr;
};

MeasuredWindow measureTopLevelWindow (juce::Component& editor);

// `measured` must be the value just returned by measureTopLevelWindow.
// `targetFrame` is in the same logical pixels as measured.frame.
void moveTopLevelWindow (const MeasuredWindow& measured, juce::Rectangle<int> targetFrame);

// A floating plugin or standalone window hugs its editor. The DAW's main
// window has a lot of chrome around an embedded view; that one must not be moved.
inline bool isDedicatedPluginWindow (juce::Rectangle<int> frame, juce::Rectangle<int> content)
{
    if (frame.isEmpty() || content.isEmpty())
        return false;

    const int extraL = content.getX() - frame.getX();
    const int extraT = content.getY() - frame.getY();
    const int extraR = frame.getRight() - content.getRight();
    const int extraB = frame.getBottom() - content.getBottom();
    if (extraL < -8 || extraT < -8 || extraR < -8 || extraB < -8)
        return false;

    // Title bar, a thin border, and a modest host toolbar. Anything wider is
    // the rest of the DAW around an embedded editor.
    if (extraL > 320 || extraR > 320 || extraB > 240 || extraT > 360)
        return false;

    return true;
}

} // namespace an77
