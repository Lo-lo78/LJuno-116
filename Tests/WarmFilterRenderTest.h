// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include "../Source/SynthEngine.h"
#include "../Source/GeneratedParameters.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <initializer_list>
#include <utility>
#include <memory>
#include <vector>

namespace warmRenderTest
{
using Masks = std::array<unsigned, 3>;
using Audio = std::array<std::vector<float>, 8>;

// Render the real SynthEngine, with low-level independent stems to keep the
// existing linked master glue/limiter from affecting comparisons.
template<class Set>
Audio render (juce::AudioProcessorValueTreeState& params, Set&& set,
              Masks masks, bool formant = false, bool legacyChanged = false,
              bool modulated = false)
{
    for (const auto& descriptor : ljuno::generated::parameters)
        set (descriptor.id, descriptor.defaultValue);
    for (const auto& entry : std::initializer_list<std::pair<const char*, float>> {
        {"slider002",4}, {"slider011",.5f}, {"slider012",0}, {"slider013",0},
        {"slider014",0}, {"slider024",0}, {"slider049",.02f}, {"slider058",.02f},
        {"slider050",.02f}, {"slider085",0}, {"slider005",.002f}, {"slider008",.05f},
        {"slider015", legacyChanged ? .9f : .45f}, {"slider016", legacyChanged ? .6f : .1f},
        {"slider017", legacyChanged ? .45f : .05f}, {"slider018", legacyChanged ? .3f : .1f},
        {"slider396",legacyChanged ? .3f : 1.f}, {"slider398",legacyChanged ? .2f : 0.f},
        {"slider400",legacyChanged ? .3f : 1.f}, {"slider402",legacyChanged ? .2f : 0.f},
        {"slider404",legacyChanged ? .3f : 1.f}, {"slider406",legacyChanged ? .2f : 0.f},
        {"slider374",1}, {"slider375",2}, {"slider376",3}, {"slider377",4},
        {"slider365",0}, {"slider366",0}, {"slider367",0},
        {"slider368",0}, {"slider369",0}, {"slider370",0},
        {"slider371",0}, {"slider372",0}, {"slider373",0},
        {"slider168",float(formant)}, {"slider169",2.0f},
        {"slider019",modulated ? .30f : 0.f}, {"slider055",.5f},
        {"slider467",modulated ? .75f : 0.f}, {"slider468",modulated ? -.75f : 0.f},
        {"slider469",modulated ? .5f : 0.f}
    }) set (entry.first, entry.second);
    if (params.getRawParameterValue ("slider473") != nullptr)
    {
        constexpr const char* ids[3][5] {
            {"slider473","slider474","slider475","slider476","slider477"},
            {"slider478","slider479","slider480","slider481","slider482"},
            {"slider483","slider484","slider485","slider486","slider487"}
        };
        for (unsigned source=0; source<3; ++source)
        {
            for (unsigned tap=0; tap<3; ++tap)
                set (ids[source][tap], float ((masks[source] >> tap) & 1u));
            set (ids[source][3], 90.f + 50.f * source);
            set (ids[source][4], 5.f);
        }
    }

    auto engine = std::make_unique<ljuno::SynthEngine>();
    auto seq = std::make_unique<ljuno::SequencerState>();
    ljuno::SongArrangement song;
    engine->prepare (48000.);
    constexpr int blockSize = 128, blocks = 64;
    juce::AudioBuffer<float> buffer (2, blockSize);
    Audio result;
    for (auto& ch : result) ch.resize (blockSize * blocks);
    std::array<float*, 8> aux {};
    for (int block=0; block<blocks; ++block)
    {
        juce::MidiBuffer midi;
        if (block == 0)
            for (int note : { 48, 55, 60, 64 })
                midi.addEvent (juce::MidiMessage::noteOn (1, note, .7f), 0);
        if (block == 48)
            for (int note : { 48, 55, 60, 64 })
                midi.addEvent (juce::MidiMessage::noteOff (1, note), 0);
        for (unsigned ch=0; ch<aux.size(); ++ch)
            aux[ch] = result[ch].data() + block*blockSize;
        buffer.clear();
        engine->process (buffer, midi, params, *seq, song, 120.,
                         false, nullptr, nullptr, aux, 1);
    }
    return result;
}

inline double difference (const Audio& a, const Audio& b, unsigned source)
{
    double max = 0.;
    for (unsigned ch = source * 2; ch < source * 2 + 2; ++ch)
        for (std::size_t n=0; n<a[ch].size(); ++n)
            max = std::max (max, std::abs (double(a[ch][n]) - double(b[ch][n])));
    return max;
}

template<class Set>
bool run (juce::AudioProcessorValueTreeState& params, Set&& set)
{
    auto base = render (params, set, {0,0,0});
    for (unsigned source=0; source<3; ++source)
        for (unsigned mask=1; mask<=7; ++mask)
        {
            Masks masks {};
            masks[source] = mask;
            const auto result = render (params, set, masks);
            for (auto& channel : result)
                for (auto sample : channel)
                    if (!std::isfinite (sample)) return false;
            for (unsigned check=0; check<3; ++check)
            {
                const auto max = difference (base, result, check);
                if (check == source ? max < 1.e-6 : max > 1.e-8)
                {
                    std::cerr << "source=" << source << " mask=" << mask
                              << " checked=" << check << " diff=" << max << "\n";
                    return false;
                }
            }
        }
    const auto mixed = render (params, set, {7,0,2});
    const auto oldChanged = render (params, set, {7,0,2}, false, true);
    if (difference (mixed, oldChanged, 0) > 1.e-8
        || difference (mixed, oldChanged, 2) > 1.e-8
        || difference (mixed, oldChanged, 1) < 1.e-6)
    {
        std::cerr << "Legacy bypass or mixed routing failed\n";
        return false;
    }
    const auto formant = render (params, set, {7,0,2}, true);
    const auto modulated = render (params, set, {7,0,2}, false, false, true);
    if (difference (mixed, formant, 0) < 1.e-6
        || difference (mixed, formant, 2) < 1.e-6
        || difference (mixed, modulated, 0) < 1.e-6
        || difference (mixed, modulated, 2) < 1.e-6)
        return false;
    std::cout << "21 isolated mode/source renders; mixed routing, legacy bypass, formant and modulation passed\n";
    return true;
}
}
