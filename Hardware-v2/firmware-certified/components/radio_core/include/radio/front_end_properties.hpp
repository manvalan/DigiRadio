// uses-cert: stamp-file GOLD EE81-9223-4702-22B6
/// @file
/// Properties of the varactor front end.
#pragma once

#include <utility>

#include "radio/property.hpp"

namespace radio {

/// Slope and intercept of the varactor network of one band.
// uses-cert: stamp GOLD 0625-491B-A3B0-42E3
class FrontEndCalibration {
public:
    /// Codes of the FM row of AN851.
    // uses-cert: stamp GOLD 352F-D6EF-0EFE-A647
    [[nodiscard]] static constexpr FrontEndCalibration fm() noexcept
    {
        return {kFmFrontEndSlope, kFmFrontEndIntercept};
    }

    /// Codes of the DAB row of AN851.
    // uses-cert: stamp GOLD FBCE-C507-23A2-845E
    [[nodiscard]] static constexpr FrontEndCalibration dab() noexcept
    {
        return {kDabFrontEndSlope, kDabFrontEndIntercept};
    }

    /// The codes of a line as the chip takes them.
    // uses-cert: stamp GOLD 9F1B-437D-B695-C39B
    [[nodiscard]] static constexpr FrontEndCalibration of(
        std::uint16_t slope, std::uint16_t intercept) noexcept
    {
        return {slope, intercept};
    }

    /// Slope code.
    // uses-cert: stamp GOLD 73A9-F881-4D29-E57D
    [[nodiscard]] constexpr std::uint16_t slope() const noexcept
    {
        return slope_;
    }

    /// Intercept code.
    // uses-cert: stamp GOLD DDD2-5421-FB8E-4149
    [[nodiscard]] constexpr std::uint16_t intercept() const noexcept
    {
        return intercept_;
    }

private:
    // uses-cert: stamp GOLD 9329-047E-4859-FBCE
    constexpr FrontEndCalibration(std::uint16_t slope,
                                  std::uint16_t intercept) noexcept
        : slope_(slope), intercept_(intercept)
    {
    }

    std::uint16_t slope_;
    std::uint16_t intercept_;
};

/// Makes the properties 0x1710 to 0x1712.
// uses-cert: stamp GOLD 8AEF-E341-1C94-7D16
class FrontEndProperties {
public:
    /// Slope of the network.
    // uses-cert: stamp GOLD AA4F-B3DA-DCC1-8139
    [[nodiscard]] static constexpr Property slope(
        FrontEndCalibration calibration) noexcept
    {
        return {PropertyId::FrontEndSlope,
                PropertyValue{calibration.slope()}};
    }

    /// Intercept of the network.
    // uses-cert: stamp GOLD CA8E-BAB7-CFF9-E534
    [[nodiscard]] static constexpr Property intercept(
        FrontEndCalibration calibration) noexcept
    {
        return {PropertyId::FrontEndIntercept,
                PropertyValue{calibration.intercept()}};
    }

    /// Opens or closes the front end switch (VHFSW).
    // uses-cert: stamp GOLD 7499-B96D-E804-D4A3
    [[nodiscard]] static constexpr Property vhfSwitch(
        FrontEndSwitch state) noexcept
    {
        return {PropertyId::FrontEndConfig,
                PropertyValue{std::to_underlying(state)}};
    }
};

}  // namespace radio
