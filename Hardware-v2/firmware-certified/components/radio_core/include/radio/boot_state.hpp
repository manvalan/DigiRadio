// uses-cert: stamp-file GOLD D9AF-414E-D8C9-B4DF
/// @file
/// Where the boot of the chip stands.
#pragma once

#include <cstdint>
#include <optional>

#include "radio/band.hpp"
#include "radio/radio_error.hpp"

namespace radio {

/// Step of the life of the chip.
enum class BootPhase : std::uint8_t {
    /// Never booted.
    Off,
    /// A boot is running.
    Booting,
    /// The application image of a band runs.
    Booted,
    /// The last boot failed: the chip is held in reset.
    Failed,
};

/// Value of the boot state machine.
// uses-cert: stamp GOLD 2A3F-38B3-2573-4408
class BootState {
public:
    /// Off.
    BootState() = default;

    /// A boot in progress.
    [[nodiscard]] static BootState booting() noexcept;

    /// The application of this band runs.
    [[nodiscard]] static BootState booted(Band band) noexcept;

    /// The boot failed for this reason.
    [[nodiscard]] static BootState failed(RadioError error) noexcept;

    /// Step of the life of the chip.
    [[nodiscard]] BootPhase phase() const noexcept;

    /// True when the application of this band runs.
    [[nodiscard]] bool isBooted(Band band) const noexcept;

    /// Reason of the failure, only in the Failed phase.
    [[nodiscard]] std::optional<RadioError> error() const noexcept;

private:
    BootState(BootPhase phase, Band band, RadioError error) noexcept;

    BootPhase phase_ = BootPhase::Off;
    Band band_ = Band::Fm;
    RadioError error_ = RadioError::NotBooted;
};

}  // namespace radio
