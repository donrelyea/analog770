#pragma once

#include "Params.h"

#include <atomic>

namespace an77
{

// Monophonic voice. MIDI is applied between process() calls so the host can
// split a block on each event and stay sample-accurate. Continuous panel
// values glide inside process(); they are never stepped per sample.
class Engine
{
public:
    void prepare (double sampleRate);
    void reset();
    void setParams (const Params& p);
    void snap(); // copy targets into the smoothed state

    void noteOn (int note, float velocity);
    void noteOff (int note);
    void pitchBend (float normalized); // -1..+1
    void modWheel (float value);       // 0..1
    void breath (float value);         // 0..1, remote / mouth
    void sustainPedal (bool down);
    void allNotesOff();
    void allSoundOff();

    // Mono. inL/inR may alias out (read-before-write). Either input may be null.
    void process (float* out, int numSamples, const float* inL = nullptr, const float* inR = nullptr);

    float keyboardCv() const { return cv; }
    float envLevel() const { return env; }
    int sounding() const { return soundingNote; }
    bool gateOpen() const { return gate; }
    int triggerCount() const { return triggers; }
    bool idle() const { return stage == Stage::Idle && ! gate; }
    float smoothedLowPass() const { return sm.travelerLP; }
    float meter() const { return meterLevel.load (std::memory_order_relaxed); }
    double sampleRate() const { return sr; }

private:
    enum class Stage { Idle, Attack, Decay, Sustain, Release };

    struct Held
    {
        int note = -1;
        int order = 0;
        float vel = 0.f;
        bool key = false;
        bool sus = false;
        bool used = false;
    };

    struct Smooth
    {
        float vco1Pitch = 0.f, vco2Fine = 0.f, vco2Coarse = 0.f;
        float mixer = 0.f, level = 8.f, lfoSpeed = 3.f;
        float travelerHP = 0.f, travelerLP = 10.f;
        float attack = 0.f, singing = 8.f, portamento = 0.f;
        float bendDelay = 2.f, bendSpeed = 5.f;
        float vibratoDepth = 3.f, vibratoSpeed = 4.f;
        float volume = 7.f, age = 2.f, velocity = 0.f;
        float bendRange = 2.f, keyTrack = 0.f, pulseWidth = 0.22f;
        float bendNorm = 0.f, mod = 0.f, breath = 1.f;
        float q = 0.72f;
    };

    float render (float ext);
    void advanceDrift();
    void trigger();
    void release();
    void selectNote (bool causedByNoteOn, int struckNote, bool struckWasHeld);
    int pickNote() const;
    void clearNotes();
    float glideCoef (float tauSeconds) const;
    static float toward (float current, float target, float coef);

    double sr = 48000.0;
    Params target {};
    Smooth sm {};

    float cFast = 0.1f, cMed = 0.05f, cSlow = 0.02f;

    Held held[16] {};
    int orderCounter = 1;
    int soundingNote = -1;
    float soundingVel = 1.f;
    bool gate = false;
    bool pedal = false;
    int triggers = 0;

    float cv = 60.f;
    float noteTarget = 60.f;

    Stage stage = Stage::Idle;
    float env = 0.f;
    bool fastRelease = false;

    double phase1 = 0.0, phase2 = 0.0;
    float tri1 = 0.f, triDcX = 0.f, triDcY = 0.f;

    float lfoPhase = 0.f;
    float vibPhase = 0.25f;
    float vibDelaySec = 0.f;
    float vibFade = 0.f;

    float bendClock = 0.f;
    float bendSemis = 0.f;
    float targetBend = 0.f;
    float targetMod = 0.f;
    float targetBreath = 0.f;

    float ic1hp = 0.f, ic2hp = 0.f, bpHp = 0.f;
    float ic1lp = 0.f, ic2lp = 0.f, bpLp = 0.f;
    float ic1sc = 0.f, ic2sc = 0.f, bpSc = 0.f;

    float pk0 = 0.f, pk1 = 0.f, pk2 = 0.f;
    float dcX = 0.f, dcY = 0.f;
    float ringDcX = 0.f, ringDcY = 0.f;

    uint32_t rng = 0xA770u;
    int driftTick = 0;
    float d1 = 0.f, d2 = 0.f, dF = 0.f;
    bool breathTouched = false;

    std::atomic<float> meterLevel { 0.f };
    float meterState = 0.f;
    float meterDecay = 0.999f;

    float white();
    float pink();
    float oscSaw (double& phase, float hz);
    float oscPulse (double& phase, float hz, float width);
    float oscTri (float hz);
    float svf (float x, float fc, float q, int mode, float& ic1, float& ic2, float& lastBp);
};

} // namespace an77
