#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <atomic>
#include <vector>
#include <cmath>
#include <algorithm>

struct WaveformSlice
{
    float inAmp = 0.0f;
    float bodyAmp = 0.0f;
    float sibAmp = 0.0f;
    float rawSibAmp = 0.0f;
};

struct ARESBiquad
{
    double b0 = 1.0, b1 = 0.0, b2 = 0.0;
    double a1 = 0.0, a2 = 0.0;
    double z1L = 0.0, z2L = 0.0;
    double z1R = 0.0, z2R = 0.0;

    void reset() noexcept
    {
        z1L = z2L = z1R = z2R = 0.0;
    }

    void setLowShelf(double sr, double freq, double gainDb, double q = 0.7071) noexcept
    {
        const double A = std::pow(10.0, gainDb / 40.0);
        const double w0 = 2.0 * juce::MathConstants<double>::pi * std::min(freq, sr * 0.45) / sr;
        const double cosW = std::cos(w0);
        const double sinW = std::sin(w0);
        const double alpha = sinW / (2.0 * q);
        const double twoSqrtAAlpha = 2.0 * std::sqrt(A) * alpha;
        const double a0 = (A + 1.0) + (A - 1.0) * cosW + twoSqrtAAlpha;
        b0 = (A * ((A + 1.0) - (A - 1.0) * cosW + twoSqrtAAlpha)) / a0;
        b1 = (2.0 * A * ((A - 1.0) - (A + 1.0) * cosW)) / a0;
        b2 = (A * ((A + 1.0) - (A - 1.0) * cosW - twoSqrtAAlpha)) / a0;
        a1 = (-2.0 * ((A - 1.0) + (A + 1.0) * cosW)) / a0;
        a2 = ((A + 1.0) + (A - 1.0) * cosW - twoSqrtAAlpha) / a0;
    }

    void setHighShelf(double sr, double freq, double gainDb, double q = 0.7071) noexcept
    {
        const double A = std::pow(10.0, gainDb / 40.0);
        const double w0 = 2.0 * juce::MathConstants<double>::pi * std::min(freq, sr * 0.45) / sr;
        const double cosW = std::cos(w0);
        const double sinW = std::sin(w0);
        const double alpha = sinW / (2.0 * q);
        const double twoSqrtAAlpha = 2.0 * std::sqrt(A) * alpha;
        const double a0 = (A + 1.0) - (A - 1.0) * cosW + twoSqrtAAlpha;
        b0 = (A * ((A + 1.0) + (A - 1.0) * cosW + twoSqrtAAlpha)) / a0;
        b1 = (-2.0 * A * ((A - 1.0) + (A + 1.0) * cosW)) / a0;
        b2 = (A * ((A + 1.0) + (A - 1.0) * cosW - twoSqrtAAlpha)) / a0;
        a1 = (2.0 * ((A - 1.0) - (A + 1.0) * cosW)) / a0;
        a2 = ((A + 1.0) - (A - 1.0) * cosW - twoSqrtAAlpha) / a0;
    }

    void setPeak(double sr, double freq, double gainDb, double q = 1.0) noexcept
    {
        const double A = std::pow(10.0, gainDb / 40.0);
        const double w0 = 2.0 * juce::MathConstants<double>::pi * std::min(freq, sr * 0.45) / sr;
        const double cosW = std::cos(w0);
        const double sinW = std::sin(w0);
        const double alpha = sinW / (2.0 * std::max(0.1, q));
        const double a0 = 1.0 + alpha / A;
        b0 = (1.0 + alpha * A) / a0;
        b1 = (-2.0 * cosW) / a0;
        b2 = (1.0 - alpha * A) / a0;
        a1 = (-2.0 * cosW) / a0;
        a2 = (1.0 - alpha / A) / a0;
    }

