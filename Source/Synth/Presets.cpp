#include "Params.h"

namespace an77
{
namespace
{
Params base()
{
    return {};
}
} // namespace

const char* presetName (int index)
{
    static const char* names[] = {
        "Manual Organ",
        "Forgetting How",
        "Forgetting Hook",
        "Forgetting Bass",
        "Buzzy Lead",
        "Soft Reed",
        "Open Fifth",
        "Sub Bass",
        "Rubber Bass",
        "Bell Third",
        "Gong Fifth",
        "Fixed Clang",
        "Traveler Sweep",
        "Mandolin Repeat",
        "Slow Chorus",
        "Scale Wind",
        "Forgetting How 2"
    };
    if (index < 0 || index >= presetCount)
        return "";
    return names[index];
}

Params preset (int index)
{
    Params p = base();
    switch (index)
    {
        case 0: // the manual's power-on organ: triangle, filters open, sustain
            break;

        case 1: // nasal, slightly drifted saw lead
            p.vco1Wave = 2;
            p.vco2Fine = 0.16f;
            p.mixer = 3.4f;
            p.travelerHP = 3.3f;
            p.travelerLP = 6.3f;
            p.bright = 1;
            p.attack = 0.6f;
            p.singing = 7.4f;
            p.portMode = 2;
            p.portamento = 2.4f;
            p.age = 4.6f;
            p.vibratoMode = 2;
            p.vibratoDepth = 2.4f;
            p.vibratoSpeed = 4.2f;
            p.level = 8.2f;
            break;

        case 2:
            p.vco1Octave = 1;
            p.vco1Wave = 4;
            p.pulseWidth = 0.38f;
            p.vco2Fine = 0.08f;
            p.mixer = 1.8f;
            p.travelerHP = 2.6f;
            p.travelerLP = 7.4f;
            p.bright = 1;
            p.attack = 0.2f;
            p.singing = 7.f;
            p.portMode = 2;
            p.portamento = 1.6f;
            p.age = 3.8f;
            p.lfoSpeed = 3.4f;
            break;

        case 3:
            p.vco1Octave = 3;
            p.vco1Wave = 2;
            p.travelerHP = 0.4f;
            p.travelerLP = 4.3f;
            p.bright = 1;
            p.singing = 6.5f;
            p.attack = 0.f;
            p.age = 3.2f;
            p.portMode = 2;
            p.portamento = 1.2f;
            p.level = 8.5f;
            break;

        case 4:
            p.vco1Wave = 2;
            p.travelerHP = 1.1f;
            p.travelerLP = 6.6f;
            p.bright = 2;
            p.singing = 8.f;
            p.vibratoMode = 2;
            p.vibratoDepth = 3.6f;
            p.vibratoSpeed = 5.1f;
            p.age = 2.8f;
            p.portMode = 2;
            p.portamento = 1.8f;
            break;

        case 5:
            p.vco1Wave = 3;
            p.pulseWidth = 0.18f;
            p.travelerHP = 2.4f;
            p.travelerLP = 7.6f;
            p.attack = 1.6f;
            p.singing = 6.2f;
            p.sustainTime = 1;
            p.age = 2.2f;
            break;

        case 6:
            p.vco1Wave = 2;
            p.vco2Coarse = 7.f;
            p.mixer = 4.6f;
            p.travelerHP = 0.3f;
            p.travelerLP = 7.2f;
            p.bright = 1;
            p.singing = 8.f;
            p.portMode = 2;
            p.portamento = 2.f;
            p.age = 2.4f;
            break;

        case 7:
            p.vco1Octave = 4;
            p.vco1Wave = 2;
            p.travelerLP = 3.1f;
            p.travelerHP = 0.f;
            p.singing = 9.f;
            p.egMode = 2;
            p.level = 9.f;
            p.volume = 7.5f;
            p.age = 1.6f;
            break;

        case 8:
            p.vco1Octave = 3;
            p.vco1Wave = 2;
            p.expandLP = 1;
            p.egMode = 0;
            p.singing = 6.f;
            p.sustainTime = 0;
            p.travelerLP = 5.4f;
            p.bright = 1;
            p.attack = 0.f;
            p.age = 2.f;
            break;

        case 9:
            p.vco1Wave = 0;
            p.vco2Mode = 1;
            p.vco2Coarse = 4.f;
            p.mixer = 7.6f;
            p.egMode = 0;
            p.singing = 7.5f;
            p.sustainTime = 1;
            p.travelerHP = 1.4f;
            p.travelerLP = 8.2f;
            p.attack = 0.f;
            p.age = 1.5f;
            break;

        case 10:
            p.vco1Wave = 2;
            p.vco2Mode = 1;
            p.vco2Coarse = 7.f;
            p.mixer = 8.2f;
            p.egMode = 0;
            p.singing = 8.f;
            p.sustainTime = 2;
            p.travelerHP = 2.7f;
            p.travelerLP = 5.6f;
            p.bright = 1;
            p.age = 2.f;
            break;

        case 11:
            p.vco1Wave = 2;
            p.vco2Mode = 2;
            p.vco2Coarse = 6.f;
            p.mixer = 8.4f;
            p.egMode = 0;
            p.singing = 6.4f;
            p.sustainTime = 1;
            p.travelerHP = 2.1f;
            p.travelerLP = 8.4f;
            p.bright = 1;
            p.age = 3.4f;
            break;

        case 12:
            p.vco1Wave = 2;
            p.travelerHP = 5.f;
            p.travelerLP = 5.2f;
            p.filterLfo = 2;
            p.lfoSpeed = 3.6f;
            p.bright = 2;
            p.singing = 8.f;
            p.attack = 0.8f;
            p.egMode = 2;
            p.age = 2.f;
            break;

        case 13:
            p.vco1Wave = 0;
            p.trigger = 1;
            p.egMode = 0;
            p.singing = 2.2f;
            p.sustainTime = 0;
            p.lfoSpeed = 6.3f;
            p.travelerHP = 0.6f;
            p.travelerLP = 7.8f;
            p.attack = 0.f;
            p.age = 1.2f;
            break;

        case 14:
            p.vco1Wave = 5;
            p.lfoSpeed = 2.6f;
            p.vco2Fine = 0.1f;
            p.mixer = 2.6f;
            p.travelerHP = 0.8f;
            p.travelerLP = 6.9f;
            p.singing = 8.f;
            p.age = 3.f;
            p.bright = 1;
            break;

        case 15:
            p.vco2Mode = 3;
            p.mixer = 10.f;
            p.vco2Coarse = 0.f;
            p.travelerHP = 3.6f;
            p.travelerLP = 7.1f;
            p.attack = 3.8f;
            p.singing = 7.f;
            p.egMode = 2;
            p.sustainTime = 1;
            p.age = 5.f;
            p.level = 8.5f;
            break;

        case 16: // Forgetting How 2: Don's tweaked panel, original Forgetting How left unchanged
            p.vco1Pitch = 0.f;
            p.vco1Octave = 2;
            p.vco1Wave = 2;
            p.vco2Fine = 0.24f;
            p.vco2Coarse = 35.1f;
            p.vco2Mode = 0;
            p.mixer = 5.3f;
            p.level = 8.1f;
            p.lfoSpeed = 2.9f;
            p.travelerHP = 3.3f;
            p.travelerLP = 6.1f;
            p.bright = 1;
            p.filterLfo = 0;
            p.expandLP = 0;
            p.expandHP = 0;
            p.attack = 1.0f;
            p.singing = 9.6f;
            p.egRange = 1;
            p.egMode = 1;
            p.sustainTime = 1;
            p.trigger = 0;
            p.portamento = 5.0f;
            p.portMode = 2;
            p.bendDir = 1;
            p.bendDelay = 2.0f;
            p.bendSpeed = 5.2f;
            p.vibratoMode = 1;
            p.vibratoDepth = 9.6f;
            p.vibratoSpeed = 4.8f;
            p.volume = 6.9f;
            p.age = 4.7f;
            p.velocity = 0.f;
            p.bendRange = 2.1f;
            p.keyTrack = 0.f;
            p.pulseWidth = 0.73f;
            p.notePriority = 0;
            p.legato = 1;
            break;

        default:
            break;
    }
    return p;
}

} // namespace an77
