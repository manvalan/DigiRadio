// uses-cert: stamp-file GOLD 48D9-FF98-788D-3A11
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
// uses-cert: stamp GOLD 94D2-EFAE-5D2C-EEA0
class FmSeekBand {
public:
    /// Accepts two limits of the FM band, on the grid of the chip, the
    /// first below the second; BadArgument otherwise.
    // uses-cert: stamp GOLD 4BC4-5A1E-888F-9152
    [[nodiscard]] static constexpr RadioResult<FmSeekBand> make(
        KiloHertz bottom, KiloHertz top) noexcept
    {
        if (!isLimit(bottom) || !isLimit(top) || bottom >= top) {
            return std::unexpected(RadioError::BadArgument);
        }
        return FmSeekBand{bottom, top};
    }

    /// Lower limit.
    // uses-cert: stamp GOLD 0B37-7923-6F79-EF79
    [[nodiscard]] constexpr KiloHertz bottom() const noexcept
    {
        return bottom_;
    }

    /// Upper limit.
    // uses-cert: stamp GOLD 1749-5290-0EC8-7A00
    [[nodiscard]] constexpr KiloHertz top() const noexcept { return top_; }

private:
    // uses-cert: stamp GOLD 8290-A28C-6267-75EB
    constexpr FmSeekBand(KiloHertz bottom, KiloHertz top) noexcept
        : bottom_(bottom), top_(top)
    {
    }

    /// True inside the band and on the grid of the chip.
    // uses-cert: stamp GOLD E7B0-04BF-F92E-77AA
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
// uses-cert: stamp GOLD 394E-1B4A-DFF3-0A00
class FmSeekSpacing {
public:
    /// Accepts 50, 100 or 200 kHz; BadArgument otherwise.
    // uses-cert: stamp GOLD 4A9F-887C-4965-44DE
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
    // uses-cert: stamp GOLD 47F6-1924-F4BA-39CF
    [[nodiscard]] constexpr KiloHertz step() const noexcept { return step_; }

private:
    // uses-cert: stamp GOLD EC7A-D197-F99D-E78D
    constexpr explicit FmSeekSpacing(KiloHertz step) noexcept : step_(step) {}

    KiloHertz step_;
};

/// RDS decoder on, with the block errors it accepts.
// uses-cert: stamp GOLD B757-B250-48B4-B88D
class RdsConfig {
public:
    /// Tolerance of block B and of blocks C and D.
    // uses-cert: stamp GOLD CD56-9FC8-1267-98DC
    [[nodiscard]] static constexpr RdsConfig make(
        RdsBlockTolerance blockB, RdsBlockTolerance blocksCd) noexcept
    {
        return RdsConfig{static_cast<std::uint16_t>(
            kRdsEnable |
            (std::to_underlying(blockB) << kRdsToleranceBShift) |
            (std::to_underlying(blocksCd) << kRdsToleranceCdShift))};
    }

    /// Code of FM_RDS_CONFIG.
    // uses-cert: stamp GOLD FB5D-4EA8-FCA1-B2ED
    [[nodiscard]] constexpr std::uint16_t code() const noexcept
    {
        return code_;
    }

private:
    // uses-cert: stamp GOLD 6D12-6329-7594-2165
    constexpr explicit RdsConfig(std::uint16_t code) noexcept : code_(code)
    {
    }

    std::uint16_t code_;
};

/// RDS groups received before the chip raises the RDS interrupt.
// uses-cert: stamp GOLD 5526-80EE-E18C-E335
class RdsFifoDepth {
public:
    /// Refuses zero, which disables RDS reception.
    // uses-cert: stamp GOLD 53CE-1DB2-4C23-05DA
    [[nodiscard]] static constexpr RadioResult<RdsFifoDepth> make(
        std::uint8_t groups) noexcept
    {
        if (groups == 0) {
            return std::unexpected(RadioError::BadArgument);
        }
        return RdsFifoDepth{groups};
    }

    /// Number of groups.
    // uses-cert: stamp GOLD FD70-765A-C9E8-8E68
    [[nodiscard]] constexpr std::uint8_t groups() const noexcept
    {
        return groups_;
    }

private:
    // uses-cert: stamp GOLD 6B72-5B17-D999-90B0
    constexpr explicit RdsFifoDepth(std::uint8_t groups) noexcept
        : groups_(groups)
    {
    }

    std::uint8_t groups_;
};

/// RSSI a station needs to count as valid.
// uses-cert: stamp GOLD 19CD-601F-46F0-2B98
struct FmValidRssi {
    /// Threshold.
    DbMicroVolt threshold;
};

/// SNR a station needs to count as valid.
// uses-cert: stamp GOLD 4F65-EC87-D625-3092
struct FmValidSnr {
    /// Threshold.
    Decibel threshold;
};

}  // namespace radio