    void setHighPass(double sr, double freq, double q = 0.7071) noexcept
    {
        const double w0 = 2.0 * juce::MathConstants<double>::pi * std::min(freq, sr * 0.45) / sr;
        const double cosW = std::cos(w0);
        const double sinW = std::sin(w0);
        const double alpha = sinW / (2.0 * q);
        const double a0 = 1.0 + alpha;
        b0 = ((1.0 + cosW) * 0.5) / a0;
        b1 = -(1.0 + cosW) / a0;
        b2 = ((1.0 + cosW) * 0.5) / a0;
        a1 = (-2.0 * cosW) / a0;
        a2 = (1.0 - alpha) / a0;
    }

    void setLowPass(double sr, double freq, double q = 0.7071) noexcept
    {
        const double w0 = 2.0 * juce::MathConstants<double>::pi * std::min(freq, sr * 0.45) / sr;
        const double cosW = std::cos(w0);
        const double sinW = std::sin(w0);
        const double alpha = sinW / (2.0 * q);
        const double a0 = 1.0 + alpha;
        b0 = ((1.0 - cosW) * 0.5) / a0;
        b1 = (1.0 - cosW) / a0;
        b2 = ((1.0 - cosW) * 0.5) / a0;
        a1 = (-2.0 * cosW) / a0;
        a2 = (1.0 - alpha) / a0;
    }

    inline float processL(float x) noexcept
    {
        const double y = b0 * x + z1L;
        z1L = b1 * x - a1 * y + z2L;
        z2L = b2 * x - a2 * y;
        return static_cast<float>(y);
    }

    inline float processR(float x) noexcept
    {
        const double y = b0 * x + z1R;
        z1R = b1 * x - a1 * y + z2R;
        z2R = b2 * x - a2 * y;
        return static_cast<float>(y);
    }
};

struct LayerFxParams
{
    bool eqOn = false;
    float eqLow = 0.0f, eqMidFreq = 4000.0f, eqMidGain = 0.0f, eqHigh = 0.0f, eqTilt = 0.0f;

    bool dhOn = false;
    float dhFreq = 7200.0f, dhDepth = 45.0f, dhQ = 2.2f;

    bool compOn = false;
    float compThresh = -22.0f, compRatio = 4.0f, compAttMs = 1.5f, compRelMs = 45.0f, compMakeup = 0.0f;

    bool satOn = false;
    int satMode = 1;
    float satDrive = 25.0f, satTone = 0.0f, satMix = 100.0f;

    bool choOn = false;
    float choRate = 1.2f, choDepth = 35.0f, choMix = 30.0f;

    bool dlyOn = false;
    float dlyTimeMs = 240.0f, dlyFb = 32.0f, dlyHiCut = 6000.0f, dlyMix = 25.0f;
    bool dlyPingPong = true;

    bool revOn = false;
    float revSize = 55.0f, revDamp = 45.0f, revPreDelayMs = 18.0f, revMix = 28.0f;

    bool pitOn = false;
    float pitSemi = 0.0f, pitCents = 0.0f, pitMix = 50.0f;
};

class LayerDSP
{
public:
    enum FxModule { Eq = 0, DeHarsh = 1, Comp = 2, Sat = 3, Chorus = 4, Delay = 5, Reverb = 6, Pitch = 7 };

