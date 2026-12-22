// uses-cert: stamp-file GOLD 646E-FAD5-5E69-2664
/// @file
/// Properties of the varactor front end.
#pragma once

#include "radio/property.hpp"

namespace radio {

/// Slope and intercept of the varactor network of one band.
// uses-cert: stamp GOLD C8B3-FA70-EFE1-788F
class FrontEndCalibration {
public:
    /// Codes of the FM row of AN851.
    // uses-cert: stamp GOLD 1EC3-78DC-42D3-0E30
    [[nodiscard]] static constexpr FrontEndCalibration fm() noexcept
    {
        return {kFmFrontEndSlope, kFmFrontEndIntercept};
    }

    /// Codes of the DAB row of AN851.
    // uses-cert: stamp GOLD AF8E-8A17-559D-1964
    [[nodiscard]] static constexpr FrontEndCalibration dab() noexcept
    {
        return {kDabFrontEndSlope, kDabFrontEndIntercept};
    }

    /// Slope code.
    // uses-cert: stamp GOLD 17D4-C03D-A0B6-7FDA
    [[nodiscard]] constexpr std::uint16_t slope() const noexcept
    {
        return slope_;
    }

    /// Intercept code.
    // uses-cert: stamp GOLD 6A03-6E29-29FB-5444
    [[nodiscard]] constexpr std::uint16_t intercept() const noexcept
    {
        return intercept_;
    }

private:
    // uses-cert: stamp GOLD F116-53C2-5BBE-7DA4
    constexpr FrontEndCalibration(std::uint16_t slope,
                                  std::uint16_t intercept) noexcept
        : slope_(slope), intercept_(intercept)
    {
    }

    std::uint16_t slope_;
    std::uint16_t intercept_;
};

/// Makes the properties 0x1710 to 0x1712.
// uses-cert: stamp GOLD 62C3-7CFD-DE17-84B8
class FrontEndProperties {
public:
    /// Slope of the network.
    // uses-cert: stamp GOLD D713-2666-9413-64B2
    [[nodiscard]] static constexpr Property slope(
        FrontEndCalibration calibration) noexcept
    {
        return {PropertyId::FrontEndSlope,
                PropertyValue{calibration.slope()}};
    }

    /// Intercept of the network.
    // uses-cert: stamp GOLD 7BFA-03EF-5EA9-6CF5
    [[nodiscard]] static constexpr Property intercept(
        FrontEndCalibration calibration) noexcept
    {
        return {PropertyId::FrontEndIntercept,
                PropertyValue{calibration.intercept()}};
    }

    /// Switches the front end on.
    // uses-cert: stamp GOLD A2EF-A53F-DF78-E8D2
    [[nodiscard]] static constexpr Property enable() noexcept
    {
        return {PropertyId::FrontEndEnable, PropertyValue{kFrontEndOn}};
    }
};

}  // namespace radio
