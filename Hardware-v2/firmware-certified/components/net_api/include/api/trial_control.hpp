// uses-cert: stamp-file GOLD 3371-12A9-C5E7-DF47
/// @file
/// Port of the trial image of the Si4684: single properties, TEST_GET_RSSI
/// and the return to the factory values. Never composed in a release.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <variant>

#include "api/port_failure.hpp"
#include "api/trial_constants.hpp"
#include "api/tuner_views.hpp"

namespace api {

/// Why the trial refused a write before the chip saw it.
enum class TrialRefusal : std::uint8_t {
    /// The address is one the firmware owns: read only.
    Protected,
    /// The band keeps as many writes as it can.
    Full,
};

/// A refusal of the trial, or a failure of the radio.
using TrialFault = std::variant<TrialRefusal, PortFailure>;

/// One property: its address and its 16 bits.
// uses-cert: stamp GOLD D716-0EE1-AE84-42CC
struct TrialProperty {
    /// The address.
    std::uint16_t address;
    /// The value.
    std::uint16_t value;
};

/// A write the chip took, and the band it is kept for.
// uses-cert: stamp GOLD 9254-0F2A-A8F6-18B7
struct TrialWrite {
    /// The property written.
    TrialProperty property;
    /// The band that runs it again after its plan.
    TunerBand band;
};

/// The writes the trial keeps for one band, as last answered.
// uses-cert: stamp GOLD A30F-17CD-45F4-D1A9
struct TrialBandWrites {
    /// The writes, oldest first.
    std::array<TrialProperty, kTrialWritesShown> items{};
    /// How many of items count.
    std::size_t count = 0;
};

/// What the trial keeps now.
// uses-cert: stamp GOLD BBD7-10BF-1A33-2D00
struct TrialState {
    /// The writes of FM.
    TrialBandWrites fm;
    /// The writes of DAB.
    TrialBandWrites dab;
    /// Whether the last boot fell back to the factory power-up values.
    bool fallback = false;
};

/// The trial operations over the radio task.
// uses-cert: stamp GOLD 0114-37C8-E7BA-CD3A
class ITrialControl {
public:
    /// Lets the concrete port release its resources.
    virtual ~ITrialControl() = default;

    /// Reads one property of the running application.
    [[nodiscard]] virtual std::expected<TrialProperty, TrialFault> read(
        std::uint16_t address) = 0;

    /// Writes one property and keeps it for the running band.
    [[nodiscard]] virtual std::expected<TrialWrite, TrialFault> write(
        TrialProperty property) = 0;

    /// TEST_GET_RSSI of the tuned frequency, in 1/256 dBuV.
    [[nodiscard]] virtual std::expected<std::int16_t, TrialFault>
    testRssi() = 0;

    /// Forgets every write: each band boots with the factory values again.
    [[nodiscard]] virtual std::expected<void, TrialFault> factory() = 0;

    /// What the trial keeps now.
    [[nodiscard]] virtual TrialState state() const = 0;
};

}  // namespace api
