#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

// 믹서 채널에 쓰는 가벼운 DSP: 3밴드 톤(EQ), 새추레이터, 병렬 컴프레서, 마스터 리미터.
// 전부 오디오 스레드에서 메모리 할당 없이 동작한다.
namespace mixdsp
{
constexpr double pi = 3.14159265358979323846;

inline float dbToGain (float db) noexcept   { return std::pow (10.0f, db * 0.05f); }
inline float gainToDb (float gain) noexcept { return 20.0f * std::log10 (std::max (gain, 1.0e-9f)); }

//==============================================================================
struct Biquad
{
    void reset() noexcept
    {
        z1[0] = z1[1] = z2[0] = z2[1] = 0.0f;
    }

    void setCoefficients (double B0, double B1, double B2, double A0, double A1, double A2) noexcept
    {
        const double inv = 1.0 / A0;
        b0 = (float) (B0 * inv);
        b1 = (float) (B1 * inv);
        b2 = (float) (B2 * inv);
        a1 = (float) (A1 * inv);
        a2 = (float) (A2 * inv);
    }

    void setPeak (double sampleRate, double freq, double q, double gainDb) noexcept
    {
        const double A = std::pow (10.0, gainDb / 40.0);
        const double w = 2.0 * pi * freq / sampleRate;
        const double cs = std::cos (w);
        const double alpha = std::sin (w) / (2.0 * q);

        setCoefficients (1.0 + alpha * A, -2.0 * cs, 1.0 - alpha * A,
                         1.0 + alpha / A, -2.0 * cs, 1.0 - alpha / A);
    }

    void setLowShelf (double sampleRate, double freq, double gainDb) noexcept
    {
        const double A = std::pow (10.0, gainDb / 40.0);
        const double w = 2.0 * pi * freq / sampleRate;
        const double cs = std::cos (w);
        const double k = 2.0 * std::sqrt (A) * (std::sin (w) * 0.5 * std::sqrt (2.0));

        setCoefficients (A * ((A + 1.0) - (A - 1.0) * cs + k),
                         2.0 * A * ((A - 1.0) - (A + 1.0) * cs),
                         A * ((A + 1.0) - (A - 1.0) * cs - k),
                         (A + 1.0) + (A - 1.0) * cs + k,
                         -2.0 * ((A - 1.0) + (A + 1.0) * cs),
                         (A + 1.0) + (A - 1.0) * cs - k);
    }

    void setHighShelf (double sampleRate, double freq, double gainDb) noexcept
    {
        const double A = std::pow (10.0, gainDb / 40.0);
        const double w = 2.0 * pi * freq / sampleRate;
        const double cs = std::cos (w);
        const double k = 2.0 * std::sqrt (A) * (std::sin (w) * 0.5 * std::sqrt (2.0));

        setCoefficients (A * ((A + 1.0) + (A - 1.0) * cs + k),
                         -2.0 * A * ((A - 1.0) + (A + 1.0) * cs),
                         A * ((A + 1.0) + (A - 1.0) * cs - k),
                         (A + 1.0) - (A - 1.0) * cs + k,
                         2.0 * ((A - 1.0) - (A + 1.0) * cs),
                         (A + 1.0) - (A - 1.0) * cs - k);
    }

    inline float tick (int channel, float x) noexcept
    {
        const float y = b0 * x + z1[channel];
        z1[channel] = b1 * x - a1 * y + z2[channel];
        z2[channel] = b2 * x - a2 * y;
        return y;
    }

    float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f, a1 = 0.0f, a2 = 0.0f;
    float z1[2] {}, z2[2] {};
};

//==============================================================================
// 저음(120Hz 셸프) / 중음(1kHz 벨) / 고음(6kHz 셸프). 세 값이 모두 0dB면 아무 처리도 하지 않는다.
struct ToneEq
{
    static constexpr double lowFreq = 120.0, midFreq = 1000.0, midQ = 0.75, highFreq = 6000.0;

    void prepare (double newSampleRate) noexcept
    {
        sampleRate = newSampleRate;
        low = {};
        mid = {};
        high = {};
        curLow = curMid = curHigh = 0.0f;
        active = false;
    }

