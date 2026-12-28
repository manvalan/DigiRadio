// uses-cert: stamp-file GOLD 21A2-DB0F-4D2A-842A
/// @file
/// A crystal job whose station moves with the CTUN of the boot, and what
/// the chip saw: the CTUN of every POWER_UP and the mute at every FM tune.
#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <utility>
#include <vector>

#include "crystal_job_rig.hpp"
#include "fake_property_register.hpp"
#include "radio/property_constants.hpp"

namespace radio_test {

/// The FREQOFF steps of the first station with a CTUN.
using TrimCurve = std::function<std::int8_t(std::uint8_t)>;

/// A crystal job rig that watches the boots and the tunes.
// uses-cert: stamp GOLD FD71-95B5-B03C-84C9
struct CrystalSearchRig : CrystalJobRig {
    /// The first station follows the curve.
    // uses-cert: stamp GOLD 3B0D-9283-3C92-F7E9
    explicit CrystalSearchRig(TrimCurve curve) : curve_(std::move(curve))
    {
        chip.replies().air().properties = &properties;
        chip.duringTransfer([this] { look(); });
    }

    /// The properties the chip holds since its last POWER_UP.
    FakePropertyRegister properties;
    /// The CTUN of every POWER_UP, in order.
    std::vector<std::uint8_t> trims;
    /// Whether the output was muted at every FM tune, in order.
    std::vector<bool> mutedTunes;

private:
    /// Notes what the chip was written since the last look.
    // uses-cert: stamp GOLD A148-1AA2-92F4-D3DF
    void look()
    {
        for (; seen_ < bench.journal.size(); ++seen_) {
            const Event& each = bench.journal[seen_];
            if (each.step == Step::Command) {
                noteCommand(each.value);
            }
        }
    }

    /// Notes a POWER_UP or an FM tune.
    // uses-cert: stamp GOLD 6865-B2D0-64F3-D30B
    void noteCommand(std::uint32_t opcode)
    {
        if (opcode == kSeenPowerUp) {
            const std::uint8_t trim =
                bench.chip.powerUpSent().at(kPowerUpTrimAt);
            trims.push_back(trim);
            properties.forget();
            chip.replies().hearStation(kFirstStationUnits, curve_(trim));
        }
        if (opcode == kSeenFmTune) {
            const auto mute = properties.valueOf(
                std::to_underlying(radio::PropertyId::AudioMute));
            mutedTunes.push_back(
                mute == std::to_underlying(radio::AudioMute::Muted));
        }
    }

    TrimCurve curve_;
    std::size_t seen_ = 0;
};

}  // namespace radio_test
