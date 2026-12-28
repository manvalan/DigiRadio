// uses-cert: stamp-file GOLD 9C73-418C-BD7D-F24B
/// @file
/// The programmed bands a test puts behind the chip.
#pragma once

#include <cstdint>
#include <span>

#include "fake_band.hpp"
#include "fake_band_faults.hpp"
#include "fake_band_rds.hpp"
#include "fake_curve_air.hpp"
#include "fake_dab_band.hpp"
#include "fake_property_register.hpp"

namespace radio_test {

/// Commands go to every band set; the first that answers a query wins.
// uses-cert: stamp GOLD D538-FBC9-30C8-E4B0
struct FakeAir {
    /// The FM band, null without one.
    FakeBand* fm = nullptr;
    /// The DAB band, null without one.
    FakeDabBand* dab = nullptr;
    /// The RDS of the FM band, null without one.
    FakeBandRds* rds = nullptr;
    /// The properties the chip holds, null when not kept.
    FakePropertyRegister* properties = nullptr;
    /// Commands of the FM band refused once, null without them.
    FakeBandFaults* faults = nullptr;
    /// The antenna of the curve, null without one.
    FakeCurveAir* curve = nullptr;

    /// Takes the command the chip was written.
    // uses-cert: stamp GOLD 3F9E-350C-7160-54F9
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
        if (faults != nullptr && fm != nullptr) {
            faults->note(out, fm->tuned());
        }
        if (curve != nullptr) {
            curve->note(out);
        }
    }

    /// Writes the reply of a query of a band; whether one did.
    // uses-cert: stamp GOLD 8C6B-9F0B-3B46-AF79
    bool answer(std::uint8_t last, std::span<std::uint8_t> in) const
    {
        if (refuses(in) || hearsCurve(last, in) || hearsDab(last, in) ||
            hearsRds(last, in)) {
            return true;
        }
        if (fm == nullptr || last != kBandRsqOp) {
            return false;
        }
        fm->answer(in);
        return true;
    }

private:
    /// Writes the refusal of a faulty command; whether there is one.
    // uses-cert: stamp GOLD C5DA-A2DD-72B6-7823
    bool refuses(std::span<std::uint8_t> in) const
    {
        if (faults == nullptr || !faults->isRefusing(in)) {
            return false;
        }
        faults->refuse(in);
        return true;
    }

    /// Writes a reply of TEST_GET_RSSI; whether it is one.
    // uses-cert: stamp GOLD 6DCB-3B59-1131-7B53
    bool hearsCurve(std::uint8_t last, std::span<std::uint8_t> in) const
    {
        return curve != nullptr && curve->answer(last, in);
    }

    /// Writes a reply of the DAB band; whether it has one.
    // uses-cert: stamp GOLD 8C10-C6B3-3808-0AF5
    bool hearsDab(std::uint8_t last, std::span<std::uint8_t> in) const
    {
        return dab != nullptr && dab->answer(last, in);
    }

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
