// SPDX-License-Identifier: AGPL-3.0-or-later
// Local offline harness, explicitly compiled with -ITests/Shim. Windows CI
// exercises the same render suite with the actual JUCE parameter store.
#include "WarmFilterRenderTest.h"
#include <fstream>
int main (int argc, char** argv)
{
    juce::AudioProcessorValueTreeState state;
    const auto set = [&] (const char* id, float value) {state.set (id, value);};
    if (argc == 2)
    {
        const auto audio = warmRenderTest::render (state, set, {0,0,0}, true, true, true);
        std::ofstream out (argv[1], std::ios::binary);
        for (const auto& c : audio)
            out.write (reinterpret_cast<const char*>(c.data()), c.size()*sizeof(float));
        return out ? 0 : 1;
    }
    return warmRenderTest::run (state, set) ? 0 : 1;
}
