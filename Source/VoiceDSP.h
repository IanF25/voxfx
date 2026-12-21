#pragma once

// Bloques DSP de VoxFX. Solo C++ estandar: se pueden probar sin JUCE.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace voxdsp
{
constexpr float pi = 3.14159265358979f;

//==============================================================================
// Pitch shifter de dos cabezales (latencia cero, sin control de formantes)
class PitchShifter
{
public:
    void prepare (double sampleRate)
    {
        window = (float) std::clamp (sampleRate * 0.045, 256.0, 4000.0);
        reset();
    }

    void reset()
    {
        std::fill (std::begin (buf), std::end (buf), 0.0f);
        writePos = 0;
        delay = 0.0f;
    }

    float process (float x, float ratio)
    {
        buf[writePos] = x;

        delay += 1.0f - ratio;
        if (delay < 0.0f)         delay += window;
        else if (delay >= window) delay -= window;

        float delay2 = delay + window * 0.5f;
        if (delay2 >= window) delay2 -= window;

        float g = std::sin (pi * delay / window);
        g *= g;

        const float y = read (delay) * g + read (delay2) * (1.0f - g);
        writePos = (writePos + 1) & mask;
        return y;
    }

private:
    float read (float d) const
    {
        float pos = (float) writePos - d - 1.0f;
        while (pos < 0.0f) pos += (float) size;
        const int i0 = ((int) pos) & mask;
        const int i1 = (i0 + 1) & mask;
        const float frac = pos - std::floor (pos);
        return buf[i0] + frac * (buf[i1] - buf[i0]);
    }

    static constexpr int size = 8192, mask = size - 1;
    float buf[size] {};
    int writePos = 0;
    float delay = 0.0f, window = 2048.0f;
};

//==============================================================================
// TD-PSOLA: cambia el tono preservando (o moviendo aparte) los formantes.
// Necesita el periodo de la voz (lo da el detector de tono).
class PsolaShifter
{
public:
    static constexpr float minFreq = 75.0f;
    static constexpr float maxFormantShift = 1.5f;     // formantes hasta ~ +/-7 semitonos

    void prepare (double sampleRate)
    {
        sr = sampleRate;
        maxPeriod = (int) std::ceil (sampleRate / minFreq);
        maxHalf   = (int) std::ceil (maxPeriod * maxFormantShift);
        lead      = maxPeriod + maxPeriod / 2 + 1;   // margen para tomar la marca de analisis mas cercana
        latency   = lead + maxHalf + 2;

        int needed = (latency + maxHalf + maxPeriod) * 2;
        size = 1;
        while (size < needed) size <<= 1;
        mask = size - 1;

        in.assign ((size_t) size, 0.0f);
        acc.assign ((size_t) size, 0.0f);
        n = 0;
        nextSynth = 0.0;
        aMark = 0.0;
        period = sampleRate / 140.0;
    }

    int getLatency() const noexcept { return latency; }

    void setPeriod (double samples)
    {
        period = std::clamp (samples, sr / 1000.0, (double) maxPeriod);
    }

    struct Out { float wet, dry; };

    // ratio: factor de tono. formant: factor de formantes (1 = preservar voz natural)
    Out process (float x, float ratio, float formant)
    {
        in[(size_t) (n & mask)] = x;

        formant = std::clamp (formant, 1.0f / maxFormantShift, maxFormantShift);
        ratio   = std::clamp (ratio, 0.25f, 4.0f);

        while (nextSynth <= (double) (n - lead))
        {
            const double T = period;
            while (aMark + T <= nextSynth + 0.5 * T)   // marca mas cercana (hasta T/2 adelante)
                aMark += T;
            if (nextSynth - aMark > 4.0 * T)      // resincronizar si quedo muy atras
                aMark = nextSynth;

            // Con tono casi sin cambios (autotune suave) alineamos la fase con la senal
            // seca, para que mezclarlas no produzca filtro peine.
            const double pull = 0.12 * std::max (0.0, 1.0 - std::abs ((double) ratio - 1.0) / 0.05)
                                     * std::max (0.0, 1.0 - std::abs ((double) formant - 1.0) / 0.05);
            if (pull > 0.0)
                aMark += pull * (nextSynth - aMark);

            const double spacing = T / ratio;
            addGrain (nextSynth, aMark, T, formant, spacing);
            nextSynth += spacing;
        }

        const size_t outIdx = (size_t) ((n - latency) & mask);
        Out o { acc[outIdx], in[outIdx] };
        acc[outIdx] = 0.0f;
        ++n;
        return o;
    }

private:
    void addGrain (double s, double a, double T, float formant, double spacing)
    {
        const double half = std::min (T / formant, (double) maxHalf);
        const double gain = std::min (spacing / half, 2.0);

        const int64_t j0 = (int64_t) std::ceil (s - half);
        const int64_t j1 = (int64_t) std::floor (s + half);

        for (int64_t j = j0; j <= j1; ++j)
        {
            const double k = (double) j - s;
            const float w = 0.5f * (1.0f + std::cos (pi * (float) (k / half)));
            const double src = a + k * formant;
            const int64_t i0 = (int64_t) std::floor (src);
            const float frac = (float) (src - (double) i0);
            const float v0 = in[(size_t) (i0 & mask)];
            const float v1 = in[(size_t) ((i0 + 1) & mask)];
            acc[(size_t) (j & mask)] += (float) gain * w * (v0 + frac * (v1 - v0));
        }
    }

    double sr = 44100.0, period = 300.0, nextSynth = 0.0, aMark = 0.0;
    int maxPeriod = 600, maxHalf = 900, lead = 900, latency = 1800;
    int64_t n = 0, size = 4096, mask = 4095;
    std::vector<float> in, acc;
};

//==============================================================================
// Delay simple con feedback e interpolacion lineal
class SimpleDelay
{
public:
    void prepare (double sampleRate, double maxSeconds = 2.1)
    {
        buf.assign ((size_t) (sampleRate * maxSeconds) + 2, 0.0f);
        writePos = 0;
    }

    float process (float x, float delaySamples, float feedback)
    {
        const int len = (int) buf.size();
        float pos = (float) writePos - delaySamples;
        while (pos < 0.0f) pos += (float) len;
        const int i0 = (int) pos % len;
        const int i1 = (i0 + 1) % len;
        const float frac = pos - std::floor (pos);
        const float y = buf[(size_t) i0] + frac * (buf[(size_t) i1] - buf[(size_t) i0]);

        buf[(size_t) writePos] = x + y * feedback;
        if (++writePos >= len) writePos = 0;
        return y;
    }

private:
    std::vector<float> buf;
    int writePos = 0;
};

//==============================================================================
// Linea de retardo entera (para alinear la senal seca con la latencia)
class IntDelay
{
public:
    void prepare (int maxSamples)
    {
        buf.assign ((size_t) std::max (1, maxSamples + 1), 0.0f);
        writePos = 0;
    }

    float process (float x, int delaySamples)
    {
        const int len = (int) buf.size();
        buf[(size_t) writePos] = x;
        int r = writePos - std::clamp (delaySamples, 0, len - 1);
        if (r < 0) r += len;
        if (++writePos >= len) writePos = 0;
        return buf[(size_t) r];
    }

private:
    std::vector<float> buf;
    int writePos = 0;
};

//==============================================================================
// De-esser: atenua las "s" fuertes (banda alta) de forma dinamica
class DeEsser
{
public:
    void prepare (double sampleRate)
    {
        sr = sampleRate;
        const double f0 = std::min (5500.0, sampleRate * 0.4);
        const double w0 = 2.0 * 3.14159265358979 * f0 / sampleRate;
        const double cw = std::cos (w0), alpha = std::sin (w0) / (2.0 * 0.707);
        const double a0 = 1.0 + alpha;
        b0 = (float) (((1.0 + cw) * 0.5) / a0);
        b1 = (float) (-(1.0 + cw) / a0);
        b2 = b0;
        a1 = (float) (-2.0 * cw / a0);
        a2 = (float) ((1.0 - alpha) / a0);
        attack  = std::exp (-1.0f / (0.0008f * (float) sampleRate));
        release = std::exp (-1.0f / (0.060f  * (float) sampleRate));
        splitCoef = 1.0f - std::exp (-2.0f * pi * 4000.0f / (float) sampleRate);
        z1 = z2 = env = lp1 = lp2 = 0.0f;
    }

    // amount 0..1
    float process (float x, float amount)
    {
        // Deteccion: pasa-altos de 2do orden
        const float sc = b0 * x + z1;
        z1 = b1 * x - a1 * sc + z2;
        z2 = b2 * x - a2 * sc;

        // Division complementaria (graves + agudos = senal original exacta)
        lp1 += splitCoef * (x - lp1);
        lp2 += splitCoef * (lp1 - lp2);
        const float hp = x - lp2;

        const float level = std::abs (sc);
        env = level > env ? attack * env + (1.0f - attack) * level
                          : release * env + (1.0f - release) * level;

        if (amount <= 0.0f)
            return x;

        const float threshold = std::pow (10.0f, (-18.0f - amount * 22.0f) / 20.0f);
        float g = 1.0f;
        if (env > threshold)
            g = std::pow (threshold / env, 0.5f + amount * 0.5f);
        return x - hp * (1.0f - g);
    }

private:
    double sr = 44100.0;
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    float env = 0, attack = 0.9f, release = 0.999f, splitCoef = 0.4f, lp1 = 0, lp2 = 0;
};

} // namespace voxdsp