    // 블록마다 한 번 호출. 값이 급하게 바뀌어도 지직거리지 않게 조금씩 따라간다.
    void setGains (float lowDb, float midDb, float highDb) noexcept
    {
        const auto approach = [] (float current, float target) noexcept
        {
            const float diff = target - current;
            return std::abs (diff) < 0.02f ? target : current + diff * 0.4f;
        };

        if (const float v = approach (curLow, lowDb); v != curLow)
        {
            curLow = v;
            low.setLowShelf (sampleRate, lowFreq, v);
        }

        if (const float v = approach (curMid, midDb); v != curMid)
        {
            curMid = v;
            mid.setPeak (sampleRate, midFreq, midQ, v);
        }

        if (const float v = approach (curHigh, highDb); v != curHigh)
        {
            curHigh = v;
            high.setHighShelf (sampleRate, highFreq, v);
        }

        const bool nowActive = curLow != 0.0f || curMid != 0.0f || curHigh != 0.0f;

        if (active && ! nowActive)
        {
            low.reset();
            mid.reset();
            high.reset();
        }

        active = nowActive;
    }

    void process (float* left, float* right, int numSamples) noexcept
    {
        if (! active)
            return;

        for (int i = 0; i < numSamples; ++i)
        {
            left[i]  = high.tick (0, mid.tick (0, low.tick (0, left[i])));
            right[i] = high.tick (1, mid.tick (1, low.tick (1, right[i])));
        }
    }

    double sampleRate = 48000.0;
    Biquad low, mid, high;
    float curLow = 0.0f, curMid = 0.0f, curHigh = 0.0f;
    bool active = false;
};

//==============================================================================
// 노브 하나(0~1)의 새추레이터: 따뜻한 soft-clip(tanh)으로 꼭대기를 눌러 배음을 더한다.
// 몸통이 조금 커지고(+3dB쯤) 꼭대기는 낮아져, 아날로그 장비를 거친 듯 도톰하게 들린다.
struct Saturator
{
    void prepare (double sampleRate) noexcept
    {
        current = 0.0f;
        lp[0] = lp[1] = 0.0f;
        // tanh 배음의 쏘는 고음(지글거림·깡통 느낌)을 줄이는 한 극 저역통과(약 8kHz)
        lpCoef = (float) std::exp (-2.0 * pi * 8000.0 / std::max (16000.0, sampleRate));
    }

    void setAmount (float amount01) noexcept
    {
        target = std::clamp (amount01, 0.0f, 1.0f);
    }

    void process (float* left, float* right, int numSamples) noexcept
    {
        // 블록마다 조금씩 따라가 지직거리지 않게 한다
        const float diff = target - current;
        current = std::abs (diff) < 0.004f ? target : current + diff * 0.3f;

        if (current < 0.004f)
            return;

        // 병렬: 원본 35%는 그대로 두고, 눌러서 도톰해진 쪽(고음 정리)을 65% 섞는다.
        // 작은 소리는 전체적으로 조금 커지고, 큰 소리의 꼭대기는 낮아진다.
        const float g = 1.0f + current * 5.0f;
        const float trim = 1.0f / (1.0f + 0.55f * (g - 1.0f));
        const float wet = 0.65f * trim, dry = 0.35f;
        const float a = lpCoef;

        // 3차 소프트클립: tanh보다 배음이 적어(3배음 하나) 디지털 지글거림(에일리어싱)이 거의 없다
        const auto soft = [] (float s) noexcept
        {
            s = std::clamp (s, -1.5f, 1.5f);
            return s - s * s * s * (4.0f / 27.0f);
        };

        for (int i = 0; i < numSamples; ++i)
        {
            const float sl = soft (left[i] * g);
            const float sr = soft (right[i] * g);
            lp[0] += (sl - lp[0]) * (1.0f - a);
            lp[1] += (sr - lp[1]) * (1.0f - a);
            left[i]  = left[i] * dry + lp[0] * wet;
            right[i] = right[i] * dry + lp[1] * wet;
        }
    }

    float target = 0.0f, current = 0.0f;
    float lp[2] {}, lpCoef = 0.0f;
};

//==============================================================================
// 노브 하나(0~1)의 병렬 컴프레서. 올릴수록 스레숄드가 내려가고 비율이 커지며(2:1→6:1),
// 줄어든 만큼 자동으로 되키운 압축본(65%)을 원본(35%)과 섞는다 — 트랜지언트는 살고 몸통이 두꺼워진다.
struct Compressor
{
    static constexpr float kneeDb = 6.0f;

    void prepare (double sampleRate) noexcept
    {
        attack  = 1.0f - std::exp (-1.0f / (0.005f * (float) sampleRate));
        release = 1.0f - std::exp (-1.0f / (0.120f * (float) sampleRate));
        reductionDb = 0.0f;
        levelEnvDb = -90.0f;
    }

    void setAmount (float amount01) noexcept
    {
        amount = std::clamp (amount01, 0.0f, 1.0f);
        thresholdDb = -40.0f * amount;
        slope = 1.0f - 1.0f / (2.0f + 4.0f * amount);
        makeup = dbToGain (std::min (10.0f, -thresholdDb * slope * 0.6f));
    }

