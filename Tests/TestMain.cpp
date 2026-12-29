#include "Synth/Engine.h"
#include "Synth/Params.h"
#include "Synth/UserPresets.h"
#include "WindowPlacement.h"

#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

namespace
{
int fails = 0;

void check (bool ok, const char* expr, int line)
{
    if (! ok)
    {
        std::cerr << "FAIL line " << line << ": " << expr << "\n";
        ++fails;
    }
}

#define CHECK(cond) check ((cond), #cond, __LINE__)

an77::Params clean()
{
    an77::Params p;
    p.age = 0.f;
    p.vco1Wave = 0;
    p.travelerHP = 0.f;
    p.travelerLP = 10.f;
    p.bright = 0;
    p.singing = 10.f;
    p.attack = 0.f;
    p.volume = 8.f;
    p.level = 8.f;
    p.portMode = 1;
    p.vibratoMode = 0;
    p.filterLfo = 0;
    p.bendDir = 1;
    p.velocity = 0.f;
    p.legato = 1;
    p.egMode = 1;
    p.mixer = 0.f;
    return p;
}

void prepare (an77::Engine& e, const an77::Params& p, double sr = 48000.0)
{
    e.setParams (p);
    e.prepare (sr);
    e.setParams (p);
    e.snap();
}

void process (an77::Engine& e, int n, std::vector<float>* out = nullptr)
{
    std::vector<float> buf ((size_t) n);
    e.process (buf.data(), n);
    if (out != nullptr)
        *out = std::move (buf);
}

float rmsRange (const std::vector<float>& b, int a, int z)
{
    double s = 0.0;
    int n = 0;
    for (int i = a; i < z && i < (int) b.size(); ++i)
    {
        s += (double) b[(size_t) i] * b[(size_t) i];
        ++n;
    }
    return n > 0 ? (float) std::sqrt (s / n) : 0.f;
}

float peakAbs (const std::vector<float>& b)
{
    float m = 0.f;
    for (float x : b)
        m = std::max (m, std::abs (x));
    return m;
}

int crossings (const std::vector<float>& b, int a, int z)
{
    int c = 0;
    for (int i = std::max (1, a); i < z && i < (int) b.size(); ++i)
        if (b[(size_t) (i - 1)] <= 0.f && b[(size_t) i] > 0.f)
            ++c;
    return c;
}

void testSilenceAndPresets()
{
    CHECK (an77::presetCount >= 12 && an77::presetCount <= 17);
    CHECK (std::string (an77::presetName (1)) == "Forgetting How");
    CHECK (std::string (an77::presetName (16)) == "Forgetting How 2");
    {
        const an77::Params original = an77::preset (1);
        CHECK (original.vco1Wave == 2);
        CHECK (original.vco2Fine == 0.16f);
        CHECK (original.mixer == 3.4f);
        CHECK (original.travelerHP == 3.3f);
        CHECK (original.travelerLP == 6.3f);
        CHECK (original.bright == 1);
        CHECK (original.attack == 0.6f);
        CHECK (original.singing == 7.4f);
        CHECK (original.portMode == 2);
        CHECK (original.portamento == 2.4f);
        CHECK (original.age == 4.6f);
        CHECK (original.vibratoMode == 2);
        CHECK (original.vibratoDepth == 2.4f);
        CHECK (original.vibratoSpeed == 4.2f);
        CHECK (original.level == 8.2f);
        CHECK (original.sustainTime == 0);
    }
    {
        const an77::Params fh2 = an77::preset (16);
        CHECK (fh2.vco1Octave == 2);
        CHECK (fh2.vco1Wave == 2);
        CHECK (fh2.vco2Mode == 0);
        CHECK (fh2.bright == 1);
        CHECK (fh2.filterLfo == 0);
        CHECK (fh2.expandLP == 0);
        CHECK (fh2.expandHP == 0);
        CHECK (fh2.egRange == 1);
        CHECK (fh2.egMode == 1);
        CHECK (fh2.sustainTime == 1);
        CHECK (fh2.trigger == 0);
        CHECK (fh2.bendDir == 1);
        CHECK (fh2.vibratoMode == 1);
        CHECK (fh2.portMode == 2);
        CHECK (fh2.notePriority == 0);
        CHECK (fh2.legato == 1);
        CHECK (fh2.mixer == 5.3f);
        CHECK (fh2.vco2Coarse == 35.1f);
        CHECK (fh2.singing == 9.6f);
        CHECK (fh2.vibratoDepth == 9.6f);
    }
    for (int i = 0; i < an77::presetCount; ++i)
    {
        CHECK (std::string (an77::presetName (i)).size() > 0);
        for (int j = 0; j < i; ++j)
            CHECK (std::string (an77::presetName (i)) != an77::presetName (j));
        an77::Engine e;
        prepare (e, an77::preset (i));
        std::vector<float> quiet;
        process (e, 256, &quiet);
        CHECK (rmsRange (quiet, 0, 256) == 0.f);
        e.noteOn (60, 0.9f);
        std::vector<float> tone;
        process (e, 24000, &tone);
        CHECK (rmsRange (tone, 4000, 20000) > 0.008f);
        CHECK (peakAbs (tone) <= 1.01f);
        for (float x : tone)
            CHECK (std::isfinite (x));
    }
}

void testSampleAccuracy()
{
    an77::Engine e;
    prepare (e, clean());
    std::vector<float> b (800);
    e.process (b.data(), 200);
    e.noteOn (69, 1.f);
    e.process (b.data() + 200, 600);
    CHECK (rmsRange (b, 0, 200) == 0.f);
    CHECK (rmsRange (b, 500, 800) > 0.02f);
}

void testLegatoAndPriority()
{
    auto p = clean();
    an77::Engine e;
    prepare (e, p);
    e.noteOn (60, 1.f);
    process (e, 6000);
    const float held = e.envLevel();
    const int trig = e.triggerCount();
    CHECK (held > 0.7f);
    e.noteOn (67, 1.f);
    process (e, 400);
    CHECK (e.triggerCount() == trig);
    CHECK (e.envLevel() > 0.6f);
    CHECK (e.sounding() == 67);
    e.noteOff (67);
    process (e, 40);
    CHECK (e.sounding() == 60);
    CHECK (e.gateOpen());
    CHECK (e.envLevel() > 0.5f);

    p.notePriority = 1;
    prepare (e, p);
    e.noteOn (60, 1.f);
    e.noteOn (72, 1.f);
    CHECK (e.sounding() == 60);
    e.noteOn (48, 1.f);
    CHECK (e.sounding() == 48);
    e.noteOff (48);
    CHECK (e.sounding() == 60);

    p = clean();
    p.legato = 0;
    prepare (e, p);
    e.noteOn (60, 1.f);
    process (e, 2000);
    const int t0 = e.triggerCount();
    e.noteOn (64, 1.f);
    CHECK (e.triggerCount() == t0 + 1);

    p = clean();
    p.egMode = 0;
    p.legato = 1;
    p.singing = 10.f;
    p.sustainTime = 2;
    prepare (e, p);
    e.noteOn (60, 1.f);
    process (e, 3000);
    const int tp = e.triggerCount();
    const float before = e.envLevel();
    e.noteOn (67, 1.f);
    CHECK (e.triggerCount() == tp + 1);
    e.noteOff (67);
    e.noteOff (60);
    process (e, 800);
    CHECK (e.envLevel() > before * 0.4f);
}

void testPortamentoAndBend()
{
    auto p = clean();
    p.portMode = 2;
    p.portamento = 10.f;
    p.legato = 1;
    an77::Engine e;
    prepare (e, p);
    e.noteOn (60, 1.f);
    process (e, 2000);
    CHECK (std::abs (e.keyboardCv() - 60.f) < 0.05f);
    e.noteOn (72, 1.f);
    process (e, 2400);
    CHECK (e.keyboardCv() > 60.15f);
    CHECK (e.keyboardCv() < 63.f);

    p = clean();
    p.bendRange = 12.f;
    p.vco1Wave = 0;
    prepare (e, p);
    e.noteOn (69, 1.f);
    std::vector<float> a;
    process (e, 12000, &a);
    const int c1 = crossings (a, 6000, 12000);
    e.pitchBend (1.f);
    std::vector<float> b;
    process (e, 12000, &b);
    const int c2 = crossings (b, 6000, 12000);
    // 6000 samples at 48 kHz is 0.125 s. 440 Hz -> 55 crossings; +1 octave doubles it.
    CHECK (c1 > 48 && c1 < 66);
    CHECK (c2 > c1 * 1.7f);
    CHECK (c2 < c1 * 2.3f);
}

void testPedalAndPanic()
{
    an77::Engine e;
    prepare (e, clean());
    e.noteOn (60, 1.f);
    process (e, 3000);
    e.sustainPedal (true);
    e.noteOff (60);
    process (e, 500);
    CHECK (e.gateOpen());
    CHECK (e.envLevel() > 0.5f);
    e.sustainPedal (false);
    process (e, 200);
    CHECK (! e.gateOpen());

    e.noteOn (64, 1.f);
    process (e, 2000);
    e.allSoundOff();
    process (e, 4000);
    CHECK (e.envLevel() < 0.01f);
    std::vector<float> z;
    process (e, 256, &z);
    CHECK (rmsRange (z, 0, 256) == 0.f);
}

void testSmoothingAndFilter()
{
    auto p = clean();
    p.travelerLP = 0.f;
    an77::Engine e;
    prepare (e, p);
    process (e, 64);
    p.travelerLP = 10.f;
    e.setParams (p);
    process (e, 1);
    CHECK (e.smoothedLowPass() < 2.5f);
    process (e, 48000);
    CHECK (e.smoothedLowPass() > 9.f);

    p = clean();
    p.vco1Wave = 6;
    p.mixer = 0.f;
    p.travelerHP = 0.f;
    p.attack = 0.f;
    p.singing = 10.f;
    p.volume = 9.f;
    p.level = 9.f;
    prepare (e, p);
    e.noteOn (60, 1.f);
    const int n = 4800;
    std::vector<float> sine ((size_t) n), low ((size_t) n), open ((size_t) n);
    for (int i = 0; i < n; ++i)
        sine[(size_t) i] = 0.8f * std::sin (2.f * 3.14159265f * 6000.f * (float) i / 48000.f);
    p.travelerLP = 0.8f;
    e.setParams (p);
    e.snap();
    e.process (low.data(), n, sine.data(), nullptr);
    p.travelerLP = 10.f;
    e.setParams (p);
    e.snap();
    e.noteOn (60, 1.f);
    e.process (open.data(), n, sine.data(), nullptr);
    CHECK (rmsRange (open, 2000, 4800) > rmsRange (low, 2000, 4800) * 4.f);
}

void testFuzz()
{
    an77::Engine e;
    prepare (e, clean(), 44100.0);
    uint32_t r = 17;
    auto rnd = [&] {
        r = r * 1664525u + 1013904223u;
        return (r >> 8) / float (0xFFFFFF);
    };
    for (int block = 0; block < 40; ++block)
    {
        an77::Params p = an77::preset ((int) (rnd() * (an77::presetCount - 0.01f)));
        p.age = rnd() * 10.f;
        p.travelerHP = rnd() * 10.f;
        p.travelerLP = rnd() * 10.f;
        p.bright = (int) (rnd() * 2.99f);
        p.volume = rnd() * 10.f;
        p.lfoSpeed = rnd() * 10.f;
        p.filterLfo = (int) (rnd() * 2.99f);
        p.expandLP = (int) (rnd() * 2.99f);
        p.portamento = rnd() * 10.f;
        p.portMode = (int) (rnd() * 2.99f);
        p.bendDir = (int) (rnd() * 2.99f);
        e.setParams (p);
        if (rnd() > 0.4f)
            e.noteOn ((int) (rnd() * 80 + 24), rnd());
        if (rnd() > 0.7f)
            e.noteOff ((int) (rnd() * 80 + 24));
        if (rnd() > 0.8f)
            e.pitchBend (rnd() * 2.f - 1.f);
        std::vector<float> b (256);
        e.process (b.data(), 256);
        for (float x : b)
        {
            CHECK (std::isfinite (x));
            CHECK (std::abs (x) <= 1.05f);
        }
    }
}

bool containsRect (an77::PxRect outer, an77::PxRect inner)
{
    return ! inner.isEmpty()
        && inner.x >= outer.x && inner.y >= outer.y
        && inner.right() <= outer.right() && inner.bottom() <= outer.bottom();
}

an77::WindowFitInput fitInput (an77::PxRect window, an77::PxRect content)
{
    an77::WindowFitInput in;
    in.window = window;
    in.content = content;
    in.contentAspect = 2.0;
    in.minContentW = 960;
    in.minContentH = 480;
    in.maxContentW = 1920;
    in.maxContentH = 980;
    in.titleBarHeight = 28;
    return in;
}

void testWindowPlacement()
{
    const an77::WorkArea displays[] = {
        { { 0, 25, 1920, 1055 }, true },
        { { 1920, 25, 1600, 900 }, false },
    };
    const an77::PxRect primary = displays[0].bounds;
    const an77::PxRect secondary = displays[1].bounds;

    {
        an77::WindowFitInput in = fitInput ({ 2100, 80, 1280, 668 }, { 2100, 108, 1280, 640 });
        in.areas = displays;
        in.areaCount = 2;
        const an77::WindowFit fit = an77::fitWindowToWorkAreas (in);
        CHECK (! fit.moved);
        CHECK (! fit.resized);
        CHECK (fit.titleReachable);
        CHECK (fit.window.x == 2100);
        CHECK (fit.window.y == 80);
    }

    {
        an77::WindowFitInput in = fitInput ({ 6400, 100, 1280, 668 }, { 6400, 128, 1280, 640 });
        in.areas = displays;
        in.areaCount = 2;
        const an77::WindowFit fit = an77::fitWindowToWorkAreas (in);
        CHECK (fit.moved);
        CHECK (containsRect (secondary, fit.window));
        CHECK (fit.window.y >= secondary.y);
        CHECK (fit.content.w == 1280);
        CHECK (fit.content.h == 640);
    }

    {
        an77::WindowFitInput in = fitInput ({ 1800, 80, 800, 428 }, { 1800, 108, 800, 400 });
        in.areas = displays;
        in.areaCount = 1;
        const an77::WindowFit fit = an77::fitWindowToWorkAreas (in);
        CHECK (fit.moved);
        CHECK (containsRect (primary, fit.window));
    }

    {
        an77::WindowFitInput in = fitInput ({ 100, -700, 1280, 928 }, { 100, -672, 1280, 900 });
        in.areas = displays;
        in.areaCount = 1;
        const an77::WindowFit fit = an77::fitWindowToWorkAreas (in);
        CHECK (fit.moved);
        CHECK (! fit.titleReachable);
        CHECK (containsRect (primary, fit.window));
        CHECK (fit.window.y >= primary.y);
        CHECK (fit.content.h == 900);
    }

    {
        const an77::WorkArea small[] = { { { 0, 40, 1100, 700 }, true } };
        an77::WindowFitInput in = fitInput ({ 40, 80, 1280, 668 }, { 40, 108, 1280, 640 });
        in.areas = small;
        in.areaCount = 1;
        const an77::WindowFit fit = an77::fitWindowToWorkAreas (in);
        CHECK (fit.resized);
        CHECK (containsRect (small[0].bounds, fit.window));
        CHECK (fit.content.w <= 1100);
        CHECK (fit.content.w >= 960);
        const double aspect = (double) fit.content.w / (double) fit.content.h;
        CHECK (aspect > 1.9 && aspect < 2.1);
    }

    {
        const an77::WorkArea tiny[] = { { { 0, 30, 800, 500 }, true } };
        an77::WindowFitInput in = fitInput ({ -20, -20, 1280, 668 }, { -20, 8, 1280, 640 });
        in.areas = tiny;
        in.areaCount = 1;
        const an77::WindowFit fit = an77::fitWindowToWorkAreas (in);
        CHECK (fit.resized);
        CHECK (containsRect (tiny[0].bounds, fit.window));
        CHECK (fit.content.w <= 800);
        CHECK (fit.content.w < 960);
    }

    {
        an77::WindowFitInput in = fitInput ({ 1500, 100, 800, 428 }, { 1500, 128, 800, 400 });
        in.areas = displays;
        in.areaCount = 1;
        const an77::WindowFit fit = an77::fitWindowToWorkAreas (in);
        CHECK (! fit.moved);
        CHECK (! fit.resized);
        CHECK (fit.titleReachable);
    }

    {
        an77::WindowFitInput in = fitInput ({ 40, 80, 1800, 928 }, { 40, 108, 1800, 900 });
        in.areas = displays;
        in.areaCount = 1;
        in.allowResize = false;
        const an77::WindowFit fit = an77::fitWindowToWorkAreas (in);
        CHECK (! fit.moved);
        CHECK (! fit.resized);
        CHECK (fit.titleReachable);
    }

    {
        an77::WindowFitInput in = fitInput ({ 40, 60, 2300, 1200 }, { 70, 100, 2200, 1100 });
        in.areas = displays;
        in.areaCount = 1;
        in.allowMove = false;
        in.minContentW = 100;
        in.minContentH = 50;
        const an77::WindowFit fit = an77::fitWindowToWorkAreas (in);
        CHECK (! fit.moved);
        CHECK (fit.resized);
        CHECK (fit.content.x == 70);
        CHECK (fit.content.y == 100);
        CHECK (fit.content.w < 2200);
        CHECK (fit.content.w <= 1920);
    }
}

an77::Params distinctive()
{
    an77::Params p;
    p.vco1Pitch = -1.25f;
    p.vco1Octave = 4;
    p.vco1Wave = 5;
    p.vco2Fine = 2.5f;
    p.vco2Coarse = 19.75f;
    p.vco2Mode = 3;
    p.mixer = 6.125f;
    p.level = 3.5f;
    p.lfoSpeed = 8.25f;
    p.travelerHP = 1.75f;
    p.travelerLP = 4.5f;
    p.bright = 2;
    p.filterLfo = 1;
    p.expandLP = 2;
    p.expandHP = 1;
    p.attack = 3.125f;
    p.singing = 5.875f;
    p.egRange = 2;
    p.egMode = 0;
    p.sustainTime = 2;
    p.trigger = 1;
    p.portamento = 7.5f;
    p.portMode = 0;
    p.bendDir = 2;
    p.bendDelay = 6.25f;
    p.bendSpeed = 1.5f;
    p.vibratoMode = 2;
    p.vibratoDepth = 8.75f;
    p.vibratoSpeed = 9.125f;
    p.volume = 4.25f;
    p.age = 7.75f;
    p.velocity = 3.5f;
    p.bendRange = 7.5f;
    p.keyTrack = 6.25f;
    p.pulseWidth = 0.61f;
    p.notePriority = 1;
    p.legato = 0;
    return p;
}

void testUserPresets()
{
    CHECK (an77::sanitizePresetName ("  Night Lead  ") == "Night Lead");
    CHECK (an77::sanitizePresetName ("bad/name:*").find ('/') == std::string::npos);
    CHECK (an77::sanitizePresetName ("") .empty());
    CHECK (an77::sanitizePresetName ("...") .empty());
    CHECK (an77::isFactoryPresetName ("Forgetting How"));
    CHECK (an77::isFactoryPresetName ("forgetting how 2"));
    CHECK (! an77::isFactoryPresetName ("Night Lead"));

    const auto dir = (std::filesystem::temp_directory_path() / "analog770-preset-tests").string();
    std::error_code ec;
    std::filesystem::remove_all (dir, ec);
    std::filesystem::create_directories (dir, ec);

    an77::UserPreset stored;
    stored.name = "Night Lead";
    stored.params = distinctive();
    std::string error;
    CHECK (an77::saveUserPreset (dir, stored, error));

    an77::UserPreset loaded;
    CHECK (an77::loadUserPreset (dir, "Night Lead", loaded, error));
    CHECK (loaded.name == "Night Lead");
    CHECK (an77::paramsEqual (stored.params, loaded.params));

    const auto names = an77::listUserPresetNames (dir);
    CHECK (names.size() == 1);
    CHECK (names.front() == "Night Lead");

    an77::UserPreset factoryWrite;
    factoryWrite.name = "Forgetting How";
    factoryWrite.params = distinctive();
    CHECK (! an77::saveUserPreset (dir, factoryWrite, error));

    const auto corrupt = (std::filesystem::path (dir) / "Broken.an77").string();
    {
        std::ofstream out (corrupt);
        out << "not a preset\n";
    }
    an77::UserPreset broken;
    CHECK (! an77::readPresetFile (corrupt, broken, error));
    CHECK (an77::listUserPresetNames (dir).size() == 1);

    CHECK (an77::deleteUserPreset (dir, "Night Lead", error));
    CHECK (an77::listUserPresetNames (dir).empty());
    CHECK (! an77::deleteUserPreset (dir, "Night Lead", error));
    std::filesystem::remove_all (dir, ec);
}

void testPitch()
{
    auto p = clean();
    p.vco1Octave = 2;
    an77::Engine e;
    prepare (e, p, 48000.0);
    e.noteOn (69, 1.f);
    std::vector<float> b;
    process (e, 24000, &b);
    const int c = crossings (b, 12000, 24000);
    // 0.25 s at 440 Hz
    CHECK (c > 100 && c < 120);
}
} // namespace

int main()
{
    testSilenceAndPresets();
    testSampleAccuracy();
    testLegatoAndPriority();
    testPortamentoAndBend();
    testPedalAndPanic();
    testSmoothingAndFilter();
    testFuzz();
    testPitch();
    testWindowPlacement();
    testUserPresets();
    if (fails != 0)
    {
        std::cerr << fails << " checks failed\n";
        return 1;
    }
    std::cout << "ok\n";
    return 0;
}
