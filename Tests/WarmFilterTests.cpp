// SPDX-License-Identifier: AGPL-3.0-or-later
#include "../Source/WarmFilter.h"
#include <iostream>
#include <cstdlib>

static void check (bool ok, const char* message)
{
    if (!ok) { std::cerr << message << '\n'; std::exit (1); }
}

int main()
{
    using namespace ljuno::warmFilter;
    // Exact stereo parity with the uncached original Biscot core, at several
    // rates, all masks, rapid modulation and asymmetric stereo input.
    for (double rate : { 22050., 44100., 48000., 96000., 192000. })
        for (unsigned mask = 1; mask <= 7; ++mask)
        {
            Stereo stereo;
            check (stereo.select (mask), "enable");
            biscot::SidFilterCore a, b;
            for (int i = 0; i < 8192; ++i)
            {
                const double cutoff = (i / 11) % 2048;
                const double res = (i / 79) % 16;
                float l = 0.9f * std::sin (i * .23), r = (i < 2048 ? l : .7f * std::cos (i * .103));
                const auto expectedL = static_cast<float> (a.processWarm8580 (l, cutoff, res, rate,
                    mask & 1, mask & 2, mask & 4, 1., 1., 1., 0.));
                const auto expectedR = static_cast<float> (b.processWarm8580 (r, cutoff, res, rate,
                    mask & 1, mask & 2, mask & 4, 1., 1., 1., 0.));
                stereo.process (l, r, mask, cutoff, res, rate);
                check (std::isfinite (l) && std::isfinite (r), "finite");
                check (std::abs (l - expectedL) < 1.e-7f && std::abs (r - expectedR) < 1.e-7f,
                       "Biscot parity");
            }
            const auto before = stereo.left;
            check (! stereo.select (mask == 7 ? 1 : 7) && stereo.left.sameState (before),
                   "tap selection preserves integrators");
            check (stereo.select (0), "disable");
            check (stereo.left.lp == 0. && stereo.right.bp == 0., "reset on engine transition");
            float l = .123f, r = -.456f;
            stereo.process (l, r, 0, 1000., 15., rate);
            check (l == .123f && r == -.456f, "zero mask true bypass");
        }
    check (modulationOctaves (1, 2., 4.) == 2.
           && modulationOctaves (4, 2., 4.) == 4.
           && modulationOctaves (2, 2., 4.) == 3.
           && modulationOctaves (7, 2., 4.) == 3., "single-cutoff modulation");
    check (modulatedCutoff (100., 1.) == 200.
           && modulatedCutoff (100., -1.) == 50.
           && modulatedCutoff (2047., 8.) == 2047.
           && modulatedCutoff (0., -8.) > 0., "cutoff clamp");
    std::cout << "35 rate/mode combinations: Biscot Warm parity, stereo, modulation and reset passed\n";
}