    void prepare(double sampleRate)
    {
        sr = sampleRate > 1000.0 ? sampleRate : 44100.0;
        reset();

        const size_t maxChorus = static_cast<size_t>(std::max(64, static_cast<int>(sr * 0.06)));
        chorusBufL.assign(maxChorus, 0.0f);
        chorusBufR.assign(maxChorus, 0.0f);

        const size_t maxDelay = static_cast<size_t>(std::max(256, static_cast<int>(sr * 1.2)));
        delayBufL.assign(maxDelay, 0.0f);
        delayBufR.assign(maxDelay, 0.0f);

        const int combTimes[4] = { 1116, 1188, 1277, 1356 };
        const double scale = sr / 44100.0;
        for (int i = 0; i < 4; ++i)
        {
            combsL[i].buf.assign(static_cast<size_t>(std::max(16, static_cast<int>(combTimes[i] * scale))), 0.0f);
            combsL[i].idx = 0;
            combsL[i].lp = 0.0f;

            combsR[i].buf.assign(static_cast<size_t>(std::max(16, static_cast<int>((combTimes[i] + 23) * scale))), 0.0f);
            combsR[i].idx = 0;
            combsR[i].lp = 0.0f;
        }

        const int apTimes[2] = { 556, 441 };
        for (int i = 0; i < 2; ++i)
        {
            apsL[i].buf.assign(static_cast<size_t>(std::max(16, static_cast<int>(apTimes[i] * scale))), 0.0f);
            apsL[i].idx = 0;

            apsR[i].buf.assign(static_cast<size_t>(std::max(16, static_cast<int>((apTimes[i] + 23) * scale))), 0.0f);
            apsR[i].idx = 0;
        }

        const size_t maxPreDelay = static_cast<size_t>(std::max(32, static_cast<int>(sr * 0.15)));
        preDelayBufL.assign(maxPreDelay, 0.0f);
        preDelayBufR.assign(maxPreDelay, 0.0f);

        const size_t maxPitch = static_cast<size_t>(std::max(128, static_cast<int>(sr * 0.08)));
        pitchBufL.assign(maxPitch, 0.0f);
        pitchBufR.assign(maxPitch, 0.0f);
    }

    void reset()
    {
        eqLow.reset(); eqMid.reset(); eqHigh.reset(); eqTiltL.reset(); eqTiltH.reset();
        satTone.reset(); deharshFilter.reset(); delayLp.reset();
        deharshEnv = 0.0f;
        compEnv = 0.0f;
        compGrDb = 0.0f;
        chorusIdx = 0; chorusPhase = 0.0;
        delayIdx = 0;
        preDelayIdx = 0;
        pitchWrite = 0; pitchPhase = 0.0;

        std::fill(chorusBufL.begin(), chorusBufL.end(), 0.0f);
        std::fill(chorusBufR.begin(), chorusBufR.end(), 0.0f);
        std::fill(delayBufL.begin(), delayBufL.end(), 0.0f);
        std::fill(delayBufR.begin(), delayBufR.end(), 0.0f);
        std::fill(preDelayBufL.begin(), preDelayBufL.end(), 0.0f);
        std::fill(preDelayBufR.begin(), preDelayBufR.end(), 0.0f);
        std::fill(pitchBufL.begin(), pitchBufL.end(), 0.0f);
        std::fill(pitchBufR.begin(), pitchBufR.end(), 0.0f);

        for (auto& c : combsL) { std::fill(c.buf.begin(), c.buf.end(), 0.0f); c.idx = 0; c.lp = 0.0f; }
        for (auto& c : combsR) { std::fill(c.buf.begin(), c.buf.end(), 0.0f); c.idx = 0; c.lp = 0.0f; }
        for (auto& a : apsL) { std::fill(a.buf.begin(), a.buf.end(), 0.0f); a.idx = 0; }
        for (auto& a : apsR) { std::fill(a.buf.begin(), a.buf.end(), 0.0f); a.idx = 0; }
    }

    void updateCoeffs(const LayerFxParams& p)
    {
        eqLow.setLowShelf(sr, 220.0, p.eqLow);
        eqMid.setPeak(sr, p.eqMidFreq, p.eqMidGain, 1.0);
        eqHigh.setHighShelf(sr, 6500.0, p.eqHigh);
        eqTiltL.setLowShelf(sr, 1200.0, -p.eqTilt * 0.5, 0.5);
        eqTiltH.setHighShelf(sr, 1200.0, p.eqTilt * 0.5, 0.5);
        const double toneFreq = 2500.0 + ((p.satTone + 100.0) / 200.0) * 14000.0;
        satTone.setLowPass(sr, toneFreq, 0.7071);
        delayLp.setLowPass(sr, p.dlyHiCut, 0.7071);

        compAttCoeff = std::exp(-1.0f / (std::max(0.2f, p.compAttMs) * 0.001f * static_cast<float>(sr)));
        compRelCoeff = std::exp(-1.0f / (std::max(5.0f, p.compRelMs) * 0.001f * static_cast<float>(sr)));
        dhAttCoeff = std::exp(-1.0f / (1.5f * 0.001f * static_cast<float>(sr)));
        dhRelCoeff = std::exp(-1.0f / (40.0f * 0.001f * static_cast<float>(sr)));
    }

