#pragma once
#include <juce_core/juce_core.h>
#include <array>
#include <vector>
#include <cmath>
#include <algorithm>

struct BassEvent { int bar = 0, step = 0, dur = 1, vel = 90, deg = 0, oct = 0; };
struct BassNote  { double start = 0.0, length = 0.25; int pitch = 36, vel = 90; };

struct GenSettings
{
    int style = 3, scale = 0, root = 0, bars = 2, range = 2;
    float density = 0.7f, swing = 0.2f, rnd = 0.5f, gate = 0.9f;
};

namespace BassGenerator
{
    struct StyleDef
    {
        std::array<float, 16> steps;
        std::array<float, 7> degW;
        std::vector<std::pair<int, float>> durs;
        float octP;
        int vel;
    };

    // 0 melodic techno, 1 tech house, 2 techno, 3 indie dance (modern), 4 progressive
    inline const std::array<StyleDef, 5>& styles()
    {
        static const std::array<StyleDef, 5> s = {{
            { std::array<float,16>{{0.9f,0.35f,0.95f,0.4f, 0.5f,0.35f,0.95f,0.4f, 0.5f,0.35f,0.95f,0.4f, 0.5f,0.35f,0.95f,0.45f}},
              std::array<float,7>{{10.f,0.5f,2.f,1.5f,4.f,1.f,3.f}},
              std::vector<std::pair<int,float>>{{1,3.f},{2,3.f},{4,2.f}}, 0.10f, 92 },
            { std::array<float,16>{{1.f,0.f,0.f,0.45f, 0.f,0.3f,0.8f,0.f, 0.4f,0.f,0.35f,0.7f, 0.f,0.3f,0.75f,0.3f}},
              std::array<float,7>{{8.f,1.f,2.f,1.f,4.f,1.f,3.5f}},
              std::vector<std::pair<int,float>>{{1,4.f},{2,3.f},{3,1.f}}, 0.15f, 100 },
            { std::array<float,16>{{0.95f,0.7f,0.9f,0.7f, 0.95f,0.7f,0.9f,0.7f, 0.95f,0.7f,0.9f,0.7f, 0.95f,0.7f,0.9f,0.75f}},
              std::array<float,7>{{14.f,0.5f,0.5f,0.f,2.f,0.f,2.f}},
              std::vector<std::pair<int,float>>{{1,8.f},{2,2.f}}, 0.05f, 105 },
            { std::array<float,16>{{1.f,0.f,0.15f,0.f, 0.2f,0.f,0.9f,0.2f, 0.f,0.1f,0.85f,0.f, 0.25f,0.f,0.8f,0.3f}},
              std::array<float,7>{{8.f,1.f,3.f,1.5f,4.f,2.f,4.f}},
              std::vector<std::pair<int,float>>{{1,2.f},{2,3.f},{3,2.f},{4,3.f}}, 0.15f, 96 },
            { std::array<float,16>{{1.f,0.f,0.f,0.1f, 0.f,0.f,0.7f,0.f, 0.3f,0.f,0.6f,0.f, 0.f,0.f,0.5f,0.2f}},
              std::array<float,7>{{7.f,1.f,3.f,1.f,4.f,2.f,3.f}},
              std::vector<std::pair<int,float>>{{2,2.f},{4,3.f},{6,2.f},{8,1.f}}, 0.08f, 88 }
        }};
        return s;
    }

    inline const int (&scaleIntervals(int idx))[7]
    {
        static const int sc[4][7] = {
            {0,2,3,5,7,8,10},   // minor
            {0,2,3,5,7,9,10},   // dorian
            {0,1,3,5,7,8,10},   // phrygian
            {0,2,3,5,7,8,11}    // harmonic minor
        };
        return sc[juce::jlimit(0, 3, idx)];
    }

    inline int weightedPick(const float* w, int n, juce::Random& r)
    {
        float sum = 0.f;
        for (int i = 0; i < n; ++i) sum += w[i];
        if (sum <= 0.f) return 0;
        float x = r.nextFloat() * sum;
        for (int i = 0; i < n; ++i) { x -= w[i]; if (x <= 0.f) return i; }
        return n - 1;
    }

    inline void pickPitch(BassEvent& ev, const BassEvent* prev, const GenSettings& s, juce::Random& r)
    {
        const auto& st = styles()[(size_t) s.style];
        float w[7];
        for (int i = 0; i < 7; ++i)
            w[i] = st.degW[(size_t) i] * (i == 0 ? (1.5f - s.rnd) : (0.3f + s.rnd));

        if (prev != nullptr && r.nextFloat() < (1.f - s.rnd) * 0.5f) ev.deg = prev->deg;
        else ev.deg = weightedPick(w, 7, r);

        ev.oct = 0;
        if (s.range > 1 && r.nextFloat() < st.octP * (0.5f + s.rnd))
            ev.oct = 1 + r.nextInt(s.range - 1);
    }

