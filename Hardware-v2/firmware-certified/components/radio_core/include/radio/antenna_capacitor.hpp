// uses-cert: stamp-file GOLD DCB3-8D6A-4D4E-AB62
/// @file
/// The antenna tuning capacitor of a tune command (AN649 ANTCAP).
#pragma once

#include <cstdint>

#include "radio/radio_error.hpp"
#include "radio/tuner_constants.hpp"

namespace radio {

/// An ANTCAP value: automatic, or a forced step of 250 fF.
// uses-cert: stamp GOLD C5E1-AD44-8378-EFFC
class AntennaCapacitor {
public:
    /// The chip chooses the capacitor, as after no request.
    // uses-cert: stamp GOLD FCC9-A7E3-5E1E-312B
    [[nodiscard]] static constexpr AntennaCapacitor automatic() noexcept
    {
        return AntennaCapacitor{kAntCapAutomatic};
    }

    /// Accepts 0 (automatic) to 128; BadArgument otherwise.
    // uses-cert: stamp GOLD BA58-17BD-A65B-5491
    [[nodiscard]] static constexpr RadioResult<AntennaCapacitor> make(
        std::uint16_t step) noexcept
    {
        if (step > kAntCapMax) {
            return std::unexpected(RadioError::BadArgument);
        }
        return AntennaCapacitor{step};
    }

    /// The ANTCAP argument of the chip.
    // uses-cert: stamp GOLD 5107-1755-58FC-08D5
    [[nodiscard]] constexpr std::uint16_t chipValue() const noexcept
    {
        return step_;
    }

private:
    // uses-cert: stamp GOLD 0222-DAEB-2475-9A7D
    constexpr explicit AntennaCapacitor(std::uint16_t step) noexcept
        : step_(step)
    {
    }

    std::uint16_t step_;
};

}  // namespace radio
