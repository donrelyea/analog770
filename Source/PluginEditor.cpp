#include "PluginEditor.h"
#include "WindowPlacement.h"
#include "WindowPlacementNative.h"

#include <cmath>
#include <cstdlib>
#include <vector>

namespace an77
{
namespace
{
constexpr int kDesignW = 1280;
constexpr int kDesignH = 640;
constexpr int kKeyH = 168;

class PanelLook : public juce::LookAndFeel_V4
{
public:
    PanelLook()
    {
        setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff1a1d20));
        setColour (juce::PopupMenu::textColourId, juce::Colour (0xfff2efe6));
        setColour (juce::PopupMenu::highlightedBackgroundColourId, juce::Colour (0xff3a4046));
        setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff101214));
        setColour (juce::ComboBox::textColourId, juce::Colour (0xfff2efe6));
        setColour (juce::ComboBox::outlineColourId, juce::Colour (0xffc8c2b6));
        setColour (juce::ComboBox::arrowColourId, juce::Colour (0xfff2efe6));
        setColour (juce::TextButton::buttonColourId, juce::Colour (0xff1a1d20));
        setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xffd7c4a2));
        setColour (juce::TextButton::textColourOffId, juce::Colour (0xfff2efe6));
        setColour (juce::TextButton::textColourOnId, juce::Colour (0xff1a140c));
        setColour (juce::AlertWindow::backgroundColourId, juce::Colour (0xff1a1d20));
        setColour (juce::AlertWindow::textColourId, juce::Colour (0xfff2efe6));
        setColour (juce::AlertWindow::outlineColourId, juce::Colour (0xffc8c2b6));
        setColour (juce::TextEditor::backgroundColourId, juce::Colour (0xff101214));
        setColour (juce::TextEditor::textColourId, juce::Colour (0xfff2efe6));
        setColour (juce::TextEditor::outlineColourId, juce::Colour (0xffc8c2b6));
        setColour (juce::TextEditor::focusedOutlineColourId, juce::Colour (0xffd7c4a2));
        setColour (juce::Label::textColourId, juce::Colour (0xfff2efe6));
    }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h,
                           float pos, float start, float end, juce::Slider&) override
    {
        auto area = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (3.f);
        const float r = juce::jmin (area.getWidth(), area.getHeight()) * 0.5f;
        const auto c = area.getCentre();
        juce::ColourGradient metal (juce::Colour (0xfff4f1ea), c.x - r * 0.4f, c.y - r * 0.7f,
                                    juce::Colour (0xff8d8a84), c.x + r, c.y + r, true);
        g.setGradientFill (metal);
        g.fillEllipse (c.x - r, c.y - r, r * 2.f, r * 2.f);
        g.setColour (juce::Colour (0xff2a2c2e));
        g.drawEllipse (c.x - r, c.y - r, r * 2.f, r * 2.f, 1.4f);
        g.setColour (juce::Colour (0xffdedad2));
        g.drawEllipse (c.x - r + 2.f, c.y - r + 2.f, r * 2.f - 4.f, r * 2.f - 4.f, 1.f);
        const float ang = start + pos * (end - start);
        juce::Path pointer;
        pointer.addRectangle (-1.15f, -r + 4.f, 2.3f, r * 0.58f);
        g.setColour (juce::Colour (0xff16181a));
        g.fillPath (pointer, juce::AffineTransform::rotation (ang).translated (c.x, c.y));
    }

    void drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h,
                           float pos, float, float, juce::Slider::SliderStyle style, juce::Slider&) override
    {
        const bool vertical = style == juce::Slider::LinearVertical;
        auto track = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (vertical ? 8.f : 2.f, vertical ? 2.f : 8.f);
        g.setColour (juce::Colour (0xff07080a));
        g.fillRoundedRectangle (track, 2.f);
        g.setColour (juce::Colour (0xff3a3e42));
        g.drawRoundedRectangle (track, 2.f, 1.f);
        juce::Rectangle<float> thumb;
        if (vertical)
        {
            const float th = 18.f;
            thumb = { (float) x + 2.f, pos - th * 0.5f, (float) w - 4.f, th };
        }
        else
        {
            const float tw = 14.f;
            thumb = { pos - tw * 0.5f, (float) y + 3.f, tw, (float) h - 6.f };
        }
        g.setColour (juce::Colour (0xfff3efe6));
        g.fillRoundedRectangle (thumb, 2.f);
        g.setColour (juce::Colour (0xff2c2418));
        if (vertical)
            g.drawLine (thumb.getX() + 3.f, thumb.getCentreY(), thumb.getRight() - 3.f, thumb.getCentreY(), 1.2f);
        else
            g.drawLine (thumb.getCentreX(), thumb.getY() + 3.f, thumb.getCentreX(), thumb.getBottom() - 3.f, 1.2f);
    }

    void drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box) override
    {
        auto r = juce::Rectangle<float> (0.f, 0.f, (float) w, (float) h);
        g.setColour (box.findColour (juce::ComboBox::backgroundColourId));
        g.fillRect (r);
        g.setColour (box.findColour (juce::ComboBox::outlineColourId));
        g.drawRect (r, 1.f);
        juce::Path arrow;
        const float cx = (float) w - 14.f;
        const float cy = (float) h * 0.5f;
        arrow.addTriangle (cx - 4.f, cy - 2.f, cx + 4.f, cy - 2.f, cx, cy + 3.f);
        g.setColour (box.findColour (juce::ComboBox::arrowColourId));
        g.fillPath (arrow);
    }
};

