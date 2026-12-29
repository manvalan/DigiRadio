// uses-cert: stamp-file GOLD 34E8-7A7C-DD0D-3332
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
// uses-cert: stamp GOLD FE0B-063A-4972-623F
struct Offsets {
    /// Errors in ppm.
    std::array<std::int32_t, kOffsetSamples> ppm{};
    /// How many are filled.
    std::size_t count = 0;
};

/// Whether a reading has a signal and an offset that can be trusted.
// uses-cert: stamp GOLD 2F68-6728-91AB-E9BB
bool isGood(const FmSignal& reading) noexcept
{
    const bool inRange = reading.carrier.offset > kOffsetBottom &&
                         reading.carrier.offset < kOffsetTop;
    const bool valid = reading.validity == SignalValidity::Valid;
    return valid && !reading.carrier.afcRail && inRange &&
           reading.rssi.dbuv >= kMinRssiDbuv &&
           reading.snr >= core::Level<core::dB>{kMinSnrDb};
}

/// The errors of the good readings, lowest first.
// uses-cert: stamp GOLD F14B-63DE-A3FD-94C4
Offsets sortedGood(std::span<const FmSignal> readings) noexcept
{
    Offsets good;
    for (const FmSignal& each :
         readings.first(std::min(readings.size(), kOffsetSamples))) {
        if (isGood(each)) {
            good.ppm[good.count++] = each.carrier.offset.value();
        }
    }
    std::sort(good.ppm.begin(), good.ppm.begin() + good.count);
    return good;
}

/// The quotient rounded to the nearest whole number; divisor positive.
// uses-cert: stamp GOLD C446-F777-5DA0-6761
std::int64_t roundedQuotient(std::int64_t dividend,
                             std::int64_t divisor) noexcept
{
    const std::int64_t half = dividend < 0 ? -(divisor / 2) : divisor / 2;
    return (dividend + half) / divisor;
}

/// The mean of the errors, when they are close enough together.
// uses-cert: stamp GOLD 9D8E-B49E-324B-1329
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
// uses-cert: stamp GOLD 892D-1860-4A4E-C181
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

/// The absolute error of a point.
// uses-cert: stamp GOLD 4B54-4EA4-B146-2D12
std::int32_t sizeOf(const TrimPoint& point) noexcept
{
    return std::abs(point.offset.value());
}

/// Whether the error of the last point is zero or crossed zero.
// uses-cert: stamp GOLD 8DE5-3B17-9D57-5DB0
bool crossesZero(std::span<const TrimPoint> points) noexcept
{
    const std::int32_t last = points.back().offset.value();
    if (last == 0 || points.size() < 2) {
        return last == 0;
    }
    const std::int32_t before = points[points.size() - 2].offset.value();
    return (last < 0) != (before < 0);
}

/// Whether the absolute error grew in each of the last kTrimGrowths steps.
// uses-cert: stamp GOLD E035-7132-ED64-DF4D
bool keepsGrowing(std::span<const TrimPoint> points) noexcept
{
    if (points.size() <= kTrimGrowths) {
        return false;
    }
    const auto last = points.last(kTrimGrowths + 1);
    for (std::size_t step = 1; step < last.size(); ++step) {
        if (sizeOf(last[step]) <= sizeOf(last[step - 1])) {
            return false;
        }
    }
    return true;
}

}  // namespace

// uses-cert: stamp GOLD 1A5D-A866-C6E1-0E6A
ProposalKind kindOf(const PowerUpParams& proposed,
                    const PowerUpParams& inUse) noexcept
{
    return proposed == inUse ? ProposalKind::Unchanged
                             : ProposalKind::Changes;
}

// uses-cert: stamp GOLD EA73-D105-6C2D-551C
std::optional<CrystalTrim> nextTrim(CrystalTrim trim) noexcept
{
    const auto next = CrystalTrim::make(
        static_cast<std::uint8_t>(trim.value() + kCtunStep));
    if (!next) {
        return std::nullopt;
    }
    return *next;
}

// uses-cert: stamp GOLD 5554-EA1D-632A-7965
bool trimSearchEnds(std::span<const TrimPoint> points) noexcept
{
    return !points.empty() && (crossesZero(points) || keepsGrowing(points));
}

// uses-cert: stamp GOLD 3016-3A57-4161-48C7
std::expected<CrystalTrim, XtalError> bestTrim(
    std::span<const TrimPoint> points) noexcept
{
    const auto best = std::ranges::min_element(
        points, {}, [](const TrimPoint& point) { return sizeOf(point); });
    if (best == points.end() || sizeOf(*best) > kTrimSearchLimit.value()) {
        return std::unexpected(XtalError::OutOfLimits);
    }
    return best->trim;
}

// uses-cert: stamp GOLD E3EB-3FEF-3BF2-BAE0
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

// uses-cert: stamp GOLD 3449-DB6B-1ECC-115C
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

// uses-cert: stamp GOLD D60E-6D03-3167-CAC2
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

// uses-cert: stamp GOLD 6877-5ED7-8F39-011D
std::expected<CrystalProposal, XtalError> proposalOf(
    const PowerUpParams& current, core::Deviation<core::ppm> measured,
    StationCount stations) noexcept
{
    return proposeCrystal(current, measured)
        .transform([&](const PowerUpParams& proposed) {
            return CrystalProposal{
                proposed, measured,
                kindOf(proposed, current), stations,
                RestoreOutcome::NothingToRestore};
        });
}

}  // namespace radio
