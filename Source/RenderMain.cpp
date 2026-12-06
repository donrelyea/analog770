#include "Synth/Engine.h"
#include "Synth/Params.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

namespace
{
constexpr int kRate = 44100;

struct Note
{
    int midi;
    double beat;
    double dur;
    float bend = 0.f;
};

void writeWav (const std::string& path, const std::vector<float>& mono)
{
    const uint32_t frames = (uint32_t) mono.size();
    const uint16_t channels = 2;
    const uint16_t bits = 16;
    const uint32_t dataBytes = frames * channels * (bits / 8);
    std::ofstream out (path, std::ios::binary);
    auto u16 = [&] (uint16_t v) { out.put ((char) (v & 0xff)); out.put ((char) ((v >> 8) & 0xff)); };
    auto u32 = [&] (uint32_t v)
    {
        for (int i = 0; i < 4; ++i)
            out.put ((char) ((v >> (8 * i)) & 0xff));
    };
    out.write ("RIFF", 4);
    u32 (36 + dataBytes);
    out.write ("WAVE", 4);
    out.write ("fmt ", 4);
    u32 (16);
    u16 (1);
    u16 (channels);
    u32 (kRate);
    u32 (kRate * channels * bits / 8);
    u16 (channels * bits / 8);
    u16 (bits);
    out.write ("data", 4);
    u32 (dataBytes);
    for (float x : mono)
    {
        const float c = std::clamp (x, -1.f, 1.f);
        const int s = (int) std::lrint (c * 32767.f);
        const uint16_t u = (uint16_t) (int16_t) std::clamp (s, -32768, 32767);
        u16 (u);
        u16 (u);
    }
}

struct Ev
{
    int sample;
    int type; // 0 on, 1 off, 2 bend
    int note;
    float value;
};

std::vector<float> render (const an77::Params& params, const std::vector<Note>& notes, double bpm, double seconds)
{
    an77::Engine engine;
    engine.setParams (params);
    engine.prepare (kRate);
    engine.setParams (params);
    engine.snap();
    const double spb = (double) kRate * 60.0 / bpm;
    const int total = (int) std::llround (seconds * kRate);
    std::vector<Ev> ev;
    for (const auto& n : notes)
    {
        const int on = std::clamp ((int) std::llround (n.beat * spb), 0, total);
        const int off = std::clamp ((int) std::llround ((n.beat + n.dur) * spb), 0, total);
        ev.push_back ({ on, 0, n.midi, 0.9f });
        ev.push_back ({ off, 1, n.midi, 0.f });
        if (std::abs (n.bend) > 0.001f)
            ev.push_back ({ on + (int) (0.15 * kRate), 2, 0, n.bend });
    }
    std::sort (ev.begin(), ev.end(), [] (const Ev& a, const Ev& b) { return a.sample < b.sample; });
    std::vector<float> out ((size_t) total, 0.f);
    int offset = 0;
    size_t ei = 0;
    while (offset < total)
    {
        while (ei < ev.size() && ev[ei].sample <= offset)
        {
            if (ev[ei].type == 0)
                engine.noteOn (ev[ei].note, ev[ei].value);
            else if (ev[ei].type == 1)
                engine.noteOff (ev[ei].note);
            else
                engine.pitchBend (ev[ei].value);
            ++ei;
        }
        const int next = ei < ev.size() ? std::min (ev[ei].sample, total) : total;
        if (next > offset)
            engine.process (out.data() + offset, next - offset);
        offset = std::max (next, offset + (next == offset ? 1 : 0));
    }
    return out;
}

float rmsOf (const std::vector<float>& b)
{
    double s = 0;
    for (float x : b)
        s += (double) x * x;
    return b.empty() ? 0.f : (float) std::sqrt (s / (double) b.size());
}

float peakOf (const std::vector<float>& b)
{
    float m = 0;
    for (float x : b)
        m = std::max (m, std::abs (x));
    return m;
}

std::vector<Note> line (std::initializer_list<int> midi, double step, double dur, double overlap = 0.0)
{
    std::vector<Note> n;
    double b = 0;
    for (int m : midi)
    {
        n.push_back ({ m, b, dur + overlap });
        b += step;
    }
    return n;
}
} // namespace