void section (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& title)
{
    g.setColour (juce::Colour (0xff9a958c));
    g.drawRect (r, 1.15f);
    g.setColour (juce::Colour (0xff16181a));
    g.fillRect (r.getX() + 8.f, r.getY() - 1.f, title.length() * 7.4f + 10.f, 8.f);
    g.setColour (juce::Colour (0xffe7e2d6));
    g.setFont (juce::Font (juce::FontOptions (12.f)).boldened());
    g.drawText (title, r.getX() + 10.f, r.getY() - 8.f, 220.f, 16.f, juce::Justification::centredLeft);
}

void screw (juce::Graphics& g, float x, float y)
{
    g.setColour (juce::Colour (0xffb7b2a8));
    g.fillEllipse (x, y, 11.f, 11.f);
    g.setColour (juce::Colour (0xff5c584f));
    g.drawEllipse (x, y, 11.f, 11.f, 1.f);
    g.setColour (juce::Colour (0xff2a2722));
    g.drawLine (x + 2.f, y + 5.5f, x + 9.f, y + 5.5f, 1.1f);
}
} // namespace

struct DragSlider : juce::Slider
{
    enum class Kind { knob, horizontal, vertical };

    Kind kind = Kind::knob;
    juce::String caption;
    bool showValue = false;
    DragSlider* partner = nullptr;
    bool* linking = nullptr;
    std::function<bool()> gangDown;
    int sensitivity = 220;
    float dx = 0, dy = 0, dw = 0, dh = 0;

    void mouseDown (const juce::MouseEvent& e) override
    {
        tune (e);
        juce::Slider::mouseDown (e);
    }

    void mouseDrag (const juce::MouseEvent& e) override
    {
        tune (e);
        const double before = getValue();
        juce::Slider::mouseDrag (e);
        if (partner == nullptr || linking == nullptr || *linking)
            return;
        const bool gang = (gangDown && gangDown()) || e.mods.isAltDown();
        if (! gang)
            return;
        const double d = getValue() - before;
        if (std::abs (d) < 1.0e-7)
            return;
        *linking = true;
        partner->setValue (juce::jlimit (partner->getMinimum(), partner->getMaximum(), partner->getValue() + d),
                           juce::sendNotificationSync);
        *linking = false;
    }

    void tune (const juce::MouseEvent& e)
    {
        const bool fine = e.mods.isShiftDown() || e.mods.isCtrlDown() || e.mods.isCommandDown();
        setMouseDragSensitivity (fine ? sensitivity * 8 : sensitivity);
    }
};

