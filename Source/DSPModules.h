#pragma once
#include <JuceHeader.h>
#include <array>
#include <cmath>

namespace thunderdsp
{

constexpr float kPi = juce::MathConstants<float>::pi;
constexpr float kTwoPi = juce::MathConstants<float>::twoPi;

inline float fastTanh(float x) noexcept
{
    return std::tanh(x);
}

// ============================================================================
// Zero-Allocation Biquad Filter (RBJ Cookbook, stereo)
// ============================================================================
class Biquad
{
public:
    void reset() noexcept
    {
        z1.fill(0.0f);
        z2.fill(0.0f);
    }

    void setLowPass(double sr, float freq, float q = 0.7071f) noexcept
    {
        freq = juce::jlimit(20.0f, static_cast<float>(sr * 0.45), freq);
        const float w0 = kTwoPi * freq / static_cast<float>(sr);
        const float cosW = std::cos(w0);
        const float alpha = std::sin(w0) / (2.0f * q);
        const float a0Inv = 1.0f / (1.0f + alpha);
        b0 = ((1.0f - cosW) * 0.5f) * a0Inv;
        b1 = (1.0f - cosW) * a0Inv;
        b2 = b0;
        a1 = (-2.0f * cosW) * a0Inv;
        a2 = (1.0f - alpha) * a0Inv;
    }

    void setHighPass(double sr, float freq, float q = 0.7071f) noexcept
    {
        freq = juce::jlimit(10.0f, static_cast<float>(sr * 0.45), freq);
        const float w0 = kTwoPi * freq / static_cast<float>(sr);
        const float cosW = std::cos(w0);
        const float alpha = std::sin(w0) / (2.0f * q);
        const float a0Inv = 1.0f / (1.0f + alpha);
        b0 = ((1.0f + cosW) * 0.5f) * a0Inv;
        b1 = -(1.0f + cosW) * a0Inv;
        b2 = b0;
        a1 = (-2.0f * cosW) * a0Inv;
        a2 = (1.0f - alpha) * a0Inv;
    }

    void setBandPass(double sr, float freq, float q = 1.0f) noexcept
    {
        freq = juce::jlimit(20.0f, static_cast<float>(sr * 0.45), freq);
        const float w0 = kTwoPi * freq / static_cast<float>(sr);
        const float cosW = std::cos(w0);
        const float alpha = std::sin(w0) / (2.0f * q);
        const float a0Inv = 1.0f / (1.0f + alpha);
        b0 = alpha * a0Inv;
        b1 = 0.0f;
        b2 = -alpha * a0Inv;
        a1 = (-2.0f * cosW) * a0Inv;
        a2 = (1.0f - alpha) * a0Inv;
    }

    void setPeak(double sr, float freq, float q, float gainDb) noexcept
    {
        freq = juce::jlimit(20.0f, static_cast<float>(sr * 0.45), freq);
        const float A = std::pow(10.0f, gainDb / 40.0f);
        const float w0 = kTwoPi * freq / static_cast<float>(sr);
        const float cosW = std::cos(w0);
        const float alpha = std::sin(w0) / (2.0f * q);
        const float a0Inv = 1.0f / (1.0f + alpha / A);
        b0 = (1.0f + alpha * A) * a0Inv;
        b1 = (-2.0f * cosW) * a0Inv;
        b2 = (1.0f - alpha * A) * a0Inv;
        a1 = (-2.0f * cosW) * a0Inv;
        a2 = (1.0f - alpha / A) * a0Inv;
    }

    void setLowShelf(double sr, float freq, float slope, float gainDb) noexcept
    {
        freq = juce::jlimit(20.0f, static_cast<float>(sr * 0.45), freq);
        const float A = std::pow(10.0f, gainDb / 40.0f);
        const float w0 = kTwoPi * freq / static_cast<float>(sr);
        const float cosW = std::cos(w0);
        const float sinW = std::sin(w0);
        const float alpha = sinW * 0.5f * std::sqrt((A + 1.0f / A) * (1.0f / slope - 1.0f) + 2.0f);
        const float twoSqrtAAlpha = 2.0f * std::sqrt(A) * alpha;
        const float a0Inv = 1.0f / ((A + 1.0f) + (A - 1.0f) * cosW + twoSqrtAAlpha);
        b0 = (A * ((A + 1.0f) - (A - 1.0f) * cosW + twoSqrtAAlpha)) * a0Inv;
        b1 = (2.0f * A * ((A - 1.0f) - (A + 1.0f) * cosW)) * a0Inv;
        b2 = (A * ((A + 1.0f) - (A - 1.0f) * cosW - twoSqrtAAlpha)) * a0Inv;
        a1 = (-2.0f * ((A - 1.0f) + (A + 1.0f) * cosW)) * a0Inv;
        a2 = ((A + 1.0f) + (A - 1.0f) * cosW - twoSqrtAAlpha) * a0Inv;
    }

