#include "Engine.h"

#include <cmath>

namespace an77
{
namespace
{
constexpr float pi = 3.14159265358979323846f;
constexpr float twoPi = 6.28318530717958647692f;

float mtof (float note)
{
    note = std::clamp (note, -36.f, 148.f);
    return 440.f * std::pow (2.f, (note - 69.f) / 12.f);
}

float polyblep (float t, float dt)
{
    if (dt <= 1.0e-5f || dt >= 0.5f)
        return 0.f;
    if (t < dt)
    {
        t /= dt;
        return t + t - t * t - 1.f;
    }
    if (t > 1.f - dt)
    {
        t = (t - 1.f) / dt;
        return t * t + t + t + 1.f;
    }
    return 0.f;
}

float sliderHz (float slider, float lo, float hi)
{
    const float t = std::clamp (slider / 10.f, -0.35f, 1.15f);
    return lo * std::pow (hi / lo, t);
}

float coefFor (double sr, float seconds)
{
    seconds = std::max (0.0001f, seconds);
    return 1.f - std::exp (-1.f / (seconds * (float) sr));
}
} // namespace

void Engine::prepare (double sampleRate)
{
    sr = sampleRate > 1000.0 ? sampleRate : 44100.0;
    cFast = coefFor (sr, 0.004f);
    cMed = coefFor (sr, 0.010f);
    cSlow = coefFor (sr, 0.018f);
    meterDecay = std::pow (0.5f, 1.f / (0.18f * (float) sr));
    reset();
}

void Engine::reset()
{
    clearNotes();
    soundingNote = -1;
    soundingVel = 1.f;
    gate = false;
    pedal = false;
    stage = Stage::Idle;
    env = 0.f;
    fastRelease = false;
    cv = 60.f;
    noteTarget = 60.f;
    phase1 = 0.13;
    phase2 = 0.71;
    tri1 = triDcX = triDcY = 0.f;
    lfoPhase = 0.f;
    vibPhase = 0.37f;
    vibDelaySec = 0.f;
    vibFade = 0.f;
    bendClock = 0.f;
    bendSemis = 0.f;
    ic1hp = ic2hp = bpHp = 0.f;
    ic1lp = ic2lp = bpLp = 0.f;
    ic1sc = ic2sc = bpSc = 0.f;
    pk0 = pk1 = pk2 = 0.f;
    dcX = dcY = ringDcX = ringDcY = 0.f;
    rng = 0xA770u;
    driftTick = 0;
    d1 = d2 = dF = 0.f;
    breathTouched = false;
    targetBend = 0.f;
    targetMod = 0.f;
    targetBreath = 0.f;
    triggers = 0;
    orderCounter = 1;
    sm = {};
    sm.vco1Pitch = target.vco1Pitch;
    sm.vco2Fine = target.vco2Fine;
    sm.vco2Coarse = target.vco2Coarse;
    sm.mixer = target.mixer;
    sm.level = target.level;
    sm.lfoSpeed = target.lfoSpeed;
    sm.travelerHP = target.travelerHP;
    sm.travelerLP = target.travelerLP;
    sm.attack = target.attack;
    sm.singing = target.singing;
    sm.portamento = target.portamento;
    sm.bendDelay = target.bendDelay;
    sm.bendSpeed = target.bendSpeed;
    sm.vibratoDepth = target.vibratoDepth;
    sm.vibratoSpeed = target.vibratoSpeed;
    sm.volume = target.volume;
    sm.age = target.age;
    sm.velocity = target.velocity;
    sm.bendRange = target.bendRange;
    sm.keyTrack = target.keyTrack;
    sm.pulseWidth = target.pulseWidth;
    sm.q = 0.72f;
    meterState = 0.f;
    meterLevel.store (0.f, std::memory_order_relaxed);
}

void Engine::setParams (const Params& p)
{
    target = p;
    target.vco1Octave = clampIndex (p.vco1Octave, 5);
    target.vco1Wave = clampIndex (p.vco1Wave, 6);
    target.vco2Mode = clampIndex (p.vco2Mode, 5);
    target.bright = clampIndex (p.bright, 2);
    target.filterLfo = clampIndex (p.filterLfo, 2);
    target.expandLP = clampIndex (p.expandLP, 2);
    target.expandHP = clampIndex (p.expandHP, 2);
    target.egRange = clampIndex (p.egRange, 2);
    target.egMode = clampIndex (p.egMode, 2);
    target.sustainTime = clampIndex (p.sustainTime, 2);
    target.trigger = clampIndex (p.trigger, 2);
    target.portMode = clampIndex (p.portMode, 2);
    target.bendDir = clampIndex (p.bendDir, 2);
    target.vibratoMode = clampIndex (p.vibratoMode, 2);
    target.notePriority = clampIndex (p.notePriority, 1);
    target.legato = p.legato != 0 ? 1 : 0;
}

void Engine::snap()
{
    sm.vco1Pitch = target.vco1Pitch;
    sm.vco2Fine = target.vco2Fine;
    sm.vco2Coarse = target.vco2Coarse;
    sm.mixer = target.mixer;
    sm.level = target.level;
    sm.lfoSpeed = target.lfoSpeed;
    sm.travelerHP = target.travelerHP;
    sm.travelerLP = target.travelerLP;
    sm.attack = target.attack;
    sm.singing = target.singing;
    sm.portamento = target.portamento;
    sm.bendDelay = target.bendDelay;
    sm.bendSpeed = target.bendSpeed;
    sm.vibratoDepth = target.vibratoDepth;
    sm.vibratoSpeed = target.vibratoSpeed;
    sm.volume = target.volume;
    sm.age = target.age;
    sm.velocity = target.velocity;
    sm.bendRange = target.bendRange;
    sm.keyTrack = target.keyTrack;
    sm.pulseWidth = target.pulseWidth;
}

float Engine::toward (float current, float targetValue, float coef)
{
    const float next = current + (targetValue - current) * coef;
    return std::abs (targetValue - next) < 1.0e-6f ? targetValue : next;
}

float Engine::white()
{
    rng = rng * 1664525u + 1013904223u;
    return ((int) ((rng >> 8) & 0xFFFFFF) / float (0x7FFFFF)) - 1.f;
}

float Engine::pink()
{
    const float w = white();
    pk0 = 0.99765f * pk0 + w * 0.0990460f;
    pk1 = 0.96300f * pk1 + w * 0.2965164f;
    pk2 = 0.57000f * pk2 + w * 1.0526913f;
    return (pk0 + pk1 + pk2 + w * 0.1848f) * 0.22f;
}

float Engine::oscSaw (double& phase, float hz)
{
    const float dt = std::clamp (hz / (float) sr, 0.f, 0.45f);
    const float t = (float) phase;
    float y = 2.f * t - 1.f;
    y -= polyblep (t, dt);
    phase += (double) dt;
    while (phase >= 1.0)
        phase -= 1.0;
    return y;
}

float Engine::oscPulse (double& phase, float hz, float width)
{
    const float dt = std::clamp (hz / (float) sr, 0.f, 0.45f);
    width = std::clamp (width, 0.05f, 0.95f);
    const float t = (float) phase;
    float y = t < width ? 1.f : -1.f;
    y += polyblep (t, dt);
    float t2 = t - width;
    if (t2 < 0.f)
        t2 += 1.f;
    y -= polyblep (t2, dt);
    phase += (double) dt;
    while (phase >= 1.0)
        phase -= 1.0;
    return y;
}

float Engine::oscTri (float hz)
{
    const float sq = oscPulse (phase1, hz, 0.5f);
    const float dt = std::clamp (hz / (float) sr, 1.0e-5f, 0.45f);
    tri1 += sq * 4.f * dt;
    if (tri1 > 8.f || tri1 < -8.f)
        tri1 = 0.f;
    const float r = 1.f - coefFor (sr, 0.02f);
    const float y = tri1 - triDcX + r * triDcY;
    triDcX = tri1;
    triDcY = y;
    return y;
}

float Engine::svf (float x, float fc, float q, int mode, float& ic1, float& ic2, float& lastBp)
{
    fc = std::clamp (fc, 12.f, (float) sr * 0.45f);
    q = std::clamp (q, 0.45f, 6.f);
    x = std::tanh (1.35f * x);
    const float g = std::tan (pi * fc / (float) sr);
    // Resonance collapses as the bandpass grows, so Bright growls instead of whistling.
    const float k = (1.f / q) * (1.f + 3.2f * std::min (1.f, std::abs (lastBp)));
    const float a1 = 1.f / (1.f + g * (g + k));
    const float a2 = g * a1;
    const float a3 = g * a2;
    const float v3 = x - ic2;
    const float v1 = a1 * ic1 + a2 * v3;
    const float v2 = ic2 + a2 * ic1 + a3 * v3;
    ic1 = 2.f * v1 - ic1;
    ic2 = 2.f * v2 - ic2;
    if (std::abs (ic1) < 1.0e-15f)
        ic1 = 0.f;
    if (std::abs (ic2) < 1.0e-15f)
        ic2 = 0.f;
    lastBp = v1;
    const float hp = x - k * v1 - v2;
    float y = mode == 1 ? hp : mode == 2 ? v1 : v2;
    if (! std::isfinite (y) || ! std::isfinite (ic1) || ! std::isfinite (ic2))
    {
        ic1 = ic2 = lastBp = 0.f;
        return 0.f;
    }
    return std::tanh (y);
}

void Engine::clearNotes()
{
    for (auto& h : held)
        h = {};
}

int Engine::pickNote() const
{
    int best = -1;
    int bestOrder = -1;
    int bestNote = 128;
    for (const auto& h : held)
    {
        if (! h.used)
            continue;
        if (! h.key && ! (h.sus && pedal))
            continue;
        if (target.notePriority == 1)
        {
            if (h.note < bestNote)
            {
                bestNote = h.note;
                best = h.note;
            }
        }
        else if (h.order >= bestOrder)
        {
            bestOrder = h.order;
            best = h.note;
        }
    }
    return best;
}

void Engine::trigger()
{
    stage = Stage::Attack;
    fastRelease = false;
    ++triggers;
    bendClock = 0.f;
    bendSemis = 0.f;
    vibDelaySec = 0.f;
    if (target.vibratoMode != 2)
        vibFade = target.vibratoMode == 1 ? 1.f : 0.f;
    else
        vibFade = 0.f;
}

void Engine::release()
{
    if (target.egMode == 0)
        return; // percussion ignores key-off
    if (stage == Stage::Idle)
        return;
    stage = Stage::Release;
    fastRelease = false;
}

void Engine::selectNote (bool causedByNoteOn, int struckNote, bool struckWasHeld)
{
    const int next = pickNote();
    const bool was = gate;
    if (next < 0)
    {
        gate = false;
        soundingNote = -1;
        release();
        return;
    }
    noteTarget = (float) next;
    for (const auto& h : held)
        if (h.used && h.note == next)
            soundingVel = h.vel;
    soundingNote = next;
    gate = true;
    const bool percussion = target.egMode == 0;
    const bool legato = target.legato != 0;
    const bool retrigger = ! was || ! legato || percussion || (causedByNoteOn && struckWasHeld && struckNote == next);
    if (retrigger)
        trigger();
}

void Engine::noteOn (int note, float velocity)
{
    if (note < 0 || note > 127)
        return;
    if (velocity <= 0.f)
    {
        noteOff (note);
        return;
    }
    velocity = std::clamp (velocity, 0.f, 1.f);
    bool wasHeld = false;
    Held* slot = nullptr;
    for (auto& h : held)
    {
        if (h.used && h.note == note)
        {
            slot = &h;
            wasHeld = h.key || (h.sus && pedal);
            break;
        }
    }
    if (slot == nullptr)
    {
        for (auto& h : held)
        {
            if (! h.used)
            {
                slot = &h;
                break;
            }
        }
    }
    if (slot == nullptr)
    {
        int oldest = 0;
        int oldestOrder = held[0].order;
        for (int i = 1; i < 16; ++i)
        {
            if (held[i].order < oldestOrder)
            {
                oldestOrder = held[i].order;
                oldest = i;
            }
        }
        slot = &held[oldest];
    }
    slot->used = true;
    slot->note = note;
    slot->key = true;
    slot->sus = false;
    slot->vel = velocity;
    slot->order = ++orderCounter;
    if (orderCounter > 1000000000)
    {
        orderCounter = 1;
        for (auto& h : held)
            if (h.used)
                h.order = orderCounter++;
    }
    selectNote (true, note, wasHeld);
}

void Engine::noteOff (int note)
{
    for (auto& h : held)
    {
        if (! h.used || h.note != note || ! h.key)
            continue;
        h.key = false;
        if (pedal)
            h.sus = true;
        else
            h.used = false;
    }
    selectNote (false, note, false);
}

void Engine::pitchBend (float normalized)
{
    targetBend = std::clamp (normalized, -1.f, 1.f);
}

void Engine::modWheel (float value)
{
    targetMod = std::clamp (value, 0.f, 1.f);
}

void Engine::breath (float value)
{
    breathTouched = true;
    targetBreath = std::clamp (value, 0.f, 1.f);
}

void Engine::sustainPedal (bool down)
{
    if (pedal && ! down)
    {
        for (auto& h : held)
        {
            if (h.used && h.sus && ! h.key)
                h.used = false;
        }
        pedal = false;
        selectNote (false, -1, false);
        return;
    }
    pedal = down;
}

void Engine::allNotesOff()
{
    clearNotes();
    selectNote (false, -1, false);
}

void Engine::allSoundOff()
{
    clearNotes();
    gate = false;
    soundingNote = -1;
    stage = Stage::Release;
    fastRelease = true;
}

float Engine::glideCoef (float tauSeconds) const
{
    if (tauSeconds <= 0.0005f)
        return 1.f;
    return coefFor (sr, tauSeconds);
}

void Engine::advanceDrift()
{
    if (++driftTick < (int) (sr / 40.0))
        return;
    driftTick = 0;
    const float a = std::clamp (sm.age / 10.f, 0.f, 1.f);
    const float follow = 0.04f + 0.35f * a;
    d1 = toward (d1, white(), follow);
    d2 = toward (d2, white(), follow);
    dF = toward (dF, white(), follow * 0.5f);
}

float Engine::render (float ext)
{
    sm.vco1Pitch = toward (sm.vco1Pitch, target.vco1Pitch, cMed);
    sm.vco2Fine = toward (sm.vco2Fine, target.vco2Fine, cMed);
    sm.vco2Coarse = toward (sm.vco2Coarse, target.vco2Coarse, cMed);
    sm.mixer = toward (sm.mixer, target.mixer, cMed);
    sm.level = toward (sm.level, target.level, cMed);
    sm.lfoSpeed = toward (sm.lfoSpeed, target.lfoSpeed, cMed);
    sm.travelerHP = toward (sm.travelerHP, target.travelerHP, cMed);
    sm.travelerLP = toward (sm.travelerLP, target.travelerLP, cMed);
    sm.attack = toward (sm.attack, target.attack, cSlow);
    sm.singing = toward (sm.singing, target.singing, cMed);
    sm.portamento = toward (sm.portamento, target.portamento, cMed);
    sm.bendDelay = toward (sm.bendDelay, target.bendDelay, cMed);
    sm.bendSpeed = toward (sm.bendSpeed, target.bendSpeed, cMed);
    sm.vibratoDepth = toward (sm.vibratoDepth, target.vibratoDepth, cMed);
    sm.vibratoSpeed = toward (sm.vibratoSpeed, target.vibratoSpeed, cMed);
    sm.volume = toward (sm.volume, target.volume, cSlow);
    sm.age = toward (sm.age, target.age, cSlow);
    sm.velocity = toward (sm.velocity, target.velocity, cMed);
    sm.bendRange = toward (sm.bendRange, target.bendRange, cMed);
    sm.keyTrack = toward (sm.keyTrack, target.keyTrack, cMed);
    sm.pulseWidth = toward (sm.pulseWidth, target.pulseWidth, cMed);
    sm.bendNorm = toward (sm.bendNorm, targetBend, cFast);
    sm.mod = toward (sm.mod, targetMod, cFast);
    const float breathTarget = breathTouched ? targetBreath : 1.f;
    sm.breath = toward (sm.breath, breathTarget, cMed);

    const float qTarget = target.bright <= 0 ? 0.70f : target.bright == 1 ? 1.65f : 3.3f;
    sm.q = toward (sm.q, qTarget, cMed);

    float tau = 0.f;
    if (target.portMode == 0)
        tau = 1.75f;
    else if (target.portMode == 2)
    {
        const float k = std::clamp (sm.portamento / 10.f, 0.f, 1.f);
        tau = k <= 0.001f ? 0.f : 0.004f * std::pow (400.f, k);
    }
    cv = toward (cv, noteTarget, glideCoef (tau));

    const float lfoHz = 0.04f * std::pow (900.f, std::clamp (sm.lfoSpeed / 10.f, 0.f, 1.f));
    lfoPhase += lfoHz / (float) sr;
    if (lfoPhase >= 1.f)
    {
        lfoPhase -= std::floor (lfoPhase);
        if (target.trigger == 1 && gate)
            trigger();
    }
    const float lfo = 1.f - 4.f * std::abs (lfoPhase - 0.5f); // -1..1 triangle

    const float vibHz = 0.15f * std::pow (50.f, std::clamp (sm.vibratoSpeed / 10.f, 0.f, 1.f));
    vibPhase += vibHz / (float) sr;
    if (vibPhase >= 1.f)
        vibPhase -= std::floor (vibPhase);
    const float vib = std::sin (twoPi * vibPhase);

    if (gate)
        vibDelaySec += 1.f / (float) sr;
    const bool delayOn = target.vibratoMode == 2 && vibDelaySec > 0.38f;
    float fadeTarget = 0.f;
    if (target.vibratoMode == 1 || delayOn)
        fadeTarget = 1.f;
    if (sm.mod > 0.001f)
        fadeTarget = 1.f;
    vibFade = toward (vibFade, fadeTarget, coefFor (sr, delayOn || target.vibratoMode == 1 ? 0.25f : 0.08f));

    const float rangeMul = target.egRange == 0 ? 0.5f : target.egRange == 2 ? 10.f : 1.f;
    const float atkT = std::clamp (sm.attack / 10.f, 0.f, 1.f);
    const float attackSec = std::min (4.5f, (0.0022f * std::pow (700.f, atkT)) * rangeMul);
    const float sing = std::clamp (sm.singing / 10.f, 0.f, 1.f);
    const float relBase = target.sustainTime == 0 ? 0.06f : target.sustainTime == 1 ? 0.45f : 2.8f;
    float releaseSec = std::min (6.5f, relBase * rangeMul);
    if (fastRelease)
        releaseSec = 0.004f;
    const float decaySec = std::max (0.02f, releaseSec * (target.egMode == 0 ? (0.28f + 0.9f * sing) : 0.45f));

    if (target.trigger == 2 && gate)
    {
        // Mouth / remote stands in for the contour while a key is held.
        const float remote = sm.breath * sing;
        env = toward (env, remote, coefFor (sr, 0.03f));
        if (! gate)
            stage = Stage::Release;
        else
            stage = Stage::Sustain;
    }
    else
    {
        switch (stage)
        {
            case Stage::Attack:
            {
                const float goal = target.egMode == 2 ? std::max (sing, 0.0001f) : 1.f;
                env = toward (env, goal * 1.08f, coefFor (sr, attackSec));
                if (env >= goal)
                {
                    env = goal;
                    if (target.egMode == 0)
                        stage = Stage::Decay;
                    else if (target.egMode == 2 || sing >= 0.999f)
                        stage = Stage::Sustain;
                    else
                        stage = Stage::Decay;
                }
                break;
            }
            case Stage::Decay:
                env = toward (env, target.egMode == 0 ? 0.f : sing, coefFor (sr, decaySec));
                if (target.egMode == 0)
                {
                    if (env < 0.0008f)
                    {
                        env = 0.f;
                        stage = Stage::Idle;
                    }
                }
                else if (std::abs (env - sing) < 0.004f)
                {
                    env = sing;
                    stage = Stage::Sustain;
                }
                break;
            case Stage::Sustain:
                env = toward (env, sing, coefFor (sr, 0.02f));
                break;
            case Stage::Release:
                env = toward (env, 0.f, coefFor (sr, releaseSec));
                if (env < 0.0008f)
                {
                    env = 0.f;
                    stage = Stage::Idle;
                    fastRelease = false;
                }
                break;
            case Stage::Idle:
                env = 0.f;
                break;
        }
    }

    advanceDrift();

    const bool audible = env > 0.00005f || stage == Stage::Attack;
    if (! audible)
    {
        ic1hp = ic2hp = bpHp = 0.f;
        ic1lp = ic2lp = bpLp = 0.f;
        dcX = dcY = 0.f;
        meterState *= meterDecay;
        meterLevel.store (meterState, std::memory_order_relaxed);
        return 0.f;
    }

    const float age = std::clamp (sm.age / 10.f, 0.f, 1.f);
    const float drift1 = age * (7.5f * d1) / 100.f;          // semitones
    const float drift2 = age * (7.5f * d2 + 2.2f) / 100.f;
    const float fcDrift = 1.f + age * 0.045f * dF;

    const float bendSemisNow = sm.bendNorm * std::clamp (sm.bendRange, 0.f, 24.f);
    if (target.bendDir == 1)
    {
        bendSemis = toward (bendSemis, 0.f, coefFor (sr, 0.03f));
        bendClock = 0.f;
    }
    else
    {
        const float dir = target.bendDir == 0 ? -12.f : 12.f;
        const float delay = std::clamp (sm.bendDelay / 10.f, 0.f, 1.f) * 2.2f;
        const float dur = 0.025f + (1.f - std::clamp (sm.bendSpeed / 10.f, 0.f, 1.f)) * 2.4f;
        bendClock += 1.f / (float) sr;
        if (bendClock >= delay)
            bendSemis = toward (bendSemis, dir, coefFor (sr, dur));
    }

    const float wheelCents = sm.mod * 0.55f; // semitones at full wheel
    const float knobCents = (sm.vibratoDepth / 10.f) * 0.45f * (target.vibratoMode == 0 && sm.mod < 0.001f ? 0.f : 1.f);
    const float vibSemis = vib * vibFade * (knobCents + wheelCents);

    float note1 = cv + (float) octaveSemitones (target.vco1Octave) + sm.vco1Pitch
                + bendSemisNow + bendSemis + vibSemis + drift1;
    if (target.vco1Wave == 5)
        note1 += lfo * 0.12f; // chorus, about ±12 cents

    const bool ringFixed = target.vco2Mode == 2;
    float note2 = (ringFixed ? 48.f : cv) + sm.vco2Coarse + sm.vco2Fine
                + bendSemisNow + bendSemis + vibSemis * 0.8f + drift2;

    const float hz1 = mtof (note1);
    const float hz2 = mtof (note2);

    float o1 = 0.f;
    switch (target.vco1Wave)
    {
        case 1: o1 = oscPulse (phase1, hz1, 0.5f); break;
        case 3: o1 = oscPulse (phase1, hz1, sm.pulseWidth); break;
        case 4:
        {
            const float w = std::clamp (sm.pulseWidth + lfo * 0.32f, 0.06f, 0.94f);
            o1 = oscPulse (phase1, hz1, w);
            break;
        }
        case 0: o1 = oscTri (hz1); break;
        case 6: o1 = ext; break;
        case 2:
        case 5:
        default: o1 = oscSaw (phase1, hz1); break;
    }
    // External replaces the oscillator output but the phase above still advanced
    // only in the switch. Force a free-running saw phase when external is selected
    // so returning to a wave does not restart. oscSaw wasn't called; nudge phase.
    if (target.vco1Wave == 6)
    {
        phase1 += (double) std::clamp (hz1 / (float) sr, 0.f, 0.45f);
        if (phase1 >= 1.0)
            phase1 -= 1.0;
        o1 = std::clamp (ext, -2.f, 2.f);
    }

    const float o2 = oscSaw (phase2, hz2);

    float src2 = o2;
    switch (target.vco2Mode)
    {
        case 1:
        case 2:
        {
            float ring = std::tanh (1.7f * o1 * o2) + 0.035f * o2;
            const float y = ring - ringDcX + 0.997f * ringDcY;
            ringDcX = ring;
            ringDcY = y;
            src2 = y;
            break;
        }
        case 3:
        {
            const float nse = white();
            src2 = svf (nse * 0.85f, hz2, 6.5f, 2, ic1sc, ic2sc, bpSc) * 1.6f;
            break;
        }
        case 4: src2 = pink() * 1.4f; break;
        case 5: src2 = white() * 0.85f; break;
        default: src2 = o2; break;
    }

    const float t = std::clamp (sm.mixer / 10.f, 0.f, 1.f);
    const float g1 = std::cos (t * pi * 0.5f);
    const float g2 = std::sin (t * pi * 0.5f);
    float mixed = (o1 * g1 + src2 * g2) * std::clamp (sm.level / 10.f, 0.f, 1.5f);
    mixed += age * 0.0015f * white();
    mixed *= 0.72f;

    const float lfoDepth = target.filterLfo == 1 ? 1.05f : target.filterLfo == 2 ? 3.35f : 0.f;
    const float lfoMod = lfo * lfoDepth;
    auto expandMod = [&] (int mode)
    {
        if (mode == 1)
            return env * 4.3f;
        if (mode == 2)
            return -env * 4.3f;
        return 0.f;
    };
    const float track = (sm.keyTrack / 10.f) * (cv - 60.f) * 0.18f;
    const float hpSlider = sm.travelerHP + lfoMod + expandMod (target.expandHP) + track;
    const float lpSlider = sm.travelerLP + lfoMod + expandMod (target.expandLP) + track;
    const float hpHz = sliderHz (hpSlider, 18.f, 7200.f) * fcDrift;
    const float lpHz = sliderHz (lpSlider, 35.f, 15000.f) * fcDrift;

    float y = svf (mixed, hpHz, sm.q, 1, ic1hp, ic2hp, bpHp);
    y = svf (y, lpHz, sm.q, 0, ic1lp, ic2lp, bpLp);

    const float velAmt = std::clamp (sm.velocity / 10.f, 0.f, 1.f);
    const float velGain = (1.f - velAmt) + velAmt * std::clamp (soundingVel, 0.f, 1.f);
    y *= env * velGain * std::clamp (sm.volume / 10.f, 0.f, 1.5f) * 1.15f;

    y = std::tanh (y);
    const float blocked = y - dcX + 0.9955f * dcY;
    dcX = y;
    dcY = blocked;
    y = blocked;
    if (! std::isfinite (y))
    {
        ic1hp = ic2hp = ic1lp = ic2lp = 0.f;
        dcX = dcY = 0.f;
        y = 0.f;
    }

    const float a = std::abs (y);
    meterState = a > meterState ? a : meterState * meterDecay;
    meterLevel.store (meterState, std::memory_order_relaxed);
    return y;
}

void Engine::process (float* out, int numSamples, const float* inL, const float* inR)
{
    if (sr <= 0.0)
        prepare (44100.0);
    for (int i = 0; i < numSamples; ++i)
    {
        float ext = 0.f;
        if (inL != nullptr)
        {
            ext = inL[i];
            if (inR != nullptr)
                ext = 0.5f * (ext + inR[i]);
        }
        out[i] = render (ext);
    }
}

} // namespace an77