    void process (float* left, float* right, int numSamples) noexcept
    {
        if (amount <= 0.001f)
        {
            reductionDb = 0.0f;
            return;
        }

        for (int i = 0; i < numSamples; ++i)
        {
            const float peak = std::max (std::abs (left[i]), std::abs (right[i]));
            const float levelDb = gainToDb (peak);
            const float over = levelDb - thresholdDb;

            float target = 0.0f;

            if (over >= kneeDb * 0.5f)
                target = over * slope;
            else if (over > -kneeDb * 0.5f)
                target = slope * (over + kneeDb * 0.5f) * (over + kneeDb * 0.5f) / (2.0f * kneeDb);

            reductionDb += (target - reductionDb) * (target > reductionDb ? attack : release);
            levelEnvDb += (levelDb - levelEnvDb) * (levelDb > levelEnvDb ? attack : release);

            // 아주 조용한 구간(연주 사이의 잡음 바닥)은 되키우지 않는다: 스레숄드 12dB 아래부터 서서히 멈춘다
            float lift = makeup;

            if (const float below = (thresholdDb - 12.0f) - levelEnvDb; below > 0.0f)
                lift = 1.0f + (makeup - 1.0f) * std::max (0.0f, 1.0f - below / 12.0f);

            const float factor = 0.35f + 0.65f * lift * dbToGain (-reductionDb);
            left[i] *= factor;
            right[i] *= factor;
        }
    }

    float amount = 0.0f, thresholdDb = 0.0f, slope = 0.5f, makeup = 1.0f;
    float attack = 0.0f, release = 0.0f, reductionDb = 0.0f, levelEnvDb = -90.0f;
};

//==============================================================================
// 판(plate) 리버브: Dattorro(1997) 구조. 입력 확산 올패스 4개 → 좌우로 도는 탱크(올패스·딜레이·감쇠).
// freeverb(빗 필터 묶음)보다 꼬리가 훨씬 매끈하고 금속성 울림이 없다. 한 노브: 올릴수록 길고 많이 섞인다.
struct PlateReverb
{
    void prepare (double sampleRate)
    {
        const double scale = sampleRate / 29761.0;   // 원 논문의 기준 샘플레이트

        const auto make = [scale] (std::vector<float>& v, int baseLength)
        {
            v.assign ((size_t) std::max (4, (int) std::lround (baseLength * scale)), 0.0f);
        };

        make (inAp1, 142); make (inAp2, 107); make (inAp3, 379); make (inAp4, 277);
        make (apL, 672);   make (apR, 908);
        make (d1L, 4453);  make (d1R, 4217);
        make (ap2L, 1800); make (ap2R, 2656);
        make (d2L, 3720);  make (d2R, 3163);

        static constexpr int baseTapsL[7] = { 266, 2974, 1913, 1996, 1990, 187, 1066 };
        static constexpr int baseTapsR[7] = { 353, 3627, 1228, 2673, 2111, 335, 121 };

        for (int i = 0; i < 7; ++i)
        {
            tapsL[i] = std::max (1, (int) std::lround (baseTapsL[i] * scale));
            tapsR[i] = std::max (1, (int) std::lround (baseTapsR[i] * scale));
        }

        clear();
    }

    void clear() noexcept
    {
        for (auto* v : { &inAp1, &inAp2, &inAp3, &inAp4, &apL, &apR, &d1L, &d1R, &ap2L, &ap2R, &d2L, &d2R })
            std::fill (v->begin(), v->end(), 0.0f);

        posInAp1 = posInAp2 = posInAp3 = posInAp4 = 0;
        posApL = posApR = posD1L = posD1R = posAp2L = posAp2R = posD2L = posD2R = 0;
        bwLp = dampL = dampR = fbL = fbR = 0.0f;
    }

    void setAmount (float amount01) noexcept
    {
        const float a = std::clamp (amount01, 0.0f, 1.0f);
        decay = 0.50f + 0.33f * a;
        wet = 0.3f * a;
    }