    void setHighShelf(double sr, float freq, float slope, float gainDb) noexcept
    {
        freq = juce::jlimit(20.0f, static_cast<float>(sr * 0.45), freq);
        const float A = std::pow(10.0f, gainDb / 40.0f);
        const float w0 = kTwoPi * freq / static_cast<float>(sr);
        const float cosW = std::cos(w0);
        const float sinW = std::sin(w0);
        const float alpha = sinW * 0.5f * std::sqrt((A + 1.0f / A) * (1.0f / slope - 1.0f) + 2.0f);
        const float twoSqrtAAlpha = 2.0f * std::sqrt(A) * alpha;
        const float a0Inv = 1.0f / ((A + 1.0f) - (A - 1.0f) * cosW + twoSqrtAAlpha);
        b0 = (A * ((A + 1.0f) + (A - 1.0f) * cosW + twoSqrtAAlpha)) * a0Inv;
        b1 = (-2.0f * A * ((A - 1.0f) + (A + 1.0f) * cosW)) * a0Inv;
        b2 = (A * ((A + 1.0f) + (A - 1.0f) * cosW - twoSqrtAAlpha)) * a0Inv;
        a1 = (2.0f * ((A - 1.0f) - (A + 1.0f) * cosW)) * a0Inv;
        a2 = ((A + 1.0f) - (A - 1.0f) * cosW - twoSqrtAAlpha) * a0Inv;
    }

    inline float processSample(int ch, float x) noexcept
    {
        const float y = b0 * x + z1[ch];
        z1[ch] = b1 * x - a1 * y + z2[ch];
        z2[ch] = b2 * x - a2 * y;
        return y;
    }

private:
    float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f, a1 = 0.0f, a2 = 0.0f;
    std::array<float, 2> z1 { 0.0f, 0.0f };
    std::array<float, 2> z2 { 0.0f, 0.0f };
};

// ============================================================================
// Stereo DC Blocker (15 Hz high-pass)
// ============================================================================
class DCBlocker
{
public:
    void prepare(double sr) noexcept
    {
        r = 1.0f - (kTwoPi * 15.0f / static_cast<float>(sr));
        r = juce::jlimit(0.95f, 0.9999f, r);
        reset();
    }

    void reset() noexcept
    {
        x1.fill(0.0f);
        y1.fill(0.0f);
    }

    inline float processSample(int ch, float x) noexcept
    {
        const float y = x - x1[ch] + r * y1[ch];
        x1[ch] = x;
        y1[ch] = y;
        return y;
    }

private:
    float r = 0.995f;
    std::array<float, 2> x1 { 0.0f, 0.0f };
    std::array<float, 2> y1 { 0.0f, 0.0f };
};

// ============================================================================
// Fast Guitar Noise Gate (with hysteresis & hold)
// ============================================================================
class NoiseGateDSP
{
public:
    void prepare(double sr) noexcept
    {
        sampleRate = sr;
        attackCoeff  = std::exp(-1.0f / static_cast<float>(sr * 0.0012));
        releaseCoeff = std::exp(-1.0f / static_cast<float>(sr * 0.095));
        envCoeff     = std::exp(-1.0f / static_cast<float>(sr * 0.004));
        holdSamplesMax = static_cast<int>(sr * 0.035);
        reset();
    }

    void reset() noexcept
    {
        env = 0.0f;
        gain = 1.0f;
        holdCounter = 0;
        isOpen = false;
    }

    void process(juce::AudioBuffer<float>& buffer, float thresholdDb) noexcept
    {
        if (thresholdDb <= -79.5f)
            return;

        const float openThresh  = juce::Decibels::decibelsToGain(thresholdDb);
        const float closeThresh = juce::Decibels::decibelsToGain(thresholdDb - 4.5f);
        const int numCh = std::min(buffer.getNumChannels(), 2);
        const int numSamples = buffer.getNumSamples();

        for (int i = 0; i < numSamples; ++i)
        {
            float peak = 0.0f;
            for (int ch = 0; ch < numCh; ++ch)
                peak = std::max(peak, std::abs(buffer.getSample(ch, i)));

            env = (peak > env) ? peak : (env * envCoeff + peak * (1.0f - envCoeff));

            if (env >= openThresh)
            {
                isOpen = true;
                holdCounter = holdSamplesMax;
            }
            else if (env < closeThresh)
            {
                if (holdCounter > 0)
                    --holdCounter;
                else
                    isOpen = false;
            }

            const float target = isOpen ? 1.0f : 0.0f;
            const float coeff = (target > gain) ? attackCoeff : releaseCoeff;
            gain = target + coeff * (gain - target);

            for (int ch = 0; ch < numCh; ++ch)
                buffer.setSample(ch, i, buffer.getSample(ch, i) * gain);
        }
    }

private:
    double sampleRate = 44100.0;
    float attackCoeff = 0.9f, releaseCoeff = 0.999f, envCoeff = 0.99f;
    float env = 0.0f, gain = 1.0f;
    int holdSamplesMax = 1500, holdCounter = 0;
    bool isOpen = false;
};

// ============================================================================
// 1. FROG ENVELOPE FILTER (FruitFX Frog / Optical OTA Resonant Filter)
//    - Sidechain-filtered dual-stage optical envelope detector
//    - Nonlinear Zero-Delay Feedback SVF (2x cascaded for lush 24 dB/oct LP
//      or vocal resonant BP/HP with warm OTA saturation in feedback loop)
//    - Exponential octave sweep (UP / DOWN)
// ============================================================================
class FrogFilterDSP
{
public:
    void prepare(double sr) noexcept
    {
        sampleRate = sr;
        sidechainHP.setHighPass(sr, 120.0f, 0.707f);
        sidechainLP.setLowPass(sr, 2400.0f, 0.707f);
        attackCoeff = std::exp(-1.0f / static_cast<float>(sr * 0.0045));
        smoothCoeff = std::exp(-1.0f / static_cast<float>(sr * 0.006));
        reset();
    }