Editor::Editor (Processor& p)
    : juce::AudioProcessorEditor (p),
      synth (p),
      look (std::make_unique<PanelLook>()),
      keyboard (p.keyboard, juce::MidiKeyboardComponent::horizontalKeyboard)
{
    setLookAndFeel (look.get());
    showKeys = p.wrapperType == juce::AudioProcessor::wrapperType_Standalone || p.showKeyboard.load();
    designW = kDesignW;
    designH = kDesignH + (showKeys ? kKeyH : 0);
    setOpaque (true);

    struct Spec
    {
        const char* id;
        const char* caption;
        float x, y, w, h;
        DragSlider::Kind kind;
        bool showValue;
        const char* tip;
    };

    const Spec specs[] = {
        { "lfoSpeed", "SPEED", 52, 118, 62, 62, DragSlider::Kind::knob, false, "Main LFO rate. Chorus, filter sweep, and repeat follow this." },
        { "vco1Pitch", "PITCH", 196, 118, 62, 62, DragSlider::Kind::knob, false, "VCO 1 tune, plus or minus 5 semitones." },
        { "vco1Octave", "OCTAVE", 292, 118, 62, 62, DragSlider::Kind::knob, true, "Organ footage. 8' is unison with the MIDI note." },
        { "vco1Wave", "WAVE", 388, 118, 62, 62, DragSlider::Kind::knob, true, "Triangle, square, saw, pulse, PWM, or chorus. External is the hardware input and is silent in this plugin." },
        { "mixer", "MIX", 500, 108, 56, 56, DragSlider::Kind::knob, false, "0 is VCO 1 only. 10 is VCO 2, ring, or noise only." },
        { "level", "LEVEL", 584, 108, 56, 56, DragSlider::Kind::knob, false, "Level into the filter." },
        { "vco2Fine", "FINE", 700, 118, 62, 62, DragSlider::Kind::knob, false, "VCO 2 fine tune, plus or minus 5 semitones." },
        { "vco2Coarse", "COARSE", 808, 118, 62, 62, DragSlider::Kind::knob, false, "VCO 2 coarse tune, 16' through 1'." },
        { "vco2Mode", "MODE", 916, 118, 62, 62, DragSlider::Kind::knob, true, "Saw, ring 1 (tracks), ring 2 (fixed), or noise." },
        { "volume", "VOLUME", 1068, 112, 70, 70, DragSlider::Kind::knob, false, "Output level." },

        { "portamento", "TIME", 58, 292, 58, 58, DragSlider::Kind::knob, false, "Glide time when mode is Control. Fixed ignores this and uses a long glide." },
        { "portMode", "MODE", 58, 400, 54, 54, DragSlider::Kind::knob, true, "Fixed, Off, or Control." },

        { "travelerHP", "HIGH PASS", 196, 292, 300, 28, DragSlider::Kind::horizontal, false, "Upper traveler. Right raises the high-pass cutoff. Alt-drag or GANG moves both." },
        { "travelerLP", "LOW PASS", 196, 364, 300, 28, DragSlider::Kind::horizontal, false, "Lower traveler. Right opens the low-pass. Alt-drag or GANG moves both." },
        { "bright", "BRIGHT", 210, 430, 50, 50, DragSlider::Kind::knob, true, "Resonance. Strong is the hardware's position 1. It does not self-oscillate." },
        { "filterLfo", "LFO", 290, 430, 50, 50, DragSlider::Kind::knob, true, "LFO moves both travelers together. Shallow is a small wobble, Deep is a wide sweep." },
        { "expandLP", "EXP LP", 380, 430, 50, 50, DragSlider::Kind::knob, true, "Envelope to the low-pass: off, normal, or reverse." },
        { "expandHP", "EXP HP", 470, 430, 50, 50, DragSlider::Kind::knob, true, "Envelope to the high-pass: off, normal, or reverse." },

        { "attack", "ATTACK", 620, 280, 40, 160, DragSlider::Kind::vertical, false, "Envelope attack time." },
        { "singing", "SINGING", 690, 280, 40, 160, DragSlider::Kind::vertical, false, "Level the note holds at. Percussion uses this to lengthen the decay." },
        { "egRange", "RANGE", 790, 292, 50, 50, DragSlider::Kind::knob, true, "Scales attack and release: x0.5, x1, x10." },
        { "egMode", "MODE", 870, 292, 50, 50, DragSlider::Kind::knob, true, "Percussion is a one-shot. Sustain and Hold follow the key." },
        { "sustainTime", "SUSTAIN", 790, 410, 50, 50, DragSlider::Kind::knob, true, "Release length, and percussion decay: x1, x10, x100." },
        { "trigger", "TRIGGER", 870, 410, 50, 50, DragSlider::Kind::knob, true, "Key, LFO repeat, or remote (breath CC2 / aftertouch)." },

        { "bendDir", "BEND", 1004, 292, 48, 48, DragSlider::Kind::knob, true, "Automatic octave bend down, off, or up after a new note." },
        { "bendDelay", "DELAY", 1084, 292, 48, 48, DragSlider::Kind::knob, false, "Wait before the auto-bend starts." },
        { "bendSpeed", "SPEED", 1164, 292, 48, 48, DragSlider::Kind::knob, false, "How fast the auto-bend reaches an octave." },
        { "vibratoMode", "VIBRATO", 1004, 410, 48, 48, DragSlider::Kind::knob, true, "Off, immediate vibrato, or delayed vibrato." },
        { "vibratoDepth", "DEPTH", 1084, 410, 48, 48, DragSlider::Kind::knob, false, "Vibrato depth. The mod wheel adds more." },
        { "vibratoSpeed", "SPEED", 1164, 410, 48, 48, DragSlider::Kind::knob, false, "Vibrato rate. Separate from the main LFO." },

        { "age", "AGE", 70, 526, 48, 48, DragSlider::Kind::knob, false, "Analog drift and component tolerance. 0 is steady." },
        { "velocity", "VELOCITY", 180, 526, 48, 48, DragSlider::Kind::knob, false, "How much MIDI velocity opens the VCA. 0 matches the original, which ignored velocity." },
        { "bendRange", "BEND RNG", 300, 526, 48, 48, DragSlider::Kind::knob, false, "MIDI pitch-bend depth in semitones." },
        { "keyTrack", "TRACK", 420, 526, 48, 48, DragSlider::Kind::knob, false, "Filter keyboard tracking. 0 matches the hardware, which does not track." },
        { "pulseWidth", "WIDTH", 540, 526, 48, 48, DragSlider::Kind::knob, false, "Pulse width, and the center of PWM." },
        { "notePriority", "PRIORITY", 680, 526, 52, 52, DragSlider::Kind::knob, true, "Last note or lowest note wins while keys overlap." },
        { "legato", "LEGATO", 810, 526, 52, 52, DragSlider::Kind::knob, true, "On glides overlapping notes without restarting the envelope. Percussion still retriggers." },
    };

    for (const auto& spec : specs)
    {
        auto slider = std::make_unique<DragSlider>();
        slider->caption = spec.caption;
        slider->showValue = spec.showValue;
        slider->kind = spec.kind;
        slider->dx = spec.x;
        slider->dy = spec.y;
        slider->dw = spec.w;
        slider->dh = spec.h;
        slider->linking = &linking;
        slider->gangDown = [this] { return gang.getToggleState(); };
        slider->setSliderSnapsToMousePosition (false);
        slider->setScrollWheelEnabled (false);
        slider->setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        slider->setPopupDisplayEnabled (true, true, this);
        if (spec.kind == DragSlider::Kind::knob)
        {
            slider->setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
            slider->setRotaryParameters (juce::MathConstants<float>::pi * 1.18f,
                                         juce::MathConstants<float>::pi * 2.82f, true);
            slider->sensitivity = 200;
        }
        else if (spec.kind == DragSlider::Kind::horizontal)
        {
            slider->setSliderStyle (juce::Slider::LinearHorizontal);
            slider->sensitivity = 340;
        }
        else
        {
            slider->setSliderStyle (juce::Slider::LinearVertical);
            slider->sensitivity = 280;
        }
        auto* param = synth.apvts.getParameter (spec.id);
        slider->textFromValueFunction = [param] (double v)
        {
            return param->getText (param->convertTo0to1 ((float) v), 16);
        };
        slider->setDoubleClickReturnValue (true, (double) param->convertFrom0to1 (param->getDefaultValue()));
        slider->setName (param->getName (64));
        slider->setTooltip (spec.tip);
        slider->onValueChange = [this] { repaint(); };
        addAndMakeVisible (*slider);
        attachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (synth.apvts, spec.id, *slider));
        knobs.push_back (std::move (slider));
    }

    DragSlider* hp = nullptr;
    DragSlider* lp = nullptr;
    for (auto& k : knobs)
    {
        if (k->getName() == "Traveler High Pass")
            hp = k.get();
        if (k->getName() == "Traveler Low Pass")
            lp = k.get();
    }
    if (hp != nullptr && lp != nullptr)
    {
        hp->partner = lp;
        lp->partner = hp;
    }

    presets.setTooltip ("Factory programs and your saved presets. Loading one sets every control.");
    presets.onChange = [this]
    {
        if (updatingPreset)
            return;
        const int id = presets.getSelectedId();
        if (id >= 1 && id <= presetCount)
        {
            synth.loadFactoryPreset (id - 1);
            return;
        }
        if (id >= 1001)
        {
            const auto names = synth.getUserPresetNames();
            const int index = id - 1001;
            if (index >= 0 && index < names.size())
            {
                juce::String error;
                if (! synth.loadUserPresetNamed (names[index], error))
                {
                    showPresetMessage ("Could not load preset", error);
                    rebuildPresetMenu();
                }
            }
        }
    };
    addAndMakeVisible (presets);

    savePreset.setTooltip ("Save over the current user preset. Factory programs stay read-only, so this asks for a new name.");
    savePreset.onClick = [this] { saveCurrentPreset(); };
    addAndMakeVisible (savePreset);

    saveAsPreset.setTooltip ("Save the current knob settings as a named user preset.");
    saveAsPreset.onClick = [this]
    {
        promptSavePresetAs (synth.currentPresetIsUser() ? synth.getCurrentPresetName() : juce::String());
    };
    addAndMakeVisible (saveAsPreset);

    deletePreset.setTooltip ("Delete the current user preset. Factory programs cannot be deleted.");
    deletePreset.onClick = [this] { deleteCurrentPreset(); };
    addAndMakeVisible (deletePreset);

    filePreset.setTooltip ("Import or export a preset file, or open the user preset folder.");
    filePreset.onClick = [this] { showPresetFileMenu(); };
    addAndMakeVisible (filePreset);

    rebuildPresetMenu();

    gang.setClickingTogglesState (true);
    gang.setTooltip ("Hold both travelers. Dragging either slider moves the other by the same amount. Alt-drag does it for one gesture.");
    addAndMakeVisible (gang);

    keyboard.setAvailableRange (36, 84);
    keyboard.setScrollButtonsVisible (false);
    keyboard.setKeyPressBaseOctave (4);
    keyboard.setColour (juce::MidiKeyboardComponent::whiteNoteColourId, juce::Colour (0xfff4efe4));
    keyboard.setColour (juce::MidiKeyboardComponent::blackNoteColourId, juce::Colour (0xff1a1c1e));
    keyboard.setColour (juce::MidiKeyboardComponent::keySeparatorLineColourId, juce::Colour (0xff8d887e));
    keyboard.setColour (juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, juce::Colour (0x33c4a574));
    keyboard.setColour (juce::MidiKeyboardComponent::keyDownOverlayColourId, juce::Colour (0xffc4a574));
    keyboard.setColour (juce::MidiKeyboardComponent::shadowColourId, juce::Colours::transparentBlack);
    if (showKeys)
        addAndMakeVisible (keyboard);

    setResizable (true, true);
    setResizeLimits (960, showKeys ? 560 : 460, 1920, showKeys ? 1200 : 980);
    getConstrainer()->setFixedAspectRatio ((double) designW / (double) designH);
    setSize (designW, designH);
    startTimerHz (30);
}

