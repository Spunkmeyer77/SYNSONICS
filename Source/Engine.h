// SYNSONICS - Transistor Labs
// Sound engine: C++ port of the gen~ engine of the Max for Live device (v1.1.4).
// Voices fitted to recordings of the original Mattel Synsonics Drums (model 5281).
#pragma once
#include <cmath>
#include <cstdint>
#include <algorithm>

namespace syn
{
enum Voice { BD = 0, SD, CH, OH, T1, T2, NumVoices };

struct EngineParams
{
    float lvl[NumVoices]  { 80.0f, 24.6f, 30.3f, 28.0f, 54.8f, 54.8f };   // 0..100, 80 = unity
    float tune[NumVoices] { 0, 0, 0, 0, 0, 0 };         // semitones (cymbals: tone -24..0)
    float dec[NumVoices]  { 67, 100, 67.4036789f, 32.5143967f, 100, 100 }; // percent
    float pan[NumVoices]  { 0, 0, 0, 0, 0, 0 };         // -50..50
    float on[NumVoices]   { 1, 1, 1, 1, 1, 1 };         // mute / solo result
    float sdAtt = 0.8f, ohAtt = 1.5f;                   // ms
    float velSens = 50.0f;                              // percent, fixed (no panel control since 1.1.1)
};

class Engine
{
public:
    void prepare (double sampleRate)
    {
        sr = sampleRate; dt = 1.0 / sr;
        bd = {}; sd = {}; cy = {}; t1 = {}; t2 = {};
        for (auto& m : mute) m = 1.0;
    }

    // vel 0..1. CH and OH share one cymbal voice and choke each other (like the hardware)
    void trigger (int voice, float vel, const EngineParams& p)
    {
        const double vs = p.velSens * 0.01;
        const double v = (1.0 - vs) + vs * vel;
        switch (voice)
        {
            case BD: bd.t = 0; bd.v = v; bd.ph = 0; break;
            case SD: sd.t = 0; sd.v = v; break;
            case OH: cy.t = 0; cy.open = true;  cy.v = v; break;
            case CH: cy.t = 0; cy.open = false; cy.v = v; break;
            case T1: t1.t = 0; t1.v = v; t1.ph = 0.75; break;
            case T2: t2.t = 0; t2.v = v; t2.ph = 0.75; break;
            default: break;
        }
    }

