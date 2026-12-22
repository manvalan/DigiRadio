// uses-cert: stamp-file GOLD 065C-E7C3-95B4-59C9
/// @file
/// The programmed bands a test puts behind the chip.
#pragma once

#include <cstdint>
#include <span>

#include "fake_band.hpp"
#include "fake_band_rds.hpp"
#include "fake_dab_band.hpp"

namespace radio_test {

/// Commands go to every band set; the first that answers a query wins.
// uses-cert: stamp GOLD 5383-6CA0-C27C-7645
struct FakeAir {
    /// The FM band, null without one.
    FakeBand* fm = nullptr;
    /// The DAB band, null without one.
    FakeDabBand* dab = nullptr;
    /// The RDS of the FM band, null without one.
    FakeBandRds* rds = nullptr;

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
    // uses-cert: stamp GOLD 0B44-80A1-45F9-3B1F
    bool answer(std::uint8_t last, std::span<std::uint8_t> in) const
    {
        if (dab != nullptr && dab->answer(last, in)) {
            return true;
        }
        if (hearsRds(last, in)) {
            return true;
        }
        if (fm == nullptr || last != kBandRsqOp) {
            return false;
        }
        fm->answer(in);
        return true;
    }

private:
    /// Writes an RDS reply of the tuned channel; whether it has one.
    // uses-cert: stamp GOLD FBCB-7D95-B62B-E728
    bool hearsRds(std::uint8_t last, std::span<std::uint8_t> in) const
    {
        if (rds == nullptr || fm == nullptr || last != kBandRdsOp ||
            !rds->isNamed(fm->tuned())) {
            return false;
        }
        rds->answer(fm->tuned(), in);
        return true;
    }
};

}  // namespace radio_test
