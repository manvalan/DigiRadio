// uses-cert: stamp-file GOLD 45F4-123A-8479-1681
/// @file
/// The antenna tuning capacitor of a tune command (AN649 ANTCAP).
#pragma once

#include <cstdint>

#include "radio/radio_error.hpp"
#include "radio/tuner_constants.hpp"

namespace radio {

/// An ANTCAP value: automatic, or a forced step of 250 fF.
// uses-cert: stamp GOLD E4A4-ABF9-E79B-7F56
class AntennaCapacitor {
public:
    /// The chip chooses the capacitor, as after no request.
    // uses-cert: stamp GOLD 2852-38DA-5077-4AE5
    [[nodiscard]] static constexpr AntennaCapacitor automatic() noexcept
    {
        return AntennaCapacitor{kAntCapAutomatic};
    }

    /// Accepts 0 (automatic) to 128; BadArgument otherwise.
    // uses-cert: stamp GOLD 7777-2E83-84A2-8FB0
    [[nodiscard]] static constexpr RadioResult<AntennaCapacitor> make(
        std::uint16_t step) noexcept
    {
        if (step > kAntCapMax) {
            return std::unexpected(RadioError::BadArgument);
        }
        return AntennaCapacitor{step};
    }

    /// The ANTCAP argument of the chip.
    // uses-cert: stamp GOLD 438C-6806-9228-ED41
    [[nodiscard]] constexpr std::uint16_t chipValue() const noexcept
    {
        return step_;
    }

private:
    // uses-cert: stamp GOLD E1DF-520D-4123-BED9
    constexpr explicit AntennaCapacitor(std::uint16_t step) noexcept
        : step_(step)
    {
    }

    std::uint16_t step_;
};

}  // namespace radio