    void reset() noexcept
    {
        sidechainHP.reset();
        sidechainLP.reset();
        envFast = 0.0f;
        envSmooth = 0.0f;
        for (auto& s : s1) { s.ic1 = 0.0f; s.ic2 = 0.0f; }
        for (auto& s : s2) { s.ic1 = 0.0f; s.ic2 = 0.0f; }
    }

    void process(juce::dsp::AudioBlock<float>& block,
                 float sens, float peak, float decayNorm, float rangeNorm,
                 float mix, int mode, int dir) noexcept
    {
        const int numCh = static_cast<int>(std::min<size_t>(block.getNumChannels(), 2));
        const int numSamples = static_cast<int>(block.getNumSamples());

        // Decay time: 30 ms to 420 ms (musical optical tail)
        const float decaySec = 0.030f + decayNorm * decayNorm * 0.390f;
        const float releaseCoeff = std::exp(-1.0f / static_cast<float>(sampleRate * decaySec));

        // Base cutoff frequency: 130 Hz to 750 Hz
        const float baseFreq = 130.0f * std::pow(5.8f, rangeNorm);
        // Resonance damping k = 1/Q (0.24 = lush analog Frog quack, 1.35 = gentle)
        const float k = juce::jlimit(0.24f, 1.35f, 1.35f - peak * 1.11f);
        const float bpNorm = std::sqrt(k) * 1.35f;
        const float driveGain = 0.85f + peak * 0.40f;

        for (int i = 0; i < numSamples; ++i)
        {
            float mono = 0.0f;
            for (int ch = 0; ch < numCh; ++ch)
                mono += block.getSample(ch, i);
            mono /= static_cast<float>(numCh);

            // Band-limited sidechain detector (prevents sub-mud jitter)
            float sc = sidechainLP.processSample(0, sidechainHP.processSample(0, mono));
            const float rect = std::abs(sc) * (1.2f + sens * 14.0f);

            if (rect > envFast)
                envFast = rect + attackCoeff * (envFast - rect);
            else
                envFast = rect + releaseCoeff * (envFast - rect);

            // Optical vactrol second-stage smoothing
            envSmooth = envFast + smoothCoeff * (envSmooth - envFast);

            // Soft-limit envelope to [0, 1] with natural knee
            const float envNorm = fastTanh(envSmooth);

            // Exponential octave sweep (3.6 octaves)
            float cutoff = 400.0f;
            if (dir == 0) // UP
                cutoff = baseFreq * std::pow(2.0f, envNorm * 3.65f);
            else // DOWN
                cutoff = (baseFreq * 11.5f) * std::pow(2.0f, -envNorm * 3.55f);

            cutoff = juce::jlimit(90.0f, static_cast<float>(sampleRate * 0.22), cutoff);

            const float g = std::tan(kPi * cutoff / static_cast<float>(sampleRate));
            const float a1 = 1.0f / (1.0f + g * (g + k));
            const float a2 = g * a1;
            const float a3 = g * a2;

            for (int ch = 0; ch < numCh; ++ch)
            {
                const float dry = block.getSample(ch, i);
                // Stage 1: nonlinear ZDF SVF (warm OTA saturation in state)
                float v0 = dry * driveGain;
                auto& st1 = s1[ch];
                float v3 = v0 - st1.ic2;
                float v1 = a1 * st1.ic1 + a2 * v3;
                float v2 = st1.ic2 + a2 * st1.ic1 + a3 * v3;
                st1.ic1 = fastTanh((2.0f * v1 - st1.ic1) * 0.85f) / 0.85f;
                st1.ic2 = 2.0f * v2 - st1.ic2;

                float stage1Out = (mode == 0) ? (v2 * 0.85f) : ((mode == 1) ? (v1 * bpNorm) : ((v0 - k * v1 - v2) * 0.85f));

                // Stage 2: cascaded ZDF SVF for fat 24dB/oct Frog vowel resonance
                auto& st2 = s2[ch];
                float u3 = stage1Out - st2.ic2;
                float u1 = a1 * st2.ic1 + a2 * u3;
                float u2 = st2.ic2 + a2 * st2.ic1 + a3 * u3;
                st2.ic1 = fastTanh((2.0f * u1 - st2.ic1) * 0.85f) / 0.85f;
                st2.ic2 = 2.0f * u2 - st2.ic2;

                float wet = 0.0f;
                if (mode == 0)      wet = u2 * 1.15f;
                else if (mode == 1) wet = (stage1Out * 0.45f + u1 * bpNorm * 0.85f);
                else                wet = (stage1Out - k * u1 - u2) * 0.95f;

                wet = fastTanh(wet * 0.9f) * 1.1f;
                block.setSample(ch, i, dry * (1.0f - mix) + wet * mix);
            }
        }
    }

private:
    struct SVFState { float ic1 = 0.0f, ic2 = 0.0f; };
    double sampleRate = 176400.0;
    Biquad sidechainHP, sidechainLP;
    float attackCoeff = 0.99f, smoothCoeff = 0.99f;
    float envFast = 0.0f, envSmooth = 0.0f;
    std::array<SVFState, 2> s1, s2;
};

// ============================================================================
// 2. EHX-STYLE FUZZ (Big Muff Pi NYC / Green Russian / Gated Velcro)
//    - Authentic 4-stage cascaded dual diode-clipping topology
//    - Inter-stage feedback-cap LPF + coupling HPF (violin sustain, zero fizz)
//    - Authentic Big Muff passive tilt Tone Stack + Active Mids Recovery
// ============================================================================
class EhxFuzzDSP
{
public:
    void prepare(double sr) noexcept
    {
        sampleRate = sr;
        inHP.reset();
        preClip1LP.reset();
        interHP.reset();
        preClip2LP.reset();
        toneLP.reset();
        toneHP.reset();
        midEQ.reset();
        dc1.prepare(sr);
        dc2.prepare(sr);
        biasCoeff = std::exp(-1.0f / static_cast<float>(sr * 0.018));
        biasEnv.fill(0.0f);
    }