Editor::~Editor()
{
    ++screenFitGeneration;
    setLookAndFeel (nullptr);
}

void Editor::parentHierarchyChanged()
{
    juce::AudioProcessorEditor::parentHierarchyChanged();
    if (isShowing())
        scheduleScreenFit();
}

void Editor::visibilityChanged()
{
    if (isShowing())
        scheduleScreenFit();
}

void Editor::scheduleScreenFit()
{
    const int generation = ++screenFitGeneration;
    screenFitDone = false;
    screenFitStableHits = 0;
    haveFitFrame = false;
    juce::Component::SafePointer<Editor> safe (this);

    // The host owns the floating wrapper and restores its saved screen
    // position around attachment, often just after the editor becomes
    // visible. These callbacks are one-shot and weak: they no-op if the
    // editor is already gone, and they stop once the window has settled
    // on-screen. They do not track later drags or resizes.
    static constexpr int delaysMs[] = { 40, 180, 420, 760 };
    for (int attempt = 0; attempt < 4; ++attempt)
    {
        const int delay = delaysMs[attempt];
        juce::Timer::callAfterDelay (delay, [safe, generation, attempt]
        {
            if (safe != nullptr)
                safe->applyScreenFit (attempt, generation);
        });
    }
}

namespace
{
an77::PxRect toPx (juce::Rectangle<int> r)
{
    return { r.getX(), r.getY(), r.getWidth(), r.getHeight() };
}

bool samePlace (an77::PxRect a, an77::PxRect b)
{
    return std::abs (a.x - b.x) <= 2 && std::abs (a.y - b.y) <= 2
        && std::abs (a.w - b.w) <= 2 && std::abs (a.h - b.h) <= 2;
}
} // namespace

