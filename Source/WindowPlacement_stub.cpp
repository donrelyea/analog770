#include "WindowPlacementNative.h"

// Desktop builds that are not macOS or Windows still link. They do not ship
// a plugin window to recover.

namespace an77
{

MeasuredWindow measureTopLevelWindow (juce::Component&)
{
    return {};
}

void moveTopLevelWindow (const MeasuredWindow&, juce::Rectangle<int>) {}

} // namespace an77