    void reset() noexcept
    {
        inHP.reset(); preClip1LP.reset(); interHP.reset(); preClip2LP.reset();
        toneLP.reset(); toneHP.reset(); midEQ.reset();
        dc1.reset(); dc2.reset();
        biasEnv.fill(0.0f);
    }

    void process(juce::dsp::AudioBlock<float>& block,
                 float sustain, float tone, float midsDb, float level, int voicing) noexcept
    {
        const int numCh = static_cast<int>(std::min<size_t>(block.getNumChannels(), 2));
        const int numSamples = static_cast<int>(block.getNumSamples());

        // Voicing-dependent analog circuit tuning
        // 0 = NYC (classic singing mid-scooped fuzz)
        // 1 = Russian (massive wooly low-end, thicker mids)
        // 2 = Gated Velcro (starved-bias garage/EODM sputter)
        const float inHpFreq   = (voicing == 1) ? 55.0f : ((voicing == 2) ? 115.0f : 90.0f);
        const float lp1Freq    = (voicing == 1) ? 1450.0f : ((voicing == 2) ? 2300.0f : 1750.0f);
        const float interHpFrq = (voicing == 1) ? 85.0f : 135.0f;
        const float lp2Freq    = (voicing == 1) ? 1600.0f : ((voicing == 2) ? 2600.0f : 1950.0f);

        inHP.setHighPass(sampleRate, inHpFreq, 0.707f);
        preClip1LP.setLowPass(sampleRate, lp1Freq, 0.707f);
        interHP.setHighPass(sampleRate, interHpFrq, 0.707f);
        preClip2LP.setLowPass(sampleRate, lp2Freq, 0.707f);

        // Classic Big Muff passive LP/HP tilt stack frequencies
        const float stackLpFreq = (voicing == 1) ? 540.0f : 470.0f;
        const float stackHpFreq = (voicing == 1) ? 1200.0f : 1480.0f;
        toneLP.setLowPass(sampleRate, stackLpFreq, 0.65f);
        toneHP.setHighPass(sampleRate, stackHpFreq, 0.65f);

        // Active Mids recovery around 780 Hz
        midEQ.setPeak(sampleRate, 780.0f, 0.95f, midsDb);

        // Gain staging across 2 cascaded clipping stages
        const float stage1Gain = 2.8f + sustain * sustain * 28.0f;
        const float stage2Gain = 2.5f + sustain * 11.5f;
        const float outGain = level * 1.45f;

        for (int ch = 0; ch < numCh; ++ch)
        {
            auto* data = block.getChannelPointer(ch);
            float bEnv = biasEnv[ch];

            for (int i = 0; i < numSamples; ++i)
            {
                // Stage 0: Input boost + HPF
                float x = inHP.processSample(ch, data[i]) * 2.2f;

                // Track dynamic envelope for transistor bias sag
                const float absX = std::abs(x);
                bEnv = absX + biasCoeff * (bEnv - absX);

                // Stage 1: Feedback-cap pre-LPF + asymmetric silicon diode clipping
                float s1 = preClip1LP.processSample(ch, x) * stage1Gain;
                const float dynBias1 = (voicing == 2) ? (0.42f - bEnv * 0.25f) : (0.06f + bEnv * 0.08f);
                // Soft/hard hybrid silicon diode curve
                float c1 = fastTanh(s1 + dynBias1);
                c1 = (c1 * 0.72f) + (std::atan(s1 * 1.35f) * 0.18f);
                c1 = dc1.processSample(ch, c1);

                // Inter-stage coupling HPF
                float s2 = interHP.processSample(ch, c1);
                s2 = preClip2LP.processSample(ch, s2) * stage2Gain;

                // Stage 2: Second cascading clipper (the heart of Big Muff sustain)
                float c2 = 0.0f;
                if (voicing == 2)
                {
                    // Starved-bias velcro gate sputter
                    const float gateBias = 0.35f;
                    const float shifted = s2 + gateBias;
                    c2 = fastTanh(shifted) - fastTanh(gateBias);
                    // Subtle dead-zone sputter on dying tails
                    const float mag = std::abs(s2);
                    if (mag < 0.14f)
                        c2 *= (mag / 0.14f) * (mag / 0.14f);
                }
                else
                {
                    // Lush symmetric/slightly asymmetric silicon clipping
                    c2 = fastTanh(s2 - 0.04f) * 0.85f + fastTanh(s2 * 0.45f) * 0.15f;
                }
                c2 = dc2.processSample(ch, c2);

                // Authentic Big Muff Tilt Tone Stack (crossfade LP and HP)
                const float lpSig = toneLP.processSample(ch, c2);
                const float hpSig = toneHP.processSample(ch, c2);
                // Equal-power-ish passive blend (retains iconic mid dip at center)
                float stacked = lpSig * (1.0f - tone) * 1.35f + hpSig * tone * 1.45f;

                // Mids recovery EQ
                stacked = midEQ.processSample(ch, stacked);

                data[i] = stacked * outGain;
            }
            biasEnv[ch] = bEnv;
        }
    }

private:
    double sampleRate = 176400.0;
    Biquad inHP, preClip1LP, interHP, preClip2LP, toneLP, toneHP, midEQ;
    DCBlocker dc1, dc2;
    float biasCoeff = 0.99f;
    std::array<float, 2> biasEnv { 0.0f, 0.0f };
};

// ============================================================================
// 3. DYNAMIC OVERDRIVE (TS808 / Klon Hybrid — Preserves Pick Transients!)
//    - Tight switch (620 Hz vs 160 Hz bass tightening)
//    - Parallel clean-transient blend + asymmetric diode clipping core
//    - Vocal mid-hump @ 820 Hz + analog Tone LPF
// ============================================================================
class OverdriveDSP
{
public:
    void prepare(double sr) noexcept
    {
        sampleRate = sr;
        preHP.reset();
        midBump.reset();
        toneLP.reset();
        cleanLP.reset();
        dc.prepare(sr);
    }