void Editor::applyFittedContentSize (int w, int h)
{
    if (w < 1 || h < 1)
        return;

    if (auto* c = getConstrainer())
    {
        const int minW = c->getMinimumWidth();
        const int minH = c->getMinimumHeight();
        if ((minW > 0 && w < minW) || (minH > 0 && h < minH))
            c->setMinimumSize (minW > 0 ? juce::jmin (w, minW) : w,
                               minH > 0 ? juce::jmin (h, minH) : h);
    }

    if (getWidth() != w || getHeight() != h)
        setSize (w, h);
}

void Editor::applyScreenFit (int attempt, int generation)
{
    if (generation != screenFitGeneration || screenFitDone || ! isShowing())
        return;
    if (juce::ModifierKeys::currentModifiers.isAnyMouseButtonDown())
        return;

    const MeasuredWindow measured = measureTopLevelWindow (*this);
    if (! measured.valid || measured.handsOff)
        return;

    const bool settled = haveFitFrame && samePlace (toPx (measured.frame), toPx (lastFitFrame));
    lastFitFrame = measured.frame;
    haveFitFrame = true;
    constexpr int lastAttempt = 3;
    if (! settled && attempt < lastAttempt)
        return;

    auto& displays = juce::Desktop::getInstance().getDisplays();
    std::vector<WorkArea> areas;
    areas.reserve ((size_t) displays.displays.size());
    for (const auto& display : displays.displays)
    {
        const auto bounds = display.userBounds.toNearestInt();
        if (! bounds.isEmpty())
            areas.push_back (WorkArea { toPx (bounds), display.isMain });
    }
    if (areas.empty())
        return;

    WindowFitInput input;
    input.window = toPx (measured.frame);
    input.content = toPx (measured.content);
    input.areas = areas.data();
    input.areaCount = (int) areas.size();
    input.contentAspect = designH > 0 ? (double) designW / (double) designH : 2.0;
    input.minContentW = 960;
    input.minContentH = showKeys ? 560 : 460;
    input.maxContentW = 1920;
    input.maxContentH = showKeys ? 1200 : 980;
    if (auto* c = getConstrainer())
    {
        if (c->getMinimumWidth() > 0)
            input.minContentW = c->getMinimumWidth();
        if (c->getMinimumHeight() > 0)
            input.minContentH = c->getMinimumHeight();
        if (c->getMaximumWidth() > 0 && c->getMaximumWidth() < 100000)
            input.maxContentW = c->getMaximumWidth();
        if (c->getMaximumHeight() > 0 && c->getMaximumHeight() < 100000)
            input.maxContentH = c->getMaximumHeight();
    }
    const int chromeTop = measured.content.getY() - measured.frame.getY();
    input.titleBarHeight = chromeTop > 0 ? chromeTop : 22;
    input.allowMove = measured.dedicated;
    input.allowResize = ! measured.systemSized;
    if (! measured.dedicated)
    {
        // Embedded in the DAW's main window. Shrink the editor if it is
        // taller than the display, and do not use the DAW's surrounding
        // chrome as if it belonged to the plugin.
        input.window = input.content;
        input.titleBarHeight = 12;
        input.allowMove = false;
        input.allowResize = true;
    }

    WindowFit fit = fitWindowToWorkAreas (input);
    if (measured.dedicated && measured.systemSized && ! fit.titleReachable)
    {
        input.allowResize = true;
        fit = fitWindowToWorkAreas (input);
    }

    const bool wantResize = fit.resized
                         && (std::abs (fit.content.w - input.content.w) > 2
                             || std::abs (fit.content.h - input.content.h) > 2);
    const bool wantMove = measured.dedicated
                       && (std::abs (fit.window.x - input.window.x) > 2
                           || std::abs (fit.window.y - input.window.y) > 2
                           || std::abs (fit.window.w - input.window.w) > 2
                           || std::abs (fit.window.h - input.window.h) > 2);

    if (! wantResize && ! wantMove)
    {
        if (++screenFitStableHits >= 2)
            screenFitDone = true;
        return;
    }

    screenFitStableHits = 0;
    juce::Component::SafePointer<Editor> alive (this);
    if (wantResize)
        applyFittedContentSize (fit.content.w, fit.content.h);
    if (alive == nullptr)
        return;
    if (measured.dedicated && (wantMove || wantResize))
        moveTopLevelWindow (measured, { fit.window.x, fit.window.y, fit.window.w, fit.window.h });
}

