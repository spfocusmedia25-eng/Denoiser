#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <utility>

// Spectral noise reduction for one channel. No JUCE dependency.
class Denoiser
{
public:
    static constexpr int N = 2048, H = N / 4, Bins = N / 2 + 1;

    Denoiser()
    {
        for (int i = 0; i < N; ++i)
            window[i] = 0.5f - 0.5f * std::cos (2.0f * pi * i / N);
        noise.fill (0.0f);
        reset();
    }

    void reset()   // clears audio buffers, keeps the learned noise profile
    {
        in.fill (0.0f); out.fill (0.0f); gain.fill (1.0f);
        pos = count = 0;
    }

    void setLearning (bool on)
    {
        if (on && ! learning) { noise.fill (0.0f); frames = 0; }
        learning = on;
    }

    float process (float x, float reductionDb, float sensitivity, float smoothing, bool listenNoise)
    {
        in[pos] = x;
        const float y = out[pos];
        out[pos] = 0.0f;
        pos = (pos + 1) % N;
        if (++count == H) { count = 0; frame (reductionDb, sensitivity, smoothing, listenNoise); }
        return y;
    }

private:
    static constexpr float pi = 3.14159265358979f;

    void frame (float reductionDb, float sensitivity, float smoothing, bool listenNoise)
    {
        for (int i = 0; i < N; ++i) buf[i] = in[(pos + i) % N] * window[i];
        fft (false);

        const float floorGain = std::pow (10.0f, -reductionDb / 20.0f);
        if (learning) ++frames;

        for (int k = 0; k < Bins; ++k)
        {
            const float power = std::norm (buf[k]);
            float target = 1.0f;

            if (learning)
                noise[k] += (power - noise[k]) / (float) frames;
            else if (frames > 0)
                target = std::max (floorGain, 1.0f - sensitivity * noise[k] / (power + 1.0e-12f));

            // Open quickly, close slowly: reduces warbling "musical noise".
            gain[k] = target > gain[k] ? target : smoothing * gain[k] + (1.0f - smoothing) * target;
        }

        for (int k = 0; k < Bins; ++k)
        {
            float g = 0.25f * gain[std::max (k - 1, 0)] + 0.5f * gain[k]
                    + 0.25f * gain[std::min (k + 1, Bins - 1)];
            if (listenNoise) g = 1.0f - g;
            buf[k] *= g;
            if (k > 0 && k < N / 2) buf[N - k] *= g;
        }

        fft (true);
        for (int i = 0; i < N; ++i)
            out[(pos + i) % N] += buf[i].real() * window[i] * (2.0f / 3.0f);
    }

    void fft (bool inverse)
    {
        for (int i = 1, j = 0; i < N; ++i)
        {
            int bit = N >> 1;
            for (; j & bit; bit >>= 1) j ^= bit;
            j ^= bit;
            if (i < j) std::swap (buf[i], buf[j]);
        }
        for (int len = 2; len <= N; len <<= 1)
        {
            const float a = (inverse ? 2.0f : -2.0f) * pi / len;
            const std::complex<float> step (std::cos (a), std::sin (a));
            for (int i = 0; i < N; i += len)
            {
                std::complex<float> w (1.0f, 0.0f);
                for (int k = 0; k < len / 2; ++k, w *= step)
                {
                    const auto u = buf[i + k], v = buf[i + k + len / 2] * w;
                    buf[i + k] = u + v;
                    buf[i + k + len / 2] = u - v;
                }
            }
        }
        if (inverse) for (auto& c : buf) c /= (float) N;
    }

    std::array<float, N> window {}, in {}, out {};
    std::array<float, Bins> noise {}, gain {};
    std::array<std::complex<float>, N> buf {};
    int pos = 0, count = 0, frames = 0;
    bool learning = false;
};