    void reset() noexcept
    {
        preHP.reset(); midBump.reset(); toneLP.reset(); cleanLP.reset(); dc.reset();
    }

    void process(juce::dsp::AudioBlock<float>& block,
                 float drive, float tone, float blend, float level, bool tight) noexcept
    {
        const int numCh = static_cast<int>(std::min<size_t>(block.getNumChannels(), 2));
        const int numSamples = static_cast<int>(block.getNumSamples());

        preHP.setHighPass(sampleRate, tight ? 580.0f : 150.0f, 0.65f);
        midBump.setPeak(sampleRate, 820.0f, 1.05f, 2.0f + drive * 4.5f);
        const float toneFreq = 1200.0f * std::pow(5.8f, tone);
        toneLP.setLowPass(sampleRate, toneFreq, 0.707f);
        cleanLP.setLowPass(sampleRate, 4200.0f, 0.707f);

        const float preGain = 1.6f + drive * drive * 20.0f;
        const float outGain = level * 1.5f;

        for (int ch = 0; ch < numCh; ++ch)
        {
            auto* data = block.getChannelPointer(ch);
            for (int i = 0; i < numSamples; ++i)
            {
                const float dry = data[i];
                const float cleanPath = cleanLP.processSample(ch, dry);

                // Driven path: tight HPF -> mid push -> asymmetric soft diode clipping
                float d = preHP.processSample(ch, dry);
                d = midBump.processSample(ch, d) * preGain;

                // Asymmetric diode saturation (positive slightly harder -> rich 2nd harmonics)
                float clipped = 0.0f;
                if (d >= 0.0f)
                    clipped = fastTanh(d * 1.15f) / 1.15f;
                else
                    clipped = d / std::sqrt(1.0f + d * d * 0.75f);

                clipped = dc.processSample(ch, clipped);

                // Parallel Klon/TS transient blend
                float mixed = cleanPath * (1.0f - blend) * 1.15f + clipped * blend;
                mixed = toneLP.processSample(ch, mixed);

                data[i] = mixed * outGain;
            }
        }
    }

private:
    double sampleRate = 176400.0;
    Biquad preHP, midBump, toneLP, cleanLP;
    DCBlocker dc;
};

// ============================================================================
// 4. AMPEG VT-40 / V-4 TUBE AMPLIFIER (EODM / Josh Homme Signature Amp!)
//    - 3 cascading 12AX7 preamp triode stages with dynamic cathode bias shift
//    - Authentic Ampeg active Baxandall + 3-way Mid-Shift (300Hz / 1kHz / 3kHz)
//    - 7027A/6L6 push-pull power amp with dynamic B+ voltage SAG & transformer
// ============================================================================
class VT40AmpDSP
{
public:
    void prepare(double sr) noexcept
    {
        sampleRate = sr;
        inHP.setHighPass(sr, 68.0f, 0.707f);
        stage1LP.setLowPass(sr, 7800.0f, 0.707f);
        stage2HP.setHighPass(sr, 125.0f, 0.707f);
        stage2LP.setLowPass(sr, 6800.0f, 0.707f);
        stage3HP.setHighPass(sr, 95.0f, 0.707f);
        xfmrLow.setPeak(sr, 105.0f, 1.1f, 2.2f);
        postLP.setLowPass(sr, 11500.0f, 0.707f);

        dc1.prepare(sr);
        dc2.prepare(sr);
        dc3.prepare(sr);
        dcPwr.prepare(sr);

        cathodeCoeff = std::exp(-1.0f / static_cast<float>(sr * 0.015));
        sagAttackCoeff  = std::exp(-1.0f / static_cast<float>(sr * 0.012)); // lets 12ms pick transient bite through!
        sagReleaseCoeff = std::exp(-1.0f / static_cast<float>(sr * 0.140)); // musical power-supply recovery
        reset();
    }