    void process (float* left, float* right, int numSamples) noexcept
    {
        if (inAp1.empty())
            return;

        // 올패스: 들어간 소리를 고루 흩뜨린다
        const auto allpass = [] (std::vector<float>& buf, int& pos, float in, float g) noexcept
        {
            // 격자형 올패스: w[n] = x + g·w[n−D], y = w[n−D] − g·w[n]
            const float b = buf[(size_t) pos];
            const float v = in + g * b;
            buf[(size_t) pos] = v;

            if (++pos >= (int) buf.size())
                pos = 0;

            return b - g * v;
        };

        const auto delayStep = [] (std::vector<float>& buf, int& pos, float in) noexcept
        {
            const float out = buf[(size_t) pos];
            buf[(size_t) pos] = in;

            if (++pos >= (int) buf.size())
                pos = 0;

            return out;
        };

        // 몇 샘플 전에 쓴 값을 읽는다(pos = 다음에 쓸 자리)
        const auto tap = [] (const std::vector<float>& buf, int pos, int back) noexcept
        {
            int i = pos - back;

            if (i < 0)
                i += (int) buf.size();

            return buf[(size_t) i];
        };

        for (int n = 0; n < numSamples; ++n)
        {
            // 입력: 모노 합 → 밝기 제한 → 확산
            const float in = (left[n] + right[n]) * 0.5f;
            bwLp += (in - bwLp) * 0.75f;

            float x = allpass (inAp1, posInAp1, bwLp, 0.75f);
            x = allpass (inAp2, posInAp2, x, 0.75f);
            x = allpass (inAp3, posInAp3, x, 0.625f);
            x = allpass (inAp4, posInAp4, x, 0.625f);

            // 탱크: 왼쪽 가지(오른쪽 끝에서 돌아온 소리를 섞는다) → 오른쪽 가지
            float tl = allpass (apL, posApL, x + fbR * decay, 0.7f);
            tl = delayStep (d1L, posD1L, tl);
            dampL += (tl - dampL) * 0.65f;                       // 꼬리로 갈수록 고음이 먼저 사라진다
            tl = allpass (ap2L, posAp2L, dampL * decay, 0.5f);
            fbL = delayStep (d2L, posD2L, tl);

            float tr = allpass (apR, posApR, x + fbL * decay, 0.7f);
            tr = delayStep (d1R, posD1R, tr);
            dampR += (tr - dampR) * 0.65f;
            tr = allpass (ap2R, posAp2R, dampR * decay, 0.5f);
            fbR = delayStep (d2R, posD2R, tr);

            // 출력 탭(논문의 자리 그대로): 좌우가 서로 다른 자리를 읽어 자연스러운 스테레오가 된다
            const float yl = 0.6f * (tap (d1R, posD1R, tapsL[0]) + tap (d1R, posD1R, tapsL[1])
                                     - tap (ap2R, posAp2R, tapsL[2]) + tap (d2R, posD2R, tapsL[3])
                                     - tap (d1L, posD1L, tapsL[4]) - tap (ap2L, posAp2L, tapsL[5])
                                     - tap (d2L, posD2L, tapsL[6]));

            const float yr = 0.6f * (tap (d1L, posD1L, tapsR[0]) + tap (d1L, posD1L, tapsR[1])
                                     - tap (ap2L, posAp2L, tapsR[2]) + tap (d2L, posD2L, tapsR[3])
                                     - tap (d1R, posD1R, tapsR[4]) - tap (ap2R, posAp2R, tapsR[5])
                                     - tap (d2R, posD2R, tapsR[6]));

            left[n]  += yl * wet;
            right[n] += yr * wet;
        }
    }

    std::vector<float> inAp1, inAp2, inAp3, inAp4, apL, apR, d1L, d1R, ap2L, ap2R, d2L, d2R;
    int posInAp1 = 0, posInAp2 = 0, posInAp3 = 0, posInAp4 = 0;
    int posApL = 0, posApR = 0, posD1L = 0, posD1R = 0, posAp2L = 0, posAp2R = 0, posD2L = 0, posD2R = 0;
    int tapsL[7] {}, tapsR[7] {};
    float bwLp = 0.0f, dampL = 0.0f, dampR = 0.0f, fbL = 0.0f, fbR = 0.0f;
    float decay = 0.6f, wet = 0.0f;
};

//==============================================================================
// 출력이 찢어지지 않게 막는 안전장치. 천장(-0.3dB)을 넘는 순간 바로 줄이고 천천히 되돌린다.
struct Limiter
{
    static constexpr float ceiling = 0.966f;

    void prepare (double sampleRate) noexcept
    {
        release = 1.0f - std::exp (-1.0f / (0.080f * (float) sampleRate));
        gain = 1.0f;
    }

    void process (float* left, float* right, int numSamples) noexcept
    {
        for (int i = 0; i < numSamples; ++i)
        {
            const float peak = std::max (std::abs (left[i]), std::abs (right[i]));
            const float target = peak > ceiling ? ceiling / peak : 1.0f;

            if (target < gain)
                gain = target;
            else
                gain += (target - gain) * release;

            left[i] *= gain;
            right[i] *= gain;
        }
    }

    float release = 0.0f, gain = 1.0f;
};

} // namespace mixdsp