int main (int argc, char** argv)
{
    std::string dir = "demos";
    for (int i = 1; i < argc; ++i)
    {
        const std::string a = argv[i];
        if (a == "--demos" && i + 1 < argc)
            dir = argv[++i];
    }

    struct Demo
    {
        const char* file;
        int preset;
        double bpm;
        double seconds;
        std::vector<Note> notes;
    };

    const Demo demos[] = {
        { "01-manual-organ", 0, 96, 8.0, line ({ 60, 64, 67, 72, 67, 64, 60, 55 }, 0.9, 0.8, 0.05) },
        { "02-forgetting-how", 1, 92, 10.0, line ({ 57, 60, 64, 62, 60, 57, 55, 57, 60, 64 }, 0.9, 0.85, 0.12) },
        { "03-forgetting-hook", 2, 108, 8.0, line ({ 69, 72, 76, 74, 72, 69, 67, 69 }, 0.5, 0.48, 0.06) },
        { "04-forgetting-bass", 3, 100, 8.0, line ({ 40, 40, 43, 40, 45, 43, 40, 38 }, 0.9, 0.7, 0.05) },
        { "05-buzzy-lead", 4, 110, 9.0, { { 64, 0, 0.9, 0.f }, { 67, 1.0, 0.9, 0.f }, { 71, 2.0, 1.4, 0.65f },
                                          { 69, 3.6, 0.8, 0.f }, { 67, 4.5, 0.8, 0.f }, { 64, 5.4, 1.6, 0.f } } },
        { "06-soft-reed", 5, 80, 9.0, line ({ 60, 63, 67, 70, 67, 63, 60 }, 1.1, 1.0, 0.0) },
        { "07-open-fifth", 6, 100, 8.0, line ({ 48, 55, 52, 50, 48, 53, 55, 48 }, 0.9, 0.8, 0.08) },
        { "08-sub-bass", 7, 84, 8.0, line ({ 36, 36, 34, 36, 31, 36 }, 1.2, 1.05, 0.0) },
        { "09-rubber-bass", 8, 112, 8.0, line ({ 40, 40, 43, 40, 47, 43, 40, 38 }, 0.45, 0.28, 0.0) },
        { "10-bell-third", 9, 90, 9.0, line ({ 72, 76, 79, 84, 79, 76, 72, 67 }, 1.0, 0.7, 0.0) },
        { "11-gong-fifth", 10, 72, 10.0, line ({ 48, 55, 60, 67 }, 2.0, 1.7, 0.0) },
        { "12-fixed-clang", 11, 100, 8.0, line ({ 60, 64, 67, 72, 64, 60, 55, 67 }, 0.8, 0.55, 0.0) },
        { "13-traveler-sweep", 12, 80, 8.0, line ({ 60, 67, 64 }, 2.4, 2.2, 0.1) },
        { "14-mandolin-repeat", 13, 120, 8.0, line ({ 76, 74, 72, 71, 72, 74 }, 1.2, 1.05, 0.0) },
        { "15-slow-chorus", 14, 88, 9.0, line ({ 57, 60, 64, 65, 64, 60, 57, 55 }, 1.0, 0.95, 0.1) },
        { "16-scale-wind", 15, 70, 10.0, line ({ 60, 63, 67, 70 }, 2.2, 2.0, 0.15) },
    };

    for (const auto& d : demos)
    {
        auto audio = render (an77::preset (d.preset), d.notes, d.bpm, d.seconds);
        const std::string path = dir + "/" + d.file + ".wav";
        writeWav (path, audio);
        std::cout << d.file << " peak " << peakOf (audio) << " rms " << rmsOf (audio) << "\n";
    }
    return 0;
}
