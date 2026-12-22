// uses-cert: stamp-file GOLD B97D-B202-C532-E613
/// @file
/// Values of the FM properties that carry a range or a layout.
#pragma once

#include <algorithm>
#include <cstdint>
#include <expected>
#include <utility>

#include "core/quantity.hpp"
#include "radio/fm_constants.hpp"
#include "radio/property_constants.hpp"
#include "radio/property_units.hpp"
#include "radio/radio_error.hpp"

namespace radio {

/// Limits of the FM seek.
// uses-cert: stamp GOLD 4B3C-7559-CD49-B27C
class FmSeekBand {
public:
    /// Accepts two limits of the FM band, on the grid of the chip, the
    /// first below the second; BadArgument otherwise.
    // uses-cert: stamp GOLD DD90-984C-1B27-BAEF
    [[nodiscard]] static constexpr RadioResult<FmSeekBand> make(
        KiloHertz bottom, KiloHertz top) noexcept
    {
        if (!isLimit(bottom) || !isLimit(top) || bottom >= top) {
            return std::unexpected(RadioError::BadArgument);
        }
        return FmSeekBand{bottom, top};
    }

    /// Lower limit.
    // uses-cert: stamp GOLD 7C80-1154-AE5A-661A
    [[nodiscard]] constexpr KiloHertz bottom() const noexcept
    {
        return bottom_;
    }

    /// Upper limit.
    // uses-cert: stamp GOLD 0A2B-5C75-3A71-9A2C
    [[nodiscard]] constexpr KiloHertz top() const noexcept { return top_; }

private:
    // uses-cert: stamp GOLD CD8F-ECC4-7B38-9580
    constexpr FmSeekBand(KiloHertz bottom, KiloHertz top) noexcept
        : bottom_(bottom), top_(top)
    {
    }

    /// True inside the band and on the grid of the chip.
    // uses-cert: stamp GOLD D823-C8F4-505D-9FFE
    [[nodiscard]] static constexpr bool isLimit(KiloHertz limit) noexcept
    {
        return limit.value() >= kFmBandBottomKhz &&
               limit.value() <= kFmBandTopKhz &&
               limit.value() % kFmChipUnitKhz == 0;
    }

    KiloHertz bottom_;
    KiloHertz top_;
};

/// Step of the FM seek.
// uses-cert: stamp GOLD 6C85-F9DB-A45B-0F21
class FmSeekSpacing {
public:
    /// Accepts 50, 100 or 200 kHz; BadArgument otherwise.
    // uses-cert: stamp GOLD 395F-40FB-1E8C-2157
    [[nodiscard]] static constexpr RadioResult<FmSeekSpacing> make(
        KiloHertz step) noexcept
    {
        if (std::ranges::find(kFmSeekSpacingsKhz, step.value()) ==
            kFmSeekSpacingsKhz.end()) {
            return std::unexpected(RadioError::BadArgument);
        }
        return FmSeekSpacing{step};
    }

    /// The step.
    // uses-cert: stamp GOLD D664-1B42-3F5B-2AEF
    [[nodiscard]] constexpr KiloHertz step() const noexcept { return step_; }

private:
    // uses-cert: stamp GOLD F0E9-0E62-D00A-C697
    constexpr explicit FmSeekSpacing(KiloHertz step) noexcept : step_(step) {}

    KiloHertz step_;
};

/// RDS decoder on, with the block errors it accepts.
// uses-cert: stamp GOLD A91D-1137-8054-582E
class RdsConfig {
public:
    /// Tolerance of block B and of blocks C and D.
    // uses-cert: stamp GOLD 5FDC-7F3C-01FE-D36D
    [[nodiscard]] static constexpr RdsConfig make(
        RdsBlockTolerance blockB, RdsBlockTolerance blocksCd) noexcept
    {
        return RdsConfig{static_cast<std::uint16_t>(
            kRdsEnable |
            (std::to_underlying(blockB) << kRdsToleranceBShift) |
            (std::to_underlying(blocksCd) << kRdsToleranceCdShift))};
    }

    /// Code of FM_RDS_CONFIG.
    // uses-cert: stamp GOLD ACAB-52DF-4B81-61DC
    [[nodiscard]] constexpr std::uint16_t code() const noexcept
    {
        return code_;
    }

private:
    // uses-cert: stamp GOLD 8185-1E2E-39C6-7160
    constexpr explicit RdsConfig(std::uint16_t code) noexcept : code_(code)
    {
    }

    std::uint16_t code_;
};

/// RDS groups received before the chip raises the RDS interrupt.
// uses-cert: stamp GOLD 320C-E9C7-E076-8ABA
class RdsFifoDepth {
public:
    /// Refuses zero, which disables RDS reception.
    // uses-cert: stamp GOLD 2A13-CB1A-33C4-71D1
    [[nodiscard]] static constexpr RadioResult<RdsFifoDepth> make(
        std::uint8_t groups) noexcept
    {
        if (groups == 0) {
            return std::unexpected(RadioError::BadArgument);
        }
        return RdsFifoDepth{groups};
    }

    /// Number of groups.
    // uses-cert: stamp GOLD D87E-009E-5661-7B00
    [[nodiscard]] constexpr std::uint8_t groups() const noexcept
    {
        return groups_;
    }

private:
    // uses-cert: stamp GOLD 33DE-BF04-31E6-654B
    constexpr explicit RdsFifoDepth(std::uint8_t groups) noexcept
        : groups_(groups)
    {
    }

    std::uint8_t groups_;
};

/// RSSI a station needs to count as valid.
// uses-cert: stamp GOLD 1790-E2AD-5100-41B2
struct FmValidRssi {
    /// Threshold.
    DbMicroVolt threshold;
};

/// SNR a station needs to count as valid.
// uses-cert: stamp GOLD 12DB-92BD-2914-53AF
struct FmValidSnr {
    /// Threshold.
    Decibel threshold;
};

}  // namespace radio