void Editor::rebuildPresetMenu()
{
    synth.refreshUserPresets();
    updatingPreset = true;
    presets.clear (juce::dontSendNotification);
    presets.addSectionHeading ("Factory");
    for (int i = 0; i < presetCount; ++i)
        presets.addItem (presetName (i), i + 1);
    presets.addSeparator();
    presets.addSectionHeading ("User");
    const auto names = synth.getUserPresetNames();
    for (int i = 0; i < names.size(); ++i)
        presets.addItem (names[i], 1001 + i);
    syncPresetMenu();
    updatingPreset = false;
}

void Editor::syncPresetMenu()
{
    int id = 0;
    if (synth.currentPresetIsUser())
    {
        const auto names = synth.getUserPresetNames();
        const int index = names.indexOf (synth.getCurrentPresetName());
        if (index >= 0)
            id = 1001 + index;
    }
    else
    {
        id = synth.getCurrentProgram() + 1;
    }

    if (id > 0)
    {
        if (presets.getSelectedId() != id)
            presets.setSelectedId (id, juce::dontSendNotification);
    }
    else
    {
        presets.setText (synth.getCurrentPresetName(), juce::dontSendNotification);
    }

    deletePreset.setEnabled (synth.currentPresetIsUser());
}

void Editor::showPresetMessage (const juce::String& title, const juce::String& message)
{
    juce::AlertWindow::showMessageBoxAsync (juce::AlertWindow::WarningIcon, title, message, "OK", this);
}

void Editor::saveCurrentPreset()
{
    if (synth.currentPresetIsUser() && synth.getCurrentPresetName().isNotEmpty())
    {
        juce::String error;
        if (! synth.saveUserPresetNamed (synth.getCurrentPresetName(), error))
            showPresetMessage ("Could not save preset", error);
        else
            rebuildPresetMenu();
        return;
    }
    promptSavePresetAs ({});
}

void Editor::promptSavePresetAs (const juce::String& suggested)
{
    auto* window = new juce::AlertWindow ("Save Preset",
                                          "Name this sound. It is stored with your other Analog770 presets.",
                                          juce::AlertWindow::NoIcon);
    window->setLookAndFeel (look.get());
    window->addTextEditor ("name", suggested, "Preset name");
    window->addButton ("Save", 1, juce::KeyPress (juce::KeyPress::returnKey));
    window->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    window->enterModalState (true, juce::ModalCallbackFunction::create ([this, window] (int result)
    {
        const juce::String typed = window->getTextEditorContents ("name");
        window->setLookAndFeel (nullptr);
        if (result != 1)
            return;

        const juce::String clean = sanitizePresetName (typed.toStdString());
        if (clean.isEmpty())
        {
            showPresetMessage ("Could not save preset", "Give the preset a name using letters or numbers.");
            return;
        }
        if (isFactoryPresetName (clean.toStdString()))
        {
            showPresetMessage ("Could not save preset", "Factory programs cannot be overwritten. Choose another name.");
            return;
        }

        auto finishSave = [this, clean]
        {
            juce::String error;
            if (! synth.saveUserPresetNamed (clean, error))
                showPresetMessage ("Could not save preset", error);
            else
                rebuildPresetMenu();
        };

        const auto existing = synth.getUserPresetNames();
        bool duplicate = false;
        for (const auto& name : existing)
            if (name.equalsIgnoreCase (clean))
                duplicate = true;

        if (duplicate && ! (synth.currentPresetIsUser() && synth.getCurrentPresetName().equalsIgnoreCase (clean)))
        {
            dialog = juce::AlertWindow::showScopedAsync (
                juce::MessageBoxOptions()
                    .withIconType (juce::MessageBoxIconType::QuestionIcon)
                    .withTitle ("Replace preset?")
                    .withMessage ("A user preset named \"" + clean + "\" already exists. Replace it?")
                    .withButton ("Replace", 1)
                    .withButton ("Cancel", 0)
                    .withAssociatedComponent (this),
                [finishSave] (int ok)
                {
                    if (ok == 1)
                        finishSave();
                });
            return;
        }
        finishSave();
    }), true);
}