    inline float readInterp(const std::vector<float>& buf, double readPos) const noexcept
    {
        const int len = static_cast<int>(buf.size());
        if (len <= 1) return 0.0f;
        double p = std::fmod(readPos, static_cast<double>(len));
        if (p < 0.0) p += static_cast<double>(len);
        const int i0 = static_cast<int>(p);
        const int i1 = (i0 + 1) % len;
        const float frac = static_cast<float>(p - i0);
        return buf[static_cast<size_t>(i0)] * (1.0f - frac) + buf[static_cast<size_t>(i1)] * frac;
    }

    void processSample(float& l, float& r, const LayerFxParams& fx, const std::array<int, 8>& order, int sampleIdx) noexcept
    {
        compGrDb = 0.0f;

        for (int m = 0; m < 8; ++m)
        {
            const int mod = order[static_cast<size_t>(m)];

            if (mod == Eq && fx.eqOn)
            {
                l = eqLow.processL(l); r = eqLow.processR(r);
                l = eqMid.processL(l); r = eqMid.processR(r);
                l = eqHigh.processL(l); r = eqHigh.processR(r);
                if (std::abs(fx.eqTilt) > 0.05f)
                {
                    l = eqTiltL.processL(l); r = eqTiltL.processR(r);
                    l = eqTiltH.processL(l); r = eqTiltH.processR(r);
                }
            }
            else if (mod == DeHarsh && fx.dhOn)
            {
                const float det = std::max(std::abs(l), std::abs(r));
                deharshEnv = det > deharshEnv
                    ? dhAttCoeff * deharshEnv + (1.0f - dhAttCoeff) * det
                    : dhRelCoeff * deharshEnv + (1.0f - dhRelCoeff) * det;
                const float envDb = 20.0f * std::log10(std::max(1e-6f, deharshEnv));
                const float over = std::max(0.0f, envDb + 36.0f);
                const float cutDb = -std::min(18.0f, (fx.dhDepth / 100.0f) * over * 0.45f);
                if ((sampleIdx & 15) == 0)
                    deharshFilter.setPeak(sr, fx.dhFreq, cutDb, fx.dhQ);
                l = deharshFilter.processL(l);
                r = deharshFilter.processR(r);
            }
            else if (mod == Comp && fx.compOn)
            {
                const float det = std::max(std::abs(l), std::abs(r));
                compEnv = det > compEnv
                    ? compAttCoeff * compEnv + (1.0f - compAttCoeff) * det
                    : compRelCoeff * compEnv + (1.0f - compRelCoeff) * det;
                const float envDb = 20.0f * std::log10(std::max(1e-6f, compEnv));
                float grDb = 0.0f;
                if (envDb > fx.compThresh)
                {
                    const float slope = 1.0f - 1.0f / std::max(1.0f, fx.compRatio);
                    grDb = -slope * (envDb - fx.compThresh);
                }
                compGrDb = grDb;
                const float g = std::pow(10.0f, (grDb + fx.compMakeup) / 20.0f);
                l *= g;
                r *= g;
            }
            else if (mod == Sat && fx.satOn)
            {
                const float driveAmt = 1.0f + (fx.satDrive / 100.0f) * 7.5f;
                const float mix = fx.satMix / 100.0f;
                float satL = l, satR = r;
                if (fx.satMode == 0)
                {
                    const float norm = std::tanh(driveAmt * 0.65f + 0.35f);
                    satL = std::tanh(l * driveAmt + 0.08f * l * l) / norm;
                    satR = std::tanh(r * driveAmt + 0.08f * r * r) / norm;
                }
                else if (fx.satMode == 1)
                {
                    const float norm = std::max(1.0f, std::sqrt(driveAmt) * 0.85f);
                    satL = std::tanh(l * driveAmt) / norm;
                    satR = std::tanh(r * driveAmt) / norm;
                }
                else
                {
                    const float xL = l * driveAmt;
                    const float xR = r * driveAmt;
                    satL = (xL / (1.0f + std::abs(xL))) * 1.15f;
                    satR = (xR / (1.0f + std::abs(xR))) * 1.15f;
                }
                satL = satTone.processL(satL);
                satR = satTone.processR(satR);
                l = l * (1.0f - mix) + satL * mix;
                r = r * (1.0f - mix) + satR * mix;
            }
            else if (mod == Chorus && fx.choOn)
            {
                const int cLen = static_cast<int>(chorusBufL.size());
                chorusBufL[static_cast<size_t>(chorusIdx)] = l;
                chorusBufR[static_cast<size_t>(chorusIdx)] = r;
                chorusPhase = std::fmod(chorusPhase + fx.choRate / sr, 1.0);
                const double lfoL = 0.5 + 0.5 * std::sin(2.0 * juce::MathConstants<double>::pi * chorusPhase);
                const double lfoR = 0.5 + 0.5 * std::sin(2.0 * juce::MathConstants<double>::pi * chorusPhase + juce::MathConstants<double>::halfPi);
                const double baseDelay = sr * 0.012;
                const double modDepth = sr * 0.008 * (fx.choDepth / 100.0);
                const float wetL = readInterp(chorusBufL, chorusIdx - (baseDelay + lfoL * modDepth));
                const float wetR = readInterp(chorusBufR, chorusIdx - (baseDelay + lfoR * modDepth));
                chorusIdx = (chorusIdx + 1) % cLen;
                const float mix = fx.choMix / 100.0f;
                l = l * (1.0f - mix * 0.5f) + wetL * mix;
                r = r * (1.0f - mix * 0.5f) + wetR * mix;
            }
            else if (mod == Delay && fx.dlyOn)
            {
                const int dLen = static_cast<int>(delayBufL.size());
                const int delaySamps = juce::jlimit(1, dLen - 2, static_cast<int>((fx.dlyTimeMs / 1000.0) * sr));
                const int readPos = (delayIdx - delaySamps + dLen) % dLen;
                float dL = delayLp.processL(delayBufL[static_cast<size_t>(readPos)]);
                float dR = delayLp.processR(delayBufR[static_cast<size_t>(readPos)]);
                const float fb = std::min(0.88f, fx.dlyFb / 100.0f);
                if (fx.dlyPingPong)
                {
                    delayBufL[static_cast<size_t>(delayIdx)] = l + dR * fb;
                    delayBufR[static_cast<size_t>(delayIdx)] = r + dL * fb;
                }
                else
                {
                    delayBufL[static_cast<size_t>(delayIdx)] = l + dL * fb;
                    delayBufR[static_cast<size_t>(delayIdx)] = r + dR * fb;
                }
                delayIdx = (delayIdx + 1) % dLen;
                const float mix = fx.dlyMix / 100.0f;
                l += dL * mix;
                r += dR * mix;
            }
            else if (mod == Reverb && fx.revOn)
            {
                const int pLen = static_cast<int>(preDelayBufL.size());
                const int pdSamps = juce::jlimit(1, pLen - 2, static_cast<int>((fx.revPreDelayMs / 1000.0) * sr));
                const int pdRead = (preDelayIdx - pdSamps + pLen) % pLen;
                const float pL = preDelayBufL[static_cast<size_t>(pdRead)];
                const float pR = preDelayBufR[static_cast<size_t>(pdRead)];
                preDelayBufL[static_cast<size_t>(preDelayIdx)] = l;
                preDelayBufR[static_cast<size_t>(preDelayIdx)] = r;
                preDelayIdx = (preDelayIdx + 1) % pLen;

                const float roomFb = 0.62f + (fx.revSize / 100.0f) * 0.31f;
                const float damp = 0.1f + (fx.revDamp / 100.0f) * 0.65f;
                float revL = 0.0f, revR = 0.0f;
                const float monoIn = (pL + pR) * 0.25f;

                for (size_t c = 0; c < 4; ++c)
                {
                    auto& cL = combsL[c];
                    const float outC = cL.buf[static_cast<size_t>(cL.idx)];
                    cL.lp = outC * (1.0f - damp) + cL.lp * damp;
                    cL.buf[static_cast<size_t>(cL.idx)] = monoIn + cL.lp * roomFb;
                    cL.idx = (cL.idx + 1) % static_cast<int>(cL.buf.size());
                    revL += outC;

                    auto& cR = combsR[c];
                    const float outCR = cR.buf[static_cast<size_t>(cR.idx)];
                    cR.lp = outCR * (1.0f - damp) + cR.lp * damp;
                    cR.buf[static_cast<size_t>(cR.idx)] = monoIn + cR.lp * roomFb;
                    cR.idx = (cR.idx + 1) % static_cast<int>(cR.buf.size());
                    revR += outCR;
                }
                for (size_t a = 0; a < 2; ++a)
                {
                    auto& aL = apsL[a];
                    const float bL = aL.buf[static_cast<size_t>(aL.idx)];
                    const float vL = -revL + bL;
                    aL.buf[static_cast<size_t>(aL.idx)] = revL + bL * 0.5f;
                    aL.idx = (aL.idx + 1) % static_cast<int>(aL.buf.size());
                    revL = vL;

                    auto& aR = apsR[a];
                    const float bR = aR.buf[static_cast<size_t>(aR.idx)];
                    const float vR = -revR + bR;
                    aR.buf[static_cast<size_t>(aR.idx)] = revR + bR * 0.5f;
                    aR.idx = (aR.idx + 1) % static_cast<int>(aR.buf.size());
                    revR = vR;
                }
                const float mix = fx.revMix / 100.0f;
                l = l * (1.0f - mix * 0.35f) + revL * mix * 0.35f;
                r = r * (1.0f - mix * 0.35f) + revR * mix * 0.35f;
            }
            else if (mod == Pitch && fx.pitOn)
            {
                if (std::abs(fx.pitSemi) < 0.01f && std::abs(fx.pitCents) < 0.5f)
                    continue;
                const int pLen = static_cast<int>(pitchBufL.size());
                pitchBufL[static_cast<size_t>(pitchWrite)] = l;
                pitchBufR[static_cast<size_t>(pitchWrite)] = r;
                const double semiTotal = fx.pitSemi + fx.pitCents / 100.0;
                const double ratio = std::pow(2.0, semiTotal / 12.0);
                const double win = pLen * 0.65;
                const double freq = (1.0 - ratio) * sr / win;
                pitchPhase = std::fmod(pitchPhase + freq / sr, 1.0);
                if (pitchPhase < 0.0) pitchPhase += 1.0;

                const double phA = pitchPhase;
                const double phB = std::fmod(pitchPhase + 0.5, 1.0);
                const float wA = static_cast<float>(0.5 * (1.0 - std::cos(2.0 * juce::MathConstants<double>::pi * phA)));
                const float wB = static_cast<float>(0.5 * (1.0 - std::cos(2.0 * juce::MathConstants<double>::pi * phB)));

                const float sAL = readInterp(pitchBufL, pitchWrite - phA * win - 4.0);
                const float sBL = readInterp(pitchBufL, pitchWrite - phB * win - 4.0);
                const float sAR = readInterp(pitchBufR, pitchWrite - phA * win - 4.0);
                const float sBR = readInterp(pitchBufR, pitchWrite - phB * win - 4.0);

                pitchWrite = (pitchWrite + 1) % pLen;
                const float wetL = sAL * wA + sBL * wB;
                const float wetR = sAR * wA + sBR * wB;
                const float mix = fx.pitMix / 100.0f;
                l = l * (1.0f - mix) + wetL * mix;
                r = r * (1.0f - mix) + wetR * mix;
            }
        }
    }

