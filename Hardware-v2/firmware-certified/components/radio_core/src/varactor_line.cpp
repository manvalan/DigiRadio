// uses-cert: stamp-file GOLD 8403-745E-8ECE-C4A0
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

// uses-cert: stamp GOLD 2221-FCE7-B553-C92E
VaractorLine::VaractorLine(VaractorCodes codes) noexcept : codes_(codes)
{
}

// uses-cert: stamp GOLD 37BC-0AB9-784D-7F65
std::expected<VaractorLine, CurveError> VaractorLine::make(
    VaractorCodes codes) noexcept
{
    if (!fitsTheBand(codes)) {
        return std::unexpected(CurveError::OutOfLimits);
    }
    return VaractorLine{codes};
}

// uses-cert: stamp GOLD A915-03FE-6A30-96F9
VaractorLine VaractorLine::factory() noexcept
{
    return VaractorLine{
        {std::bit_cast<std::int16_t>(kDabFrontEndSlope),
         std::bit_cast<std::int16_t>(kDabFrontEndIntercept)}};
}

// uses-cert: stamp GOLD 80CD-F403-5A6C-8A1C
VaractorCodes VaractorLine::codes() const noexcept
{
    return codes_;
}

// uses-cert: stamp GOLD CF6F-FAB2-2910-494E
ConstantVaractor::ConstantVaractor(const VaractorLine& line) noexcept
    : line_(line)
{
}

// uses-cert: stamp GOLD 4280-269B-90A6-FFDE
VaractorLine ConstantVaractor::dabLine() const
{
    return line_;
}

// uses-cert: stamp GOLD DED1-319D-6AF6-CDE1
VaractorResolver::VaractorResolver(const IVaractorStore& store) noexcept
    : store_(store)
{
}

// uses-cert: stamp GOLD B69E-5BAB-B969-EF16
ResolvedVaractor VaractorResolver::resolve() const noexcept
{
    const VaractorRead nvs = store_.read();
    if (nvs.line) {
        return {*nvs.line, VaractorOrigin::Nvs, nvs.state};
    }
    return {VaractorLine::factory(), VaractorOrigin::Factory, nvs.state};
}

// uses-cert: stamp GOLD B4B4-2B06-E98C-FEBC
VaractorLine VaractorResolver::dabLine() const
{
    return resolve().line;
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
