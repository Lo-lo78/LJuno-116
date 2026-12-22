// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include "Biscot/SidLiveFilterCore.h"
#include <algorithm>
#include <cmath>

namespace ljuno::warmFilter
{
// The three selections are taps of one SID-style multimode filter, not
// cascaded filters. Mask zero selects the historical LJuno path.
inline constexpr unsigned lowPass = 1, bandPass = 2, highPass = 4;
inline constexpr double initialCutoff = 1200., initialResonance = 0.;

// LP and HP modulation already include the existing linked BP LFO depth.
// Preserve either single destination, or average the two for a true BP or
// simultaneous LP+HP so the linked BP movement is never applied twice.
inline double modulationOctaves (unsigned mask, double lp, double hp) noexcept
{
    const auto lpOn = (mask & lowPass) != 0;
    const auto hpOn = (mask & highPass) != 0;
    if (lpOn != hpOn) return lpOn ? lp : hp;
    return (lp + hp) * 0.5;
}
inline double modulatedCutoff (double base, double octaves) noexcept
{
    if (! std::isfinite (base) || ! std::isfinite (octaves))
        return initialCutoff;
    // The original Biscot 8580 curve has a finite minimum register of .5.
    return std::clamp (std::clamp (base, 0.5, 2047.)
                       * std::exp2 (std::clamp (octaves, -32., 32.)), 0., 2047.);
}

struct Stereo
{
    biscot::SidLiveFilterCore left, right;
    biscot::SidLiveFilterCore::CoefficientCache coefficients;
    biscot::SidExactMemo<double, 2> cutoffCache;
    bool active = false;

    double effectiveCutoff (double base, double octaves) noexcept
    {
        return cutoffCache.get ({base, octaves}, [&] { return modulatedCutoff (base, octaves); });
    }

    // Reset only when changing engines, never when changing the output taps.
    // The caller resets the old local/main filters but retains formants.
    bool select (unsigned mask) noexcept
    {
        const bool next = mask != 0;
        if (next == active) return false;
        left.reset(); right.reset();
        active = next;
        return true;
    }

    void process (float& l, float& r, unsigned mask, double cutoff,
                  double resonance, double sampleRate) noexcept
    {
        if (mask == 0) return;
        const auto run = [&] (biscot::SidLiveFilterCore& state, float x)
        {
            return static_cast<float> (state.processWarm8580 (
                x, cutoff, resonance, sampleRate,
                (mask & lowPass) != 0, (mask & bandPass) != 0,
                (mask & highPass) != 0, 1., 1., 1., 0., &coefficients));
        };
        // Same optimization used by the original LJuno stereo biquads.
        if (l == r && left.sameState (right))
        {
            l = run (left, l);
            r = l;
            right = left;
            return;
        }
        l = run (left, l);
        r = run (right, r);
    }
};
}