void Editor::deleteCurrentPreset()
{
    if (! synth.currentPresetIsUser())
    {
        showPresetMessage ("Factory program", "Factory programs stay read-only and cannot be deleted.");
        return;
    }

    const juce::String name = synth.getCurrentPresetName();
    dialog = juce::AlertWindow::showScopedAsync (
        juce::MessageBoxOptions()
            .withIconType (juce::MessageBoxIconType::WarningIcon)
            .withTitle ("Delete preset?")
            .withMessage ("Delete the user preset \"" + name + "\"?")
            .withButton ("Delete", 1)
            .withButton ("Cancel", 0)
            .withAssociatedComponent (this),
        [this, name] (int ok)
        {
            if (ok != 1)
                return;
            juce::String error;
            if (! synth.deleteUserPresetNamed (name, error))
                showPresetMessage ("Could not delete preset", error);
            rebuildPresetMenu();
        });
}

void Editor::showPresetFileMenu()
{
    juce::PopupMenu menu;
    menu.addItem (1, "Import Preset...");
    menu.addItem (2, "Export Preset...");
    menu.addSeparator();
    menu.addItem (3, "Show Preset Folder");
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&filePreset),
                        [this] (int result)
                        {
                            if (result == 1)
                                importPresetFile();
                            else if (result == 2)
                                exportPresetFile();
                            else if (result == 3)
                            {
                                auto dir = synth.getUserPresetDirectory();
                                dir.createDirectory();
                                dir.revealToUser();
                            }
                        });
}

void Editor::importPresetFile()
{
    chooser = std::make_unique<juce::FileChooser> ("Import Analog770 preset",
                                                   synth.getUserPresetDirectory(),
                                                   "*.an77");
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                          [this] (const juce::FileChooser& fc)
                          {
                              const auto file = fc.getResult();
                              if (file == juce::File())
                                  return;
                              juce::String error;
                              if (! synth.importUserPresetFile (file, error))
                                  showPresetMessage ("Could not import preset", error);
                              rebuildPresetMenu();
                          });
}

void Editor::exportPresetFile()
{
    const juce::String suggested = sanitizePresetName (synth.getCurrentPresetName().toStdString());
    chooser = std::make_unique<juce::FileChooser> ("Export Analog770 preset",
                                                   synth.getUserPresetDirectory().getChildFile (
                                                       (suggested.isNotEmpty() ? suggested : juce::String ("Analog770 Preset")) + ".an77"),
                                                   "*.an77");
    chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                              | juce::FileBrowserComponent::warnAboutOverwriting,
                          [this] (const juce::FileChooser& fc)
                          {
                              const auto file = fc.getResult();
                              if (file == juce::File())
                                  return;
                              juce::String error;
                              if (! synth.exportCurrentPresetFile (file, error))
                                  showPresetMessage ("Could not export preset", error);
                          });
}

void Editor::timerCallback()
{
    syncPresetMenu();
    repaint();
}