    void reset() noexcept
    {
        inHP.reset(); brightShelf.reset(); stage1LP.reset(); stage2HP.reset(); stage2LP.reset();
        stage3HP.reset(); eqBass.reset(); eqMid.reset(); eqTreble.reset();
        presenceShelf.reset(); xfmrLow.reset(); postLP.reset();
        dc1.reset(); dc2.reset(); dc3.reset(); dcPwr.reset();
        cathodeEnv.fill(0.0f);
        sagEnv = 0.0f;
    }

    void process(juce::dsp::AudioBlock<float>& block,
                 float gain, float bass, float mid, float treble,
                 float sagAmount, float master, int midFreqIdx, bool brightOn) noexcept
    {
        const int numCh = static_cast<int>(std::min<size_t>(block.getNumChannels(), 2));
        const int numSamples = static_cast<int>(block.getNumSamples());

        // Bright cap effect: strongest at lower/mid gain, tapers naturally as gain rises
        const float brightDb = brightOn ? (4.8f * (1.0f - gain * 0.55f)) : 0.0f;
        brightShelf.setHighShelf(sampleRate, 3200.0f, 0.75f, brightDb);

        // Authentic Ampeg Active Baxandall + 3-Way Mid-Shift Tone Stack
        const float bassDb   = (bass - 0.5f) * 20.0f;   // -10 to +10 dB
        const float midDb    = (mid - 0.5f) * 24.0f;    // -12 to +12 dB
        const float trebleDb = (treble - 0.5f) * 20.0f; // -10 to +10 dB
        const float midFreq  = (midFreqIdx == 0) ? 300.0f : ((midFreqIdx == 1) ? 1000.0f : 3000.0f);

        eqBass.setLowShelf(sampleRate, 115.0f, 0.75f, bassDb);
        eqMid.setPeak(sampleRate, midFreq, 1.15f, midDb);
        eqTreble.setHighShelf(sampleRate, 3100.0f, 0.75f, trebleDb);

        // Negative feedback presence shimmer (linked subtly to Master push)
        presenceShelf.setHighShelf(sampleRate, 4200.0f, 0.8f, 1.5f + master * 2.5f);

        // Preamp gain staging
        const float preDrive1 = 1.4f + gain * 6.5f;
        const float preDrive2 = 1.1f + gain * gain * 9.5f;
        const float pwrDrive  = 0.7f + master * master * 5.2f;
        const float outComp   = 0.62f / (1.0f + master * 0.45f);

        for (int i = 0; i < numSamples; ++i)
        {
            // Power supply sag tracks stereo sum (shared B+ rail!)
            float pwrEnergy = 0.0f;

            for (int ch = 0; ch < numCh; ++ch)
            {
                float x = block.getSample(ch, i);

                // --- PREAMP V1A (12AX7 + Bright cap) ---
                x = inHP.processSample(ch, x);
                x = brightShelf.processSample(ch, x);
                float v1 = triodeStage(x * preDrive1, 0.14f);
                v1 = dc1.processSample(ch, v1);
                v1 = stage1LP.processSample(ch, v1);

                // --- PREAMP V1B (12AX7 with dynamic cathode bias shift) ---
                float v2In = stage2HP.processSample(ch, v1) * preDrive2;
                const float absV2 = std::abs(v2In);
                cathodeEnv[ch] = absV2 + cathodeCoeff * (cathodeEnv[ch] - absV2);
                const float dynBias = 0.18f + juce::jmin(0.45f, cathodeEnv[ch] * 0.12f);
                float v2 = triodeStage(v2In, dynBias);
                v2 = dc2.processSample(ch, v2);
                v2 = stage2LP.processSample(ch, v2);

                // --- PREAMP V2 (Cathode follower / warm compression) ---
                float v3In = stage3HP.processSample(ch, v2) * 1.45f;
                float v3 = fastTanh(v3In - 0.08f) * 0.92f;
                v3 = dc3.processSample(ch, v3);

                // --- AMPEG ACTIVE TONE STACK (post-preamp, authentic VT-40!) ---
                float eq = eqBass.processSample(ch, v3);
                eq = eqMid.processSample(ch, eq);
                eq = eqTreble.processSample(ch, eq);

                // --- POWER AMP (7027A / 6L6 Push-Pull + Dynamic B+ Voltage Sag) ---
                float pIn = eq * pwrDrive;
                pwrEnergy = std::max(pwrEnergy, std::abs(pIn));

                // B+ rail voltage drops dynamically under heavy load -> creamy sag!
                const float railHeadroom = juce::jlimit(0.45f, 1.0f, 1.0f - sagEnv * sagAmount * 0.52f);
                const float pNorm = pIn / railHeadroom;

                // Push-pull power tube saturation (primarily symmetric odd harmonics + slight transformer warmth)
                float pOut = fastTanh(pNorm) * railHeadroom;
                // Output transformer core warmth on low end
                pOut = xfmrLow.processSample(ch, pOut);
                pOut = presenceShelf.processSample(ch, pOut);
                pOut = postLP.processSample(ch, pOut);
                pOut = dcPwr.processSample(ch, pOut);

                block.setSample(ch, i, pOut * outComp);
            }

            // Update shared B+ power supply sag envelope
            const float targetSag = fastTanh(pwrEnergy * 0.65f);
            const float sc = (targetSag > sagEnv) ? sagAttackCoeff : sagReleaseCoeff;
            sagEnv = targetSag + sc * (sagEnv - targetSag);
        }
    }

private:
    // C1-smooth asymmetric 12AX7 triode waveshaper (grid conduction + smooth cutoff)
    static inline float triodeStage(float x, float bias) noexcept
    {
        const float shifted = x + bias;
        const float biasOff = (1.0f - std::exp(-bias * 1.35f)) * 0.95f;
        if (shifted >= 0.0f)
            return (1.0f - std::exp(-shifted * 1.35f)) * 0.95f - biasOff;
        else
            return (fastTanh(shifted * 0.90f) * 1.425f) - biasOff;
    }