    void render (float* outL, float* outR, int n, const EngineParams& p)
    {
        constexpr double twopi = 6.283185307179586;
        constexpr double k = 0.7853981633974483;   // pi/4
        const double s2 = std::sqrt (2.0);
        // per-block constants
        const double afast = 1.0 - std::exp (-dt / 0.0001);
        const double bdds = p.dec[BD] * 0.01;
        const double arec = 1.0 - std::exp (-dt / (0.012 * std::sqrt (bdds)));
        const double ahp = 1.0 - std::exp (-twopi * 7.2 * dt);
        const double bdtf = std::pow (2.0, p.tune[BD] / 12.0);
        const double sdtf = std::pow (2.0, p.tune[SD] / 12.0);
        const double a3 = 1.0 - std::exp (-twopi * 3000.0 * sdtf * dt);
        const double a9 = 1.0 - std::exp (-twopi * 9000.0 * dt);
        const double a150 = 1.0 - std::exp (-twopi * 150.0 * dt);
        const double t1tf = std::pow (2.0, p.tune[T1] / 12.0);
        const double t2tf = std::pow (2.0, p.tune[T2] / 12.0);
        const double chtf = std::pow (2.0, p.tune[CH] / 12.0);
        const double ohtf = std::pow (2.0, p.tune[OH] / 12.0);
        const double sda = p.sdAtt * 0.001;
        const double sdrr = std::clamp ((p.sdAtt - 0.8) / 29.2, 0.0, 1.0);
        const double tt1 = 0.1594 * p.dec[T1] * 0.01;
        const double tt2 = 0.2551 * p.dec[T2] * 0.01;

        double ang[NumVoices], gl[NumVoices], gr[NumVoices];
        for (int i = 0; i < NumVoices; ++i)
        {
            ang[i] = (p.pan[i] / 50.0 + 1.0) * k;
            gl[i] = std::cos (ang[i]); gr[i] = std::sin (ang[i]);
        }

        for (int i = 0; i < n; ++i)
        {
            // ---------------- BASS DRUM: circuit click + pitched body
            const double bdx = bd.t < 0.004 ? bd.x + (0.7 - bd.x) * afast : bd.x + (5.0 - bd.x) * arec;
            const double bdlp = bd.lp + (bdx - bd.lp) * ahp;
            const double bdclick = -(bdx - bdlp) * 0.107;
            const double bdf = 58.0 * bdtf * (1.0 + 0.35 * std::exp (-bd.t / 0.018));
            const double bdph = bd.ph + bdf * dt;
            const double bdatt = std::clamp (bd.t / 0.0006, 0.0, 1.0);
            const double bdbody = 0.42 * std::exp (-bd.t / (0.075 * bdds)) * bdatt * std::sin (twopi * bdph);
            const double bdy = 0.7 * (0.6 * bdclick + bdbody) * bd.v;
            bd.x = bdx; bd.lp = bdlp; bd.ph = bdph - std::floor (bdph);

            // ---------------- SNARE: JFET-chopped slow noise + 73 Hz body, reverse-style attack
            double sdph = sd.ph + 9000.0 * sdtf * dt;
            const double sbit = bit();
            double sdhold = sd.hold;
            if (sdph >= 1.0) { sdph -= 1.0; sdhold = sbit; }
            const double sdlp1 = sd.lp1 + (sdhold - sd.lp1) * a3;
            const double sdlp2 = sd.lp2 + (bit() - sd.lp2) * a9;
            const double sdnz = (sdlp1 + 0.55 * sdlp2) * 1.1465;
            const double sdatt = std::clamp (sd.t / sda, 0.0, 1.0);
            const double sdsw = sd.t < sda ? (std::exp (std::min (-3.0 * (sda - sd.t) / sda, 0.0)) - 0.049787) / 0.950213
                                           : std::exp (std::min (-(sd.t - sda) / 0.0015, 0.0));
            const double sdenv = mix (0.2359 * std::exp (-sd.t / (0.0688 * p.dec[SD] * 0.01)) * sdatt, 0.2359 * sdsw, sdrr);
            const double sdbamp = mix (0.4011 * std::exp (-sd.t / 0.0127) * sdatt, 0.4011 * sdsw, sdrr);
            const double sdy = sd.v * (sdenv * sdnz + sdbamp * std::sin (twopi * 73.0164 * sdtf * sd.t - 0.5355));
            sd.ph = sdph; sd.hold = sdhold; sd.lp1 = sdlp1; sd.lp2 = sdlp2;

            // ---------------- CYMBAL (open / closed share the voice)
            const bool op = cy.open;
            double cyph = cy.ph + (op ? ohtf : chtf);
            const double cbit = bit();
            double cyhold = cy.hold;
            if (cyph >= 1.0) { cyph -= std::floor (cyph); cyhold = cbit; }
            const double cylp = cy.lp + (cyhold - cy.lp) * a150;
            const double cyn = (cyhold - cylp) * 1.016;
            const double cytau = op ? 0.2995 * p.dec[OH] * 0.01 : 0.0424 * p.dec[CH] * 0.01;
            const double cyc = op ? 0.0456 : 0.0327;
            const double cya = op ? 0.3032 : 0.3287;
            const double cyatt = op ? p.ohAtt * 0.001 : 0.0015;
            const double cynorm = cya * std::max (std::exp (-cy.t / cytau) - cyc, 0.0) / (1.0 - cyc) * std::clamp (cy.t / cyatt, 0.0, 1.0);
            const double cyrr = op ? std::clamp ((p.ohAtt - 1.5) / 28.5, 0.0, 1.0) : 0.0;
            const double cysw = cy.t < cyatt ? (std::exp (std::min (-3.0 * (cyatt - cy.t) / cyatt, 0.0)) - 0.049787) / 0.950213
                                             : std::exp (std::min (-(cy.t - cyatt) / 0.0015, 0.0));
            const double cyy = cy.v * mix (cynorm, cya * cysw, cyrr) * cyn;
            cy.ph = cyph; cy.hold = cyhold; cy.lp = cylp;

            // ---------------- TOMS: triangle VCO, linear fade, expo pitch drop
            const double t1y = tom (t1, tt1, 85.4015 * t1tf, 0.5712, 0.2555);
            const double t2y = tom (t2, tt2, 130.1867 * t2tf, 0.5637, 0.254);

            // ---------------- clocks
            bd.t = std::min (bd.t + dt, 10.0);
            sd.t = std::min (sd.t + dt, 10.0);
            cy.t = std::min (cy.t + dt, 10.0);
            t1.t = std::min (t1.t + dt, 10.0);
            t2.t = std::min (t2.t + dt, 10.0);

            // ---------------- mixer (level 80 = unity, equal-power pan, smoothed mute/solo)
            for (int m = 0; m < NumVoices; ++m) mute[m] += (p.on[m] - mute[m]) * 0.003;
            const int cv = op ? OH : CH;
            const double g[NumVoices] = { p.lvl[BD] * 0.0125 * s2 * mute[BD], p.lvl[SD] * 0.0125 * s2 * mute[SD],
                                          0, p.lvl[cv] * 0.0125 * s2 * mute[cv],
                                          p.lvl[T1] * 0.0125 * s2 * mute[T1], p.lvl[T2] * 0.0125 * s2 * mute[T2] };
            const double l = bdy * g[0] * gl[BD] + sdy * g[1] * gl[SD] + cyy * g[3] * gl[cv] + t1y * g[4] * gl[T1] + t2y * g[5] * gl[T2];
            const double r = bdy * g[0] * gr[BD] + sdy * g[1] * gr[SD] + cyy * g[3] * gr[cv] + t1y * g[4] * gr[T1] + t2y * g[5] * gr[T2];
            outL[i] += (float) l;
            outR[i] += (float) r;
        }
    }

private:
    struct Tom { double t = 10, v = 0, ph = 0.75; };
    struct { double t = 10, v = 0, x = 5, lp = 5, ph = 0; } bd;
    struct { double t = 10, v = 0, ph = 0, hold = 1, lp1 = 0, lp2 = 0; } sd;
    struct { double t = 10, v = 0, ph = 0, hold = 1, lp = 0; bool open = false; } cy;
    Tom t1, t2;
    double mute[NumVoices] { 1, 1, 1, 1, 1, 1 };
    double sr = 44100.0, dt = 1.0 / 44100.0;
    uint32_t rng = 0x5281u;

    static double mix (double a, double b, double x) { return a + (b - a) * x; }
    double bit()
    {
        rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
        return (rng & 0x80000000u) ? 1.0 : -1.0;
    }
    double tom (Tom& s, double T, double fe, double lnr, double A)
    {
        constexpr double twopi = 6.283185307179586;
        (void) twopi;
        const double r = std::clamp (1.0 - std::max (s.t - 0.0021, 0.0) / T, 0.0, 1.0);
        const double f = fe * std::exp (lnr * r);
        const double ph = s.ph + f * dt;
        const double fr = ph - std::floor (ph);
        const double tri = 4.0 * std::abs (fr - 0.5) - 1.0;
        const double q = s.t / 0.0009;
        const double b = s.t < 0.0009 ? 0.85 * q * q : (s.t < 0.0021 ? -(1.3 - 0.3 * (s.t - 0.0009) / 0.0012) : 0.0);
        const double on = s.t >= 0.0021 ? 1.0 : 0.0;
        s.ph = fr;
        return A * s.v * (r * tri * on + b);
    }
};
} // namespace syn
