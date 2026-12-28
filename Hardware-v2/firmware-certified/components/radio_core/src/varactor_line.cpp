// uses-cert: stamp-file GOLD 818B-9BB2-4FCC-7163
/// @file
/// The DAB varactor line, its record and its choice.

#include "radio/varactor_line.hpp"

#include <algorithm>
#include <bit>
#include <vector>

#include "core/crc32.hpp"
#include "core/little_endian.hpp"
#include "radio/curve_math.hpp"
#include "radio/property_constants.hpp"

namespace radio {

namespace {

/// Whether the record has the right length, version and CRC.
// uses-cert: stamp GOLD 5BF5-197E-7ECD-3FBF
bool isSound(std::span<const std::uint8_t> bytes) noexcept
{
    return bytes.size() == kVaractorRecordBytes &&
           bytes[kVaractorVersionAt] == kVaractorRecordVersion &&
           core::readU32Le(bytes, kVaractorCrcAt) ==
               core::crc32(bytes.first(kVaractorCrcAt));
}

/// A signed code read from its two bytes.
// uses-cert: stamp GOLD DC23-348B-A96A-8E75
std::int16_t codeAt(std::span<const std::uint8_t> bytes,
                    std::size_t at) noexcept
{
    return std::bit_cast<std::int16_t>(core::readU16Le(bytes, at));
}

}  // namespace

// uses-cert: stamp GOLD 8E5F-5CCC-08A0-2B21
VaractorLine::VaractorLine(VaractorCodes codes) noexcept : codes_(codes)
{
}

// uses-cert: stamp GOLD 8E0A-C9A3-5417-7984
std::expected<VaractorLine, CurveError> VaractorLine::make(
    VaractorCodes codes) noexcept
{
    if (!fitsTheBand(codes)) {
        return std::unexpected(CurveError::OutOfLimits);
    }
    return VaractorLine{codes};
}

// uses-cert: stamp GOLD D209-9C05-A971-4825
VaractorLine VaractorLine::factory() noexcept
{
    return VaractorLine{
        {std::bit_cast<std::int16_t>(kDabFrontEndSlope),
         std::bit_cast<std::int16_t>(kDabFrontEndIntercept)}};
}

// uses-cert: stamp GOLD 1863-8158-4A8D-4007
VaractorCodes VaractorLine::codes() const noexcept
{
    return codes_;
}

// uses-cert: stamp GOLD 822D-0745-FCCC-368E
VaractorResolver::VaractorResolver(const IVaractorStore& store) noexcept
    : store_(store)
{
}

// uses-cert: stamp GOLD AAA8-DC4D-DA26-055E
ResolvedVaractor VaractorResolver::resolve() const noexcept
{
    const VaractorRead nvs = store_.read();
    if (nvs.line) {
        return {*nvs.line, VaractorOrigin::Nvs, nvs.state};
    }
    return {VaractorLine::factory(), VaractorOrigin::Factory, nvs.state};
}

// uses-cert: stamp GOLD FAD4-144D-9463-4F90
VaractorRecordBytes encodeVaractorRecord(const VaractorLine& line)
{
    std::vector<std::uint8_t> body{kVaractorRecordVersion};
    core::appendU16Le(body, std::bit_cast<std::uint16_t>(line.codes().slope));
    core::appendU16Le(body,
                      std::bit_cast<std::uint16_t>(line.codes().intercept));
    core::appendU32Le(body, core::crc32(body));
    VaractorRecordBytes record{};
    std::ranges::copy(body, record.begin());
    return record;
}

// uses-cert: stamp GOLD ACF6-0DD3-202E-9F17
VaractorRead decodeVaractorRecord(std::span<const std::uint8_t> bytes) noexcept
{
    if (!isSound(bytes)) {
        return {RecordState::Corrupt};
    }
    const auto line = VaractorLine::make(
        {codeAt(bytes, kVaractorSlopeAt), codeAt(bytes, kVaractorInterceptAt)});
    if (!line) {
        return {RecordState::Corrupt};
    }
    return {RecordState::Valid, *line};
}

}  // namespace radio
