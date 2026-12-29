// uses-cert: stamp-file GOLD 12BF-EFA4-B6C0-BAC1
/// @file
/// The curve of the DAB antenna as numbers.

#include "radio/curve_math.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <iterator>
#include <limits>
#include <optional>

namespace radio {

namespace {

/// The run of points that make the top of a curve.
// uses-cert: stamp GOLD 5C8F-BEC2-5985-A564
struct Plateau {
    /// Its first place.
    std::size_t first;
    /// Its last place.
    std::size_t last;
};

/// A point a least squares line turns on: frequency in MHz and capacitor
/// in steps.
// uses-cert: stamp GOLD AD6F-8F6C-06EB-786A
struct Pivot {
    /// Frequency.
    double x;
    /// Capacitor.
    double y;
};

/// A frequency in MHz.
// uses-cert: stamp GOLD 30A4-69B3-26F0-842C
double megahertzOf(core::Frequency<core::kHz> at) noexcept
{
    return static_cast<double>(at.value()) / kKhzPerMhz;
}

/// The capacitor the line gives at a frequency.
// uses-cert: stamp GOLD 8C0F-012B-9D22-861D
double exactAt(VaractorCodes codes, core::Frequency<core::kHz> at) noexcept
{
    return codes.slope / kVaractorSlopeScale * megahertzOf(at) +
           codes.intercept;
}

/// A code of the chip, when the value fits one.
// uses-cert: stamp GOLD 2DAD-D61C-29D3-A7D8
std::optional<std::int16_t> codeOf(double value) noexcept
{
    const long rounded = std::lround(value);
    if (rounded < std::numeric_limits<std::int16_t>::min() ||
        rounded > std::numeric_limits<std::int16_t>::max()) {
        return std::nullopt;
    }
    return static_cast<std::int16_t>(rounded);
}

/// Whether a point is within the plateau of the maximum.
// uses-cert: stamp GOLD D971-D59D-1EE4-1053
bool isOnTop(const CurvePoint& point, std::int32_t top) noexcept
{
    return top - point.rssi.q8 <= kCurvePlateau;
}

/// The last place on top reached from the peak going by step (1 up, -1
/// down), across at most kCurvePlateauGap points below in a row.
// uses-cert: stamp GOLD 097C-FBF4-3570-7CD5
std::size_t edgeOf(std::span<const CurvePoint> points, std::size_t peak,
                   std::ptrdiff_t step) noexcept
{
    const std::int32_t top = points[peak].rssi.q8;
    auto edge = static_cast<std::ptrdiff_t>(peak);
    for (auto at = edge + step;
         at >= 0 && at < std::ssize(points) &&
         std::abs(at - edge) <= kCurvePlateauGap + 1;
         at += step) {
        if (isOnTop(points[static_cast<std::size_t>(at)], top)) {
            edge = at;
        }
    }
    return static_cast<std::size_t>(edge);
}

/// The run on top around the first maximum.
// uses-cert: stamp GOLD 1621-55AF-085E-2F41
Plateau plateauAround(std::span<const CurvePoint> points,
                      std::size_t peak) noexcept
{
    return {edgeOf(points, peak, -1), edgeOf(points, peak, 1)};
}

/// The end of the points of the channel that starts at from.
// uses-cert: stamp GOLD CC0C-B171-29D2-8BA0
std::size_t endOfChannel(std::span<const CurvePoint> points,
                         std::size_t from) noexcept
{
    std::size_t end = from;
    while (end < points.size() && points[end].channel == points[from].channel) {
        ++end;
    }
    return end;
}

/// The bests of the channels that rose above the noise.
// uses-cert: stamp GOLD 3544-6360-56EF-99E7
CurveBests bestsOf(std::span<const CurvePoint> points) noexcept
{
    CurveBests bests;
    std::size_t from = 0;
    while (from < points.size()) {
        const std::size_t end = endOfChannel(points, from);
        if (const auto best = bestCapacitor(points.subspan(from, end - from))) {
            static_cast<void>(bests.append({points[from].channel, *best}));
        }
        from = end;
    }
    return bests;
}

/// The distance between the lowest and the highest channel.
// uses-cert: stamp GOLD 8898-0E62-64A1-A6A5
core::Frequency<core::kHz> spanOf(const CurveBests& bests) noexcept
{
    std::int32_t low = std::numeric_limits<std::int32_t>::max();
    std::int32_t high = std::numeric_limits<std::int32_t>::min();
    for (std::size_t place = 0; place < bests.size(); ++place) {
        const std::int32_t khz = bests.at(place).channel.frequency().value();
        low = std::min(low, khz);
        high = std::max(high, khz);
    }
    return core::Frequency<core::kHz>{high - low};
}

/// The means of the bests: the pivot of the free line.
// uses-cert: stamp GOLD F0C6-8656-D876-B336
Pivot centreOf(const CurveBests& bests) noexcept
{
    Pivot sum{0, 0};
    for (std::size_t place = 0; place < bests.size(); ++place) {
        sum.x += megahertzOf(bests.at(place).channel.frequency());
        sum.y += bests.at(place).capacitor.chipValue();
    }
    const auto count = static_cast<double>(bests.size());
    return {sum.x / count, sum.y / count};
}

/// The slope of the least squares line through the pivot, in steps per
/// MHz: sum((x - x0)(y - y0)) / sum((x - x0)^2).
// uses-cert: stamp GOLD A19F-A917-6BE4-6072
double slopeOf(const CurveBests& bests, Pivot pivot) noexcept
{
    double xy = 0;
    double xx = 0;
    for (std::size_t place = 0; place < bests.size(); ++place) {
        const double x =
            megahertzOf(bests.at(place).channel.frequency()) - pivot.x;
        const double y = bests.at(place).capacitor.chipValue() - pivot.y;
        xy += x * y;
        xx += x * x;
    }
    return xy / xx;
}

/// The codes of the least squares line through the pivot: VARB keeps the
/// line through it with the slope as it is rounded.
// uses-cert: stamp GOLD 7E7E-51B5-D771-6C32
std::expected<VaractorCodes, CurveError> lineThrough(const CurveBests& bests,
                                                     Pivot pivot) noexcept
{
    const auto slope = codeOf(slopeOf(bests, pivot) * kVaractorSlopeScale);
    if (!slope) {
        return std::unexpected(CurveError::OutOfLimits);
    }
    const auto intercept =
        codeOf(pivot.y - *slope / kVaractorSlopeScale * pivot.x);
    if (!intercept) {
        return std::unexpected(CurveError::OutOfLimits);
    }
    return VaractorCodes{*slope, *intercept};
}

/// Where a line out of the capacitor at a channel is pinned: there,
/// kCurvePinMargin inside the limit it crosses. None while it fits.
// uses-cert: stamp GOLD 2C5C-28D8-A7FC-F73B
std::optional<Pivot> pinAt(VaractorCodes codes, std::size_t channel) noexcept
{
    const auto at = DabChannel::fromIndex(channel)->frequency();
    const std::int32_t step = capacitorAt(codes, at);
    if (step < kVaractorMin) {
        return Pivot{megahertzOf(at), kVaractorMin + kCurvePinMargin};
    }
    if (step > kVaractorMax) {
        return Pivot{megahertzOf(at), kVaractorMax - kCurvePinMargin};
    }
    return std::nullopt;
}

/// The pin of a line out at one end of the band only. None when it is
/// out at both: no line through one limit reaches the other.
// uses-cert: stamp GOLD 2152-82AF-98F3-4868
std::optional<Pivot> pinOf(VaractorCodes codes) noexcept
{
    const auto low = pinAt(codes, 0);
    const auto high = pinAt(codes, kDabChannelCount - 1);
    if (low && high) {
        return std::nullopt;
    }
    return low ? low : high;
}

/// The least squares line, or, when it leaves the band at one end, the
/// least squares line through the pin there: the best line with that
/// limit active.
// uses-cert: stamp GOLD 018B-4BF1-9610-0A1E
std::expected<VaractorCodes, CurveError> boundedLine(
    const CurveBests& bests) noexcept
{
    return lineThrough(bests, centreOf(bests))
        .and_then([&](VaractorCodes free)
                      -> std::expected<VaractorCodes, CurveError> {
            if (fitsTheBand(free)) {
                return free;
            }
            const auto pin = pinOf(free);
            if (!pin) {
                return std::unexpected(CurveError::OutOfLimits);
            }
            return lineThrough(bests, *pin);
        });
}

/// The line of channels far enough apart, else their offset.
// uses-cert: stamp GOLD ACA7-BDF3-ABB4-8B6C
std::expected<CurveFit, CurveError> fitOfKind(const CurveBests& bests) noexcept
{
    const auto line = fitLine(bests);
    if (line || line.error() != CurveError::NarrowSpan) {
        return line.transform([&](VaractorCodes codes) {
            return CurveFit{codes, bests, CurveKind::Line};
        });
    }
    return fitOffset(bests).transform([&](VaractorCodes codes) {
        return CurveFit{codes, bests, CurveKind::Offset};
    });
}

}  // namespace

// uses-cert: stamp GOLD 0886-4D01-A271-885A
std::expected<AntennaCapacitor, CurveError> bestCapacitor(
    std::span<const CurvePoint> points) noexcept
{
    const auto byRssi = [](const CurvePoint& point) { return point.rssi.q8; };
    if (points.empty()) {
        return std::unexpected(CurveError::FlatCurve);
    }
    const auto peak = std::ranges::max_element(points, {}, byRssi);
    const auto low = std::ranges::min_element(points, {}, byRssi);
    if (peak->rssi.q8 - low->rssi.q8 < kCurveMinRise) {
        return std::unexpected(CurveError::FlatCurve);
    }
    const Plateau run = plateauAround(
        points, static_cast<std::size_t>(peak - points.begin()));
    const auto centre = (points[run.first].capacitor.chipValue() +
                         points[run.last].capacitor.chipValue()) /
                        2;
    return *AntennaCapacitor::make(static_cast<std::uint16_t>(centre));
}

// uses-cert: stamp GOLD 34E3-20F2-DE89-98F8
std::expected<VaractorCodes, CurveError> fitLine(
    const CurveBests& bests) noexcept
{
    if (bests.size() < kCurveMinChannels) {
        return std::unexpected(CurveError::TooFewChannels);
    }
    if (spanOf(bests) < kCurveMinSpan) {
        return std::unexpected(CurveError::NarrowSpan);
    }
    return boundedLine(bests);
}

// uses-cert: stamp GOLD 797F-CE41-19E8-2160
std::expected<VaractorCodes, CurveError> fitOffset(
    const CurveBests& bests) noexcept
{
    if (bests.size() < kCurveMinChannels) {
        return std::unexpected(CurveError::TooFewChannels);
    }
    // The bests are 1 to kAntCapMax, so is their mean: it fits a code.
    const long mean = std::lround(centreOf(bests).y);
    return VaractorCodes{0, static_cast<std::int16_t>(mean)};
}

// uses-cert: stamp GOLD 6E4B-5740-9B6F-0D58
std::expected<void, CurveError> checkLine(VaractorCodes codes,
                                          const CurveBests& bests) noexcept
{
    if (!fitsTheBand(codes)) {
        return std::unexpected(CurveError::OutOfLimits);
    }
    for (std::size_t place = 0; place < bests.size(); ++place) {
        const ChannelBest& best = bests.at(place);
        const double off = exactAt(codes, best.channel.frequency()) -
                           best.capacitor.chipValue();
        if (std::abs(off) > kCurveResidual) {
            return std::unexpected(CurveError::OutOfLimits);
        }
    }
    return {};
}

// uses-cert: stamp GOLD 8865-4115-18B2-78D4
bool fitsTheBand(VaractorCodes codes) noexcept
{
    return !pinAt(codes, 0) && !pinAt(codes, kDabChannelCount - 1);
}

// uses-cert: stamp GOLD 48CD-3516-4ED1-4B16
std::int32_t capacitorAt(VaractorCodes codes,
                         core::Frequency<core::kHz> at) noexcept
{
    return static_cast<std::int32_t>(std::lround(exactAt(codes, at)));
}

// uses-cert: stamp GOLD BFAC-1660-774E-1451
std::expected<CurveFit, CurveError> proposeLine(
    std::span<const CurvePoint> points) noexcept
{
    const CurveBests bests = bestsOf(points);
    if (bests.size() == 0 && !points.empty()) {
        return std::unexpected(CurveError::FlatCurve);
    }
    return fitOfKind(bests).and_then(
        [&](const CurveFit& fit) -> std::expected<CurveFit, CurveError> {
            return checkLine(fit.codes, bests).transform([&] { return fit; });
        });
}

}  // namespace radio
