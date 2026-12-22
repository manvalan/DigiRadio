// uses-cert: stamp-file GOLD DCF6-3CB1-4B28-05C0
/// @file
/// Byte layout of a stored tuning target.

#include "core/little_endian.hpp"
#include "svc/tune_target_codec.hpp"

#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <span>
#include <utility>
#include <variant>
#include <vector>

#include "svc/tune_target_constants.hpp"

namespace svc {

namespace {

/// Appends a presence flag and the value, zero when there is none.
// uses-cert: stamp GOLD 17C3-4A59-C9A2-2DB9
void appendOptionalWord(std::vector<std::uint8_t>& out,
                        std::optional<std::uint32_t> value)
{
    out.push_back(static_cast<std::uint8_t>(value.has_value()));
    core::appendU32Le(out, value.value_or(0));
}

/// Appends the band, the value and the two optional DAB fields.
// uses-cert: stamp GOLD 1853-030D-040F-BB21
void appendDab(std::vector<std::uint8_t>& out, const DabTarget& target)
{
    out.push_back(static_cast<std::uint8_t>(radio::Band::Dab));
    core::appendU32Le(out, target.channel.index().value());
    appendOptionalWord(out, target.serviceId);
    appendOptionalWord(out, target.componentId);
}

/// An FM target has no service and no component.
// uses-cert: stamp GOLD C4C8-1A3C-5F25-1F8C
void appendFm(std::vector<std::uint8_t>& out,
              core::Frequency<core::kHz> frequency)
{
    out.push_back(static_cast<std::uint8_t>(radio::Band::Fm));
    core::appendU32Le(out, static_cast<std::uint32_t>(frequency.value()));
    appendOptionalWord(out, std::nullopt);
    appendOptionalWord(out, std::nullopt);
}

/// The optional field whose flag is at that offset, followed by its value.
// uses-cert: stamp GOLD C638-CED5-47DD-22FB
std::optional<std::uint32_t> optionalWordAt(
    std::span<const std::uint8_t> bytes, std::size_t flagOffset)
{
    if (bytes[flagOffset] == 0) {
        return std::nullopt;
    }
    return core::readU32Le(bytes, flagOffset + 1);
}

/// The DAB target of the bytes; an index outside the table is refused.
// uses-cert: stamp GOLD F89E-A7A8-61D7-B33B
std::expected<TuneTarget, StationError> dabAt(
    std::span<const std::uint8_t> bytes)
{
    const std::uint32_t index = core::readU32Le(bytes, kTargetValueOffset);
    const auto channel = radio::DabChannel::fromIndex(index);
    if (!channel) {
        return std::unexpected(StationError::OutOfRange);
    }
    return DabTarget{*channel,
                     optionalWordAt(bytes, kTargetHasSidOffset),
                     optionalWordAt(bytes, kTargetHasCidOffset)};
}

/// The target as it is written, before the rules are applied.
// uses-cert: stamp GOLD 4BAB-B8C4-44BE-73CF
std::expected<TuneTarget, StationError> targetAt(
    std::span<const std::uint8_t> bytes)
{
    const auto dabBand = static_cast<std::uint8_t>(radio::Band::Dab);
    if (bytes[kTargetBandOffset] == dabBand) {
        return dabAt(bytes);
    }
    const std::uint32_t khz = core::readU32Le(bytes, kTargetValueOffset);
    return TuneTarget{core::Frequency<core::kHz>{
        static_cast<std::int32_t>(khz)}};
}

}  // namespace

// uses-cert: stamp GOLD 5DA4-092E-0E60-E5F8
void TuneTargetCodec::append(std::vector<std::uint8_t>& out,
                             const TuneTarget& target)
{
    if (const auto* dab = std::get_if<DabTarget>(&target)) {
        appendDab(out, *dab);
        return;
    }
    appendFm(out, std::get<core::Frequency<core::kHz>>(target));
}

// uses-cert: stamp GOLD FFF5-8B47-9B8A-14BC
void TuneTargetCodec::appendAbsent(std::vector<std::uint8_t>& out)
{
    out.insert(out.end(), kTuneTargetBytes, std::uint8_t{0});
}

// uses-cert: stamp GOLD 2ED1-73B1-EF61-F781
bool TuneTargetCodec::hasKnownFields(std::span<const std::uint8_t> bytes)
{
    const std::uint8_t band = bytes[kTargetBandOffset];
    const std::uint8_t sid = bytes[kTargetHasSidOffset];
    const std::uint8_t cid = bytes[kTargetHasCidOffset];
    const bool idsFit = band == static_cast<std::uint8_t>(radio::Band::Dab)
                            ? sid <= 1 && cid <= 1
                            : sid == 0 && cid == 0;
    return band <= static_cast<std::uint8_t>(radio::Band::Dab) && idsFit;
}

// uses-cert: stamp GOLD C361-6724-8D42-DD16
std::expected<TuneTarget, StationError> TuneTargetCodec::read(
    std::span<const std::uint8_t> bytes)
{
    const auto target = targetAt(bytes);
    if (!target) {
        return target;
    }
    if (const auto checked = checkTuneTarget(*target); !checked) {
        return std::unexpected(checked.error());
    }
    return target;
}

}  // namespace svc
