#pragma once

#include <algorithm>
#include <cmath>
#include <iterator>

// Detector de tono YIN sobre la senal decimada x2. Analiza cada 'hop' muestras.
class PitchDetector
{
public:
    void prepare (double sampleRate)
    {
        decRate = sampleRate / 2.0;
        minLag = std::max (2, (int) (decRate / 1000.0));            // 1000 Hz
        maxLag = std::min (maxLagCap, (int) (decRate / 70.0));      // 70 Hz
        std::fill (std::begin (ring), std::end (ring), 0.0f);
        writePos = 0; decPhase = 0; decAcc = 0.0f; hopCount = 0;
        frequency = 0.0f;
    }

    // Devuelve true cuando hay una nueva estimacion disponible en getFrequency()
    bool push (float x)
    {
        decAcc += x;
        if (++decPhase < 2)
            return false;

        ring[writePos] = decAcc * 0.5f;
        writePos = (writePos + 1) & ringMask;
        decAcc = 0.0f;
        decPhase = 0;

        if (++hopCount < hop)
            return false;

        hopCount = 0;
        analyse();
        return true;
    }

    float getFrequency() const noexcept { return frequency; }   // 0 = sin voz

private:
    void analyse()
    {
        const int total = window + maxLag;
        int start = writePos - total;
        while (start < 0) start += ringSize;
        for (int i = 0; i < total; ++i)
            frame[i] = ring[(start + i) & ringMask];

        float energy = 0.0f;
        for (int i = 0; i < window; ++i)
            energy += frame[i] * frame[i];

        if (energy / (float) window < 1.0e-5f)   // ~ -50 dBFS: silencio
        {
            frequency = 0.0f;
            return;
        }

        diff[0] = 1.0f;
        float running = 0.0f;
        int bestTau = -1;

        for (int tau = 1; tau <= maxLag; ++tau)
        {
            float d = 0.0f;
            for (int j = 0; j < window; ++j)
            {
                const float delta = frame[j] - frame[j + tau];
                d += delta * delta;
            }
            running += d;
            diff[tau] = running > 0.0f ? d * (float) tau / running : 1.0f;
        }

        for (int tau = minLag; tau < maxLag; ++tau)
        {
            if (diff[tau] < threshold)
            {
                while (tau + 1 < maxLag && diff[tau + 1] < diff[tau])
                    ++tau;
                bestTau = tau;
                break;
            }
        }

        if (bestTau < 0)
        {
            frequency = 0.0f;
            return;
        }

        float betterTau = (float) bestTau;
        if (bestTau > 1 && bestTau < maxLag)
        {
            const float s0 = diff[bestTau - 1], s1 = diff[bestTau], s2 = diff[bestTau + 1];
            const float denom = 2.0f * (2.0f * s1 - s2 - s0);
            if (std::abs (denom) > 1.0e-9f)
                betterTau += (s2 - s0) / denom;
        }

        frequency = (float) (decRate / betterTau);
    }

    static constexpr int window = 512, maxLagCap = 700, hop = 256;
    static constexpr int ringSize = 2048, ringMask = ringSize - 1;
    static constexpr float threshold = 0.15f;

    float ring[ringSize] {};
    float frame[window + maxLagCap + 1] {};
    float diff[maxLagCap + 2] {};
    int writePos = 0, decPhase = 0, hopCount = 0, minLag = 22, maxLag = 315;
    float decAcc = 0.0f, frequency = 0.0f;
    double decRate = 22050.0;
};
