#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace an77
{

// Panel values match the hardware ranges. Discrete controls are integer indices.
struct Params
{
    float vco1Pitch = 0.f;     // semitones, -5..+5
    int vco1Octave = 2;        // 0=2' 1=4' 2=8' 3=16' 4=32' 5=64'
    int vco1Wave = 0;          // triangle square saw pulse pwm chorus external
    float vco2Fine = 0.f;      // semitones, -5..+5
    float vco2Coarse = 0.f;    // semitones, -12..+36 (16' .. 1')
    int vco2Mode = 0;          // saw ring1 ring2 scale pink white
    float mixer = 0.f;         // 0 = VCO 1, 10 = VCO 2
    float level = 8.f;         // pre-filter level 0..10
    float lfoSpeed = 3.f;      // 0..10
    float travelerHP = 0.f;    // 0..10, 0 = open
    float travelerLP = 10.f;   // 0..10, 10 = open
    int bright = 0;            // 0 off, 1 mild (manual position 2), 2 strong (position 1)
    int filterLfo = 0;         // 0 off, 1 shallow, 2 deep
    int expandLP = 0;          // 0 off, 1 normal, 2 reverse
    int expandHP = 0;
    float attack = 0.f;        // 0..10
    float singing = 8.f;       // 0..10 sustain level
    int egRange = 1;           // 0 x0.5, 1 x1, 2 x10
    int egMode = 1;            // 0 percussion, 1 sustain, 2 hold
    int sustainTime = 0;       // 0 x1, 1 x10, 2 x100
    int trigger = 0;           // 0 key, 1 lfo, 2 remote
    float portamento = 0.f;    // 0..10
    int portMode = 1;          // 0 fixed, 1 off, 2 control
    int bendDir = 1;           // 0 down, 1 off, 2 up
    float bendDelay = 2.f;     // 0..10
    float bendSpeed = 5.f;     // 0..10
    int vibratoMode = 0;       // 0 off, 1 normal, 2 delay
    float vibratoDepth = 3.f;  // 0..10
    float vibratoSpeed = 4.f;  // 0..10
    float volume = 7.f;        // 0..10
    float age = 2.f;           // 0..10 drift / tolerance
    float velocity = 0.f;      // 0..10, 0 = ignore velocity
    float bendRange = 2.f;     // semitones, MIDI wheel
    float keyTrack = 0.f;      // 0..10, extension, hardware does not track
    float pulseWidth = 0.22f;  // 0.05..0.95
    int notePriority = 0;      // 0 last, 1 low
    int legato = 1;            // 1 = single trigger
};

inline int clampIndex (int v, int hi)
{
    return std::clamp (v, 0, hi);
}

inline const char* octaveName (int i)
{
    static const char* n[] = { "2'", "4'", "8'", "16'", "32'", "64'" };
    return n[clampIndex (i, 5)];
}

inline int octaveSemitones (int i)
{
    static const int n[] = { 24, 12, 0, -12, -24, -36 };
    return n[clampIndex (i, 5)];
}

inline const char* vco1WaveName (int i)
{
    static const char* n[] = { "Triangle", "Square", "Saw", "Pulse", "PWM", "Chorus", "External" };
    return n[clampIndex (i, 6)];
}

inline const char* vco2ModeName (int i)
{
    static const char* n[] = { "Saw", "Ring 1", "Ring 2", "Scale Noise", "Pink", "White" };
    return n[clampIndex (i, 5)];
}

inline const char* brightName (int i)
{
    static const char* n[] = { "Off", "Mild", "Strong" };
    return n[clampIndex (i, 2)];
}

inline const char* depthName (int i)
{
    static const char* n[] = { "Off", "Shallow", "Deep" };
    return n[clampIndex (i, 2)];
}

inline const char* expandName (int i)
{
    static const char* n[] = { "Off", "Normal", "Reverse" };
    return n[clampIndex (i, 2)];
}

inline const char* rangeName (int i)
{
    static const char* n[] = { "x0.5", "x1", "x10" };
    return n[clampIndex (i, 2)];
}

inline const char* egModeName (int i)
{
    static const char* n[] = { "Percussion", "Sustain", "Hold" };
    return n[clampIndex (i, 2)];
}

inline const char* sustainName (int i)
{
    static const char* n[] = { "x1", "x10", "x100" };
    return n[clampIndex (i, 2)];
}

inline const char* triggerName (int i)
{
    static const char* n[] = { "Key", "LFO", "Remote" };
    return n[clampIndex (i, 2)];
}

inline const char* portModeName (int i)
{
    static const char* n[] = { "Fixed", "Off", "Control" };
    return n[clampIndex (i, 2)];
}

inline const char* bendDirName (int i)
{
    static const char* n[] = { "Down", "Off", "Up" };
    return n[clampIndex (i, 2)];
}

inline const char* vibratoModeName (int i)
{
    static const char* n[] = { "Off", "Normal", "Delay" };
    return n[clampIndex (i, 2)];
}

inline const char* priorityName (int i)
{
    static const char* n[] = { "Last", "Low" };
    return n[clampIndex (i, 1)];
}

inline const char* onOffName (int i)
{
    return i != 0 ? "On" : "Off";
}

constexpr int presetCount = 16;

const char* presetName (int index);
Params preset (int index);

} // namespace an77