    inline std::vector<BassEvent> genRhythmBar(int bar, const GenSettings& s, juce::Random& r)
    {
        const auto& st = styles()[(size_t) s.style];
        std::vector<BassEvent> ev;

        for (int step = 0; step < 16; ++step)
        {
            float p = st.steps[(size_t) step] * s.density * 1.4f;
            if (step == 0) p = std::max(p, 0.9f);
            if (r.nextFloat() < std::min(p, 1.0f))
            {
                const int accent = step == 0 ? 10 : (step % 4 == 2 ? 6 : 0);
                BassEvent e;
                e.bar = bar; e.step = step;
                e.vel = juce::jlimit(40, 127, st.vel + accent + r.nextInt(17) - 8);
                ev.push_back(e);
            }
        }
        if (ev.empty())
        {
            BassEvent e; e.bar = bar; e.step = 0; e.dur = 4; e.vel = st.vel;
            ev.push_back(e);
        }
        for (size_t i = 0; i < ev.size(); ++i)
        {
            const int next = (i + 1 < ev.size()) ? ev[i + 1].step : 16;
            const int maxd = std::max(1, next - ev[i].step);
            std::vector<int> opts; std::vector<float> ws;
            for (const auto& d : st.durs)
                if (d.first <= maxd) { opts.push_back(d.first); ws.push_back(d.second); }
            ev[i].dur = opts.empty() ? maxd : opts[(size_t) weightedPick(ws.data(), (int) ws.size(), r)];
        }
        return ev;
    }

    inline void assignPitches(std::vector<BassEvent>& list, const GenSettings& s, juce::Random& r)
    {
        const BassEvent* prev = nullptr;
        for (auto& e : list) { pickPitch(e, prev, s, r); prev = &e; }
    }

    inline void mutateList(std::vector<BassEvent>& list, float amount, const GenSettings& s, juce::Random& r)
    {
        const BassEvent* prev = nullptr;
        for (auto& e : list)
        {
            if (r.nextFloat() < amount) pickPitch(e, prev, s, r);
            if (r.nextFloat() < amount * 0.3f)
                e.vel = juce::jlimit(40, 127, e.vel + r.nextInt(25) - 12);
            prev = &e;
        }
    }

    inline std::vector<BassEvent> generate(const GenSettings& s, juce::Random& r)
    {
        auto base = genRhythmBar(0, s, r);
        assignPitches(base, s, r);
        std::vector<BassEvent> all = base;
        for (int b = 1; b < s.bars; ++b)
        {
            auto bar = base;
            for (auto& e : bar) e.bar = b;
            if (b == s.bars - 1) mutateList(bar, 0.35f, s, r);   // «филл» в последнем такте
            else if (b % 2 == 1) mutateList(bar, 0.15f, s, r);
            all.insert(all.end(), bar.begin(), bar.end());
        }
        return all;
    }

    inline std::vector<BassNote> toNotes(const std::vector<BassEvent>& ev, const GenSettings& s)
    {
        const auto& sc = scaleIntervals(s.scale);
        const int base = 36 + (s.root > 6 ? s.root - 12 : s.root);
        std::vector<BassNote> out;
        for (const auto& e : ev)
        {
            BassNote n;
            n.pitch  = juce::jlimit(12, 84, base + sc[juce::jlimit(0, 6, e.deg)] + 12 * e.oct);
            const double shift = (e.step % 2 == 1) ? (double) s.swing * 0.1 : 0.0;
            n.start  = e.bar * 4.0 + e.step * 0.25 + shift;
            n.length = std::max(0.1, e.dur * 0.25 * (double) s.gate);
            n.vel    = e.vel;
            out.push_back(n);
        }
        return out;
    }

    inline int numBars(const std::vector<BassEvent>& ev)
    {
        int m = 0;
        for (const auto& e : ev) m = std::max(m, e.bar + 1);
        return std::max(1, m);
    }

    inline juce::String serialise(const std::vector<BassEvent>& ev)
    {
        juce::String s;
        for (const auto& e : ev)
            s << e.bar << "," << e.step << "," << e.dur << "," << e.vel << "," << e.deg << "," << e.oct << ";";
        return s;
    }

    inline std::vector<BassEvent> deserialise(const juce::String& str)
    {
        std::vector<BassEvent> out;
        juce::StringArray items;
        items.addTokens(str, ";", "");
        for (const auto& it : items)
        {
            juce::StringArray f;
            f.addTokens(it, ",", "");
            if (f.size() == 6)
            {
                BassEvent e;
                e.bar = f[0].getIntValue(); e.step = f[1].getIntValue(); e.dur = f[2].getIntValue();
                e.vel = f[3].getIntValue(); e.deg = f[4].getIntValue(); e.oct = f[5].getIntValue();
                out.push_back(e);
            }
        }
        return out;
    }
}