    double sampleRate = 176400.0;
    Biquad inHP, brightShelf, stage1LP, stage2HP, stage2LP, stage3HP;
    Biquad eqBass, eqMid, eqTreble, presenceShelf, xfmrLow, postLP;
    DCBlocker dc1, dc2, dc3, dcPwr;
    float cathodeCoeff = 0.99f, sagAttackCoeff = 0.99f, sagReleaseCoeff = 0.999f;
    std::array<float, 2> cathodeEnv { 0.0f, 0.0f };
    float sagEnv = 0.0f;
};

// ============================================================================
// 5. STUDIO CABINET IR LOADER (with 2 Built-In Vintage Cab IRs + .wav Loader!)
//    - Built-in IR 0: Ampeg 2x12/4x10 Vintage (woody EODM / Desert Rock cab)
//    - Built-in IR 1: Marshall 4x12 Greenback (classic crunchy rock cab)
//    - Custom .wav IR loader + Low Cut / High Cut filters
// ============================================================================
class CabinetDSP
{
public:
    void prepare(double sr, int maxBlockSize, int numChannels)
    {
        sampleRate = sr;
        juce::dsp::ProcessSpec spec;
        spec.sampleRate = sr;
        spec.maximumBlockSize = static_cast<juce::uint32>(maxBlockSize);
        spec.numChannels = static_cast<juce::uint32>(std::max(1, numChannels));
        convolution.prepare(spec);
        lowCut.reset();
        highCut.reset();

        if (!customIRLoaded)
            loadBuiltInIR(currentBuiltInIdx);
    }