void Editor::paint (juce::Graphics& g)
{
    const float s = (float) getWidth() / (float) kDesignW;
    g.addTransform (juce::AffineTransform::scale (s));

    g.fillAll (juce::Colour (0xff3b2416));
    juce::Random grain (7);
    for (int x = 0; x < 20; ++x)
    {
        const float shade = 0.75f + 0.25f * std::sin (x * 0.7f);
        g.setColour (juce::Colour (0xff4a2d1b).interpolatedWith (juce::Colour (0xff2a160e), shade));
        g.fillRect ((float) x, 0.f, 1.f, (float) kDesignH);
        g.fillRect ((float) kDesignW - 20.f + (float) x, 0.f, 1.f, (float) kDesignH);
    }
    juce::ignoreUnused (grain);

    auto panel = juce::Rectangle<float> (20.f, 14.f, (float) kDesignW - 40.f, (float) kDesignH - 28.f);
    juce::ColourGradient face (juce::Colour (0xff2a2e32), 0.f, 14.f, juce::Colour (0xff121416), 0.f, (float) kDesignH, false);
    g.setGradientFill (face);
    g.fillRect (panel);
    g.setColour (juce::Colour (0xff6a6660));
    g.drawRect (panel, 2.f);

    screw (g, 28.f, 22.f);
    screw (g, (float) kDesignW - 50.f, 22.f);
    screw (g, 28.f, (float) kDesignH - 42.f);
    screw (g, (float) kDesignW - 50.f, (float) kDesignH - 42.f);

    g.setColour (juce::Colour (0xfff3efe6));
    g.setFont (juce::Font (juce::FontOptions (28.f)).boldened());
    g.drawText ("AN-77", 40.f, 26.f, 180.f, 32.f, juce::Justification::centredLeft);
    g.setFont (juce::Font (juce::FontOptions (11.f)));
    g.setColour (juce::Colour (0xffb7b2a8));
    g.drawText ("MONOPHONIC SYNTHESIZER", 168.f, 34.f, 260.f, 16.f, juce::Justification::centredLeft);

    section (g, { 36.f, 78.f, 130.f, 168.f }, "LFO");
    section (g, { 174.f, 78.f, 292.f, 168.f }, "VCO I");
    section (g, { 474.f, 78.f, 180.f, 168.f }, "MIXER");
    section (g, { 662.f, 78.f, 340.f, 168.f }, "VCO II");
    section (g, { 1010.f, 78.f, 230.f, 168.f }, "OUTPUT");

    section (g, { 36.f, 262.f, 130.f, 230.f }, "PORTAMENTO");
    section (g, { 174.f, 262.f, 400.f, 230.f }, "TRAVELER");
    section (g, { 584.f, 262.f, 370.f, 230.f }, "ENVELOPE");
    section (g, { 964.f, 262.f, 276.f, 230.f }, "MODULATOR");
    section (g, { 36.f, 508.f, 1204.f, 110.f }, "PLAY");

    g.setColour (juce::Colour (0xff8a867e));
    g.setFont (juce::Font (juce::FontOptions (10.f)));

    const float glow = juce::jlimit (0.f, 1.f, synth.lamp() * 3.f);
    g.setColour (juce::Colour (0xff14301c).interpolatedWith (juce::Colour (0xff5dff8a), 0.35f + 0.65f * glow));
    g.fillEllipse (1168.f, 118.f, 16.f, 16.f);
    g.setColour (juce::Colour (0xffd9d4c8));
    g.drawEllipse (1168.f, 118.f, 16.f, 16.f, 1.2f);
    g.setFont (juce::Font (juce::FontOptions (9.f)));
    g.drawText ("SIGNAL", 1148.f, 138.f, 56.f, 12.f, juce::Justification::centred);

    g.setColour (juce::Colour (0xffd7d2c8));
    g.setFont (juce::Font (juce::FontOptions (10.f)).boldened());
    for (auto& k : knobs)
    {
        auto b = k->getBounds().toFloat() / s;
        if (k->kind == DragSlider::Kind::horizontal)
        {
            g.drawText (k->caption, b.getX(), b.getY() - 14.f, b.getWidth(), 12.f, juce::Justification::centredLeft);
            g.setColour (juce::Colour (0xff8a867e));
            g.setFont (juce::Font (juce::FontOptions (10.f)));
            for (int i = 0; i <= 10; ++i)
            {
                const float x = b.getX() + b.getWidth() * (float) i / 10.f;
                g.drawText (juce::String (i), x - 8.f, b.getBottom() + 1.f, 16.f, 11.f, juce::Justification::centred);
            }
            g.setColour (juce::Colour (0xffd7d2c8));
            g.setFont (juce::Font (juce::FontOptions (10.f)).boldened());
            continue;
        }
        const float labelY = b.getBottom() + 1.f;
        g.drawText (k->caption, b.getX() - 18.f, labelY, b.getWidth() + 36.f, 12.f, juce::Justification::centred);
        if (k->showValue)
        {
            g.setColour (juce::Colour (0xfff3efe6));
            g.drawText (k->getTextFromValue (k->getValue()), b.getX() - 28.f, labelY + 12.f, b.getWidth() + 56.f, 12.f, juce::Justification::centred);
            g.setColour (juce::Colour (0xffd7d2c8));
        }
    }

    if (showKeys)
    {
        g.setColour (juce::Colour (0xff1a120e));
        g.fillRect (0.f, (float) kDesignH, (float) kDesignW, (float) kKeyH);
    }
}

void Editor::resized()
{
    const float s = (float) getWidth() / (float) kDesignW;
    for (auto& k : knobs)
        k->setBounds (juce::roundToInt (k->dx * s), juce::roundToInt (k->dy * s),
                      juce::roundToInt (k->dw * s), juce::roundToInt (k->dh * s));

    presets.setBounds (juce::roundToInt (548 * s), juce::roundToInt (28 * s),
                       juce::roundToInt (248 * s), juce::roundToInt (26 * s));
    savePreset.setBounds (juce::roundToInt (802 * s), juce::roundToInt (28 * s),
                          juce::roundToInt (52 * s), juce::roundToInt (26 * s));
    saveAsPreset.setBounds (juce::roundToInt (858 * s), juce::roundToInt (28 * s),
                            juce::roundToInt (70 * s), juce::roundToInt (26 * s));
    deletePreset.setBounds (juce::roundToInt (932 * s), juce::roundToInt (28 * s),
                            juce::roundToInt (46 * s), juce::roundToInt (26 * s));
    filePreset.setBounds (juce::roundToInt (982 * s), juce::roundToInt (28 * s),
                          juce::roundToInt (50 * s), juce::roundToInt (26 * s));
    gang.setBounds (juce::roundToInt (512 * s), juce::roundToInt (294 * s),
                    juce::roundToInt (52 * s), juce::roundToInt (24 * s));

    if (showKeys)
    {
        keyboard.setBounds (0, juce::roundToInt ((float) kDesignH * s), getWidth(), getHeight() - juce::roundToInt ((float) kDesignH * s));
        keyboard.setKeyWidth ((float) getWidth() / 29.5f);
    }
}

} // namespace an77
