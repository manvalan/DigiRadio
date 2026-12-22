// uses-cert: stamp-file GOLD 8225-7314-6A73-37D4
/// @file
/// The programmed bands a test puts behind the chip.
#pragma once

#include <cstdint>
#include <span>

#include "fake_band.hpp"
#include "fake_dab_band.hpp"

namespace radio_test {

/// Commands go to every band set; the first that answers a query wins.
// uses-cert: stamp GOLD A1F2-84FB-062A-43BA
struct FakeAir {
    /// The FM band, null without one.
    FakeBand* fm = nullptr;
    /// The DAB band, null without one.
    FakeDabBand* dab = nullptr;

    /// Takes the command the chip was written.
    // uses-cert: stamp GOLD 1A17-2215-2E5D-1D68
    void note(std::span<const std::uint8_t> out) const
    {
        if (fm != nullptr) {
            fm->note(out);
        }
        if (dab != nullptr) {
            dab->note(out);
        }
    }

    /// Writes the reply of a query of a band; whether one did.
    // uses-cert: stamp GOLD 4B1E-54AF-F0DA-2D0D
    bool answer(std::uint8_t last, std::span<std::uint8_t> in) const
    {
        if (dab != nullptr && dab->answer(last, in)) {
            return true;
        }
        if (fm == nullptr || last != kBandRsqOp) {
            return false;
        }
        fm->answer(in);
        return true;
    }
};

}  // namespace radio_test
