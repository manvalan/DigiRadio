// uses-cert: stamp-file GOLD 6B84-94DA-D13A-BFC5
/// @file
/// The calculations of the calibration.

#include "radio/crystal_math.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <numeric>

#include "radio/crystal_constants.hpp"

namespace radio {

namespace {

/// Errors of the good readings, the first count of them.
// uses-cert: stamp GOLD C10A-003C-57E2-8456
struct Offsets {
    /// Errors in ppm.
    std::array<std::int32_t, kOffsetSamples> ppm{};
    /// How many are filled.
    std::size_t count = 0;
};

/// Whether a reading has a signal and an offset that can be trusted.
// uses-cert: stamp GOLD 0EED-86B2-7579-E540
bool isGood(const FmSignal& reading) noexcept
{
    const bool inRange = reading.freqOffset > kOffsetBottom &&
                         reading.freqOffset < kOffsetTop;
    const bool valid = reading.validity == SignalValidity::Valid;
    return valid && !reading.afcRail && inRange &&
           reading.rssi.dbuv >= kMinRssiDbuv &&
           reading.snr >= core::Level<core::dB>{kMinSnrDb};
}

/// The errors of the good readings, lowest first.
// uses-cert: stamp GOLD 8240-4F18-4C23-93FE
Offsets sortedGood(std::span<const FmSignal> readings) noexcept
{
    Offsets good;
    for (const FmSignal& each :
         readings.first(std::min(readings.size(), kOffsetSamples))) {
        if (isGood(each)) {
            good.ppm[good.count++] = each.freqOffset.value();
        }
    }
    std::sort(good.ppm.begin(), good.ppm.begin() + good.count);
    return good;
}

/// The quotient rounded to the nearest whole number; divisor positive.
// uses-cert: stamp GOLD A5C8-897D-D50A-5711
std::int64_t roundedQuotient(std::int64_t dividend,
                             std::int64_t divisor) noexcept
{
    const std::int64_t half = dividend < 0 ? -(divisor / 2) : divisor / 2;
    return (dividend + half) / divisor;
}

/// The mean of the errors, when they are close enough together.
// uses-cert: stamp GOLD F8DC-5DE4-F9B0-2DD9
OffsetResult meanOf(std::span<const std::int32_t> kept) noexcept
{
    if (kept.back() - kept.front() > kMaxSpread.value()) {
        return std::unexpected(XtalError::Unstable);
    }
    const std::int64_t sum =
        std::accumulate(kept.begin(), kept.end(), std::int64_t{0});
    const auto mean =
        roundedQuotient(sum, static_cast<std::int64_t>(kept.size()));
    return core::Deviation<core::ppm>(static_cast<std::int32_t>(mean));
}

/// The frequency that corrects a share of the error.
// uses-cert: stamp GOLD D559-F09E-B94E-3C9C
std::int64_t correctedHertz(CrystalFrequency current,
                            core::Deviation<core::ppm> measured) noexcept
{
    const std::int64_t hertz = current.value().value();
    const std::int64_t whole =
        std::int64_t{core::ppm::Scale::den} * core::percent::Scale::den;
    const std::int64_t change =
        roundedQuotient(hertz * measured.value() * kDamping.value(), whole);
    return hertz - change;
}

}  // namespace

// uses-cert: stamp GOLD 251C-8400-52D0-9AD6
OffsetResult estimateOffset(std::span<const FmSignal> readings) noexcept
{
    const Offsets good = sortedGood(readings);
    if (good.count < kMinGoodSamples) {
        return std::unexpected(XtalError::WeakSignal);
    }
    const auto kept = std::span(good.ppm).subspan(
        kTrimmedPerSide, good.count - 2 * kTrimmedPerSide);
    return meanOf(kept);
}

// uses-cert: stamp GOLD DFA2-DCFD-85F1-DD84
OffsetResult combineStations(core::Deviation<core::ppm> first,
                             core::Deviation<core::ppm> second) noexcept
{
    if (std::abs(first.value() - second.value()) >
        kStationAgreement.value()) {
        return std::unexpected(XtalError::StationsDisagree);
    }
    const std::int64_t sum = std::int64_t{first.value()} + second.value();
    return core::Deviation<core::ppm>(
        static_cast<std::int32_t>(roundedQuotient(sum, 2)));
}

// uses-cert: stamp GOLD B2E3-D520-B15F-7332
std::expected<PowerUpParams, XtalError> proposeCrystal(
    const PowerUpParams& current,
    core::Deviation<core::ppm> measured) noexcept
{
    const std::int32_t size = std::abs(measured.value());
    if (size > kMaxMeasured.value()) {
        return std::unexpected(XtalError::OutOfLimits);
    }
    if (size <= kUnchangedBand.value()) {
        return current;
    }
    const auto next = CrystalFrequency::make(core::Frequency<core::Hz>(
        static_cast<std::int32_t>(
            correctedHertz(current.crystal, measured))));
    if (!next) {
        return std::unexpected(XtalError::OutOfLimits);
    }
    return PowerUpParams{current.bias, *next, current.trim};
}

}  // namespace radio
