// uses-cert: stamp-file GOLD 9936-3DAF-898A-D229
/// @file
/// The programmed bands a test puts behind the chip.
#pragma once

#include <cstdint>
#include <span>

#include "fake_band.hpp"
#include "fake_band_rds.hpp"
#include "fake_dab_band.hpp"
#include "fake_property_register.hpp"

namespace radio_test {

/// Commands go to every band set; the first that answers a query wins.
// uses-cert: stamp GOLD 21C4-1565-A9D0-7B13
struct FakeAir {
    /// The FM band, null without one.
    FakeBand* fm = nullptr;
    /// The DAB band, null without one.
    FakeDabBand* dab = nullptr;
    /// The RDS of the FM band, null without one.
    FakeBandRds* rds = nullptr;
    /// The properties the chip holds, null when not kept.
    FakePropertyRegister* properties = nullptr;

    /// Takes the command the chip was written.
    // uses-cert: stamp GOLD 7CEC-4C78-97D7-8DFC
    void note(std::span<const std::uint8_t> out) const
    {
        if (fm != nullptr) {
            fm->note(out);
        }
        if (dab != nullptr) {
            dab->note(out);
        }
        if (properties != nullptr) {
            properties->note(out);
        }
    }

    /// Writes the reply of a query of a band; whether one did.
    // uses-cert: stamp GOLD D279-459D-B97C-2AFB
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
    // uses-cert: stamp GOLD FF9F-ECFA-14A5-F391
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