    void loadBuiltInIR(int idx)
    {
        currentBuiltInIdx = idx;
        customIRLoaded = false;

        constexpr int irLen = 1024;
        juce::AudioBuffer<float> irBuf(1, irLen);
        irBuf.clear();
        irBuf.setSample(0, 0, 1.0f);

        // Subtle early room/cabinet reflections for 3D speaker realism
        auto addTap = [&](float ms, float gain)
        {
            const int sampleIdx = static_cast<int>(sampleRate * ms * 0.001);
            if (sampleIdx > 0 && sampleIdx < irLen)
                irBuf.addSample(0, sampleIdx, gain);
        };

        Biquad hp, thump, boxDip, coneMid, fizzNotch, lp1, lp2;

        if (idx == 0)
        {
            // Vintage Ampeg 2x12 / 4x10 (EODM / Josh Homme woody midrange)
            hp.setHighPass(sampleRate, 88.0f, 1.15f);
            thump.setPeak(sampleRate, 118.0f, 1.6f, 3.2f);
            boxDip.setPeak(sampleRate, 420.0f, 1.5f, -3.5f);
            coneMid.setPeak(sampleRate, 1850.0f, 1.1f, 4.8f);
            fizzNotch.setPeak(sampleRate, 3900.0f, 3.2f, -6.5f);
            lp1.setLowPass(sampleRate, 5100.0f, 0.85f);
            lp2.setLowPass(sampleRate, 5700.0f, 0.707f);
            addTap(0.65f, -0.18f);
            addTap(1.45f,  0.12f);
            addTap(2.70f, -0.07f);
            loadedName = "Built-in: Ampeg Vintage 2x12";
        }
        else
        {
            // Classic 4x12 Greenback (Punchy rock & stoner wall)
            hp.setHighPass(sampleRate, 78.0f, 1.25f);
            thump.setPeak(sampleRate, 98.0f, 1.5f, 4.2f);
            boxDip.setPeak(sampleRate, 360.0f, 1.4f, -4.5f);
            coneMid.setPeak(sampleRate, 2650.0f, 1.25f, 5.2f);
            fizzNotch.setPeak(sampleRate, 4300.0f, 3.0f, -5.5f);
            lp1.setLowPass(sampleRate, 5500.0f, 0.90f);
            lp2.setLowPass(sampleRate, 6200.0f, 0.707f);
            addTap(0.80f, -0.16f);
            addTap(1.85f,  0.11f);
            addTap(3.20f, -0.06f);
            loadedName = "Built-in: 4x12 Greenback";
        }

        auto* d = irBuf.getWritePointer(0);
        for (int i = 0; i < irLen; ++i)
        {
            float s = d[i];
            s = hp.processSample(0, s);
            s = thump.processSample(0, s);
            s = boxDip.processSample(0, s);
            s = coneMid.processSample(0, s);
            s = fizzNotch.processSample(0, s);
            s = lp1.processSample(0, s);
            s = lp2.processSample(0, s);
            // Smooth fade-out tail to avoid truncation clicks
            if (i > irLen - 128)
                s *= static_cast<float>(irLen - i) / 128.0f;
            d[i] = s;
        }

        convolution.loadImpulseResponse(std::move(irBuf),
                                        sampleRate,
                                        juce::dsp::Convolution::Stereo::no,
                                        juce::dsp::Convolution::Trim::no,
                                        juce::dsp::Convolution::Normalise::yes);
    }

    void loadCustomWav(const juce::File& file)
    {
        if (file.existsAsFile())
        {
            convolution.loadImpulseResponse(file,
                                            juce::dsp::Convolution::Stereo::yes,
                                            juce::dsp::Convolution::Trim::yes,
                                            0,
                                            juce::dsp::Convolution::Normalise::yes);
            customIRLoaded = true;
            loadedName = file.getFileName();
        }
    }

    void process(juce::AudioBuffer<float>& buffer, float lowCutHz, float highCutHz, float cabLevel) noexcept
    {
        juce::dsp::AudioBlock<float> block(buffer);
        juce::dsp::ProcessContextReplacing<float> ctx(block);
        convolution.process(ctx);

        lowCut.setHighPass(sampleRate, lowCutHz, 0.707f);
        highCut.setLowPass(sampleRate, highCutHz, 0.707f);

        const int numCh = std::min(buffer.getNumChannels(), 2);
        const int numSamples = buffer.getNumSamples();
        const float gain = cabLevel * 1.45f;

        for (int ch = 0; ch < numCh; ++ch)
        {
            auto* data = buffer.getWritePointer(ch);
            for (int i = 0; i < numSamples; ++i)
            {
                float s = lowCut.processSample(ch, data[i]);
                s = highCut.processSample(ch, s);
                data[i] = s * gain;
            }
        }
    }

    juce::String getLoadedName() const { return loadedName; }
    bool isCustomLoaded() const { return customIRLoaded; }

private:
    double sampleRate = 44100.0;
    juce::dsp::Convolution convolution;
    Biquad lowCut, highCut;
    int currentBuiltInIdx = 0;
    bool customIRLoaded = false;
    juce::String loadedName { "Built-in: Ampeg Vintage 2x12" };
};

} // namespace thunderdsp