    float compGrDb = 0.0f;

private:
    double sr = 44100.0;
    ARESBiquad eqLow, eqMid, eqHigh, eqTiltL, eqTiltH, satTone, deharshFilter, delayLp;
    float deharshEnv = 0.0f, compEnv = 0.0f;
    float compAttCoeff = 0.99f, compRelCoeff = 0.999f;
    float dhAttCoeff = 0.99f, dhRelCoeff = 0.999f;

    std::vector<float> chorusBufL, chorusBufR;
    int chorusIdx = 0;
    double chorusPhase = 0.0;

    std::vector<float> delayBufL, delayBufR;
    int delayIdx = 0;

    struct Comb { std::vector<float> buf; int idx = 0; float lp = 0.0f; };
    struct AllPass { std::vector<float> buf; int idx = 0; };
    std::array<Comb, 4> combsL, combsR;
    std::array<AllPass, 2> apsL, apsR;
    std::vector<float> preDelayBufL, preDelayBufR;
    int preDelayIdx = 0;

    std::vector<float> pitchBufL, pitchBufR;
    int pitchWrite = 0;
    double pitchPhase = 0.0;
};

class AREsserAudioProcessor : public juce::AudioProcessor
{
public:
    AREsserAudioProcessor();
    ~AREsserAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.5; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgramIdx; }
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    std::array<std::atomic<int>, 8> sibOrder;
    std::array<std::atomic<int>, 8> bodyOrder;
    void moveFxModule(bool isSibilance, int modId, int delta);

    void setActiveABSlot(int slot);
    int getActiveABSlot() const noexcept { return activeSlot; }

    std::atomic<float> meterSibOutDb { -60.0f };
    std::atomic<float> meterBodyOutDb { -60.0f };
    std::atomic<float> meterSibGrDb { 0.0f };
    std::atomic<float> meterBodyGrDb { 0.0f };
    std::atomic<float> meterSepRatio { 0.0f };
    std::atomic<float> meterOutPeakL { 0.0f };
    std::atomic<float> meterOutPeakR { 0.0f };

    static constexpr int kWaveHistorySize = 256;
    std::array<WaveformSlice, kWaveHistorySize> waveRing {};
    std::atomic<int> waveWriteIdx { 0 };

    static constexpr int kFftSize = 2048;
    std::array<float, kFftSize> specInRing {};
    std::array<float, kFftSize> specSibRing {};
    std::array<float, kFftSize> specBodyRing {};
    std::atomic<int> specWriteIdx { 0 };
    std::atomic<double> currentSampleRate { 44100.0 };

private:
    double sr = 44100.0;
    int currentProgramIdx = 0;
    int activeSlot = 0;
    juce::ValueTree slotAState, slotBState;

    ARESBiquad hpMin1, hpMin2, lpMin1, lpMin2;
    ARESBiquad lpMax1, lpMax2, hpMax1, hpMax2;
    ARESBiquad bodyLpRef;

    float hfEnv = 0.0f, lfEnv = 0.0f, maskSmooth = 0.0f;
    int prevSignL = 1;
    float zcrSmooth = 0.0f;

    float lastMinFreq = -1.0f, lastMaxFreq = -1.0f;
    LayerDSP sibDsp, bodyDsp;

    int waveSampleAccum = 0;
    float waveAccIn = 0.0f, waveAccBody = 0.0f, waveAccSib = 0.0f, waveAccRawSib = 0.0f;

    void initDefaultOrders();
    void loadLayerFxFromAPVTS(const juce::String& prefix, LayerFxParams& out) const;
    juce::ValueTree captureSlotTree() const;
    void restoreSlotTree(const juce::ValueTree& tree);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AREsserAudioProcessor)
};
