// uses-cert: stamp-file GOLD 0B2C-9541-C3E5-2F73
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
// uses-cert: stamp GOLD 4B8E-536D-0B2F-E9E7
void appendOptionalWord(std::vector<std::uint8_t>& out,
                        std::optional<std::uint32_t> value)
{
    out.push_back(static_cast<std::uint8_t>(value.has_value()));
    core::appendU32Le(out, value.value_or(0));
}

/// Appends the band, the value and the two optional DAB fields.
// uses-cert: stamp GOLD A478-6B46-DF03-D093
void appendDab(std::vector<std::uint8_t>& out, const DabTarget& target)
{
    out.push_back(static_cast<std::uint8_t>(radio::Band::Dab));
    core::appendU32Le(out, target.channel.index().value());
    appendOptionalWord(out, target.serviceId);
    appendOptionalWord(out, target.componentId);
}

/// An FM target has no service and no component.
// uses-cert: stamp GOLD 666D-B029-6172-905D
void appendFm(std::vector<std::uint8_t>& out,
              core::Frequency<core::kHz> frequency)
{
    out.push_back(static_cast<std::uint8_t>(radio::Band::Fm));
    core::appendU32Le(out, static_cast<std::uint32_t>(frequency.value()));
    appendOptionalWord(out, std::nullopt);
    appendOptionalWord(out, std::nullopt);
}

/// The optional field whose flag is at that offset, followed by its value.
// uses-cert: stamp GOLD C670-38E9-8A28-B395
std::optional<std::uint32_t> optionalWordAt(
    std::span<const std::uint8_t> bytes, std::size_t flagOffset)
{
    if (bytes[flagOffset] == 0) {
        return std::nullopt;
    }
    return core::readU32Le(bytes, flagOffset + 1);
}

/// The DAB target of the bytes; an index outside the table is refused.
// uses-cert: stamp GOLD 4D78-BCF2-5EA1-F340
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
// uses-cert: stamp GOLD E7D4-EDE1-F957-4279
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

// uses-cert: stamp GOLD 05F6-5417-12BD-E01F
void TuneTargetCodec::append(std::vector<std::uint8_t>& out,
                             const TuneTarget& target)
{
    if (const auto* dab = std::get_if<DabTarget>(&target)) {
        appendDab(out, *dab);
        return;
    }
    appendFm(out, std::get<core::Frequency<core::kHz>>(target));
}

// uses-cert: stamp GOLD 8E76-175D-4D9B-DF65
void TuneTargetCodec::appendAbsent(std::vector<std::uint8_t>& out)
{
    out.insert(out.end(), kTuneTargetBytes, std::uint8_t{0});
}

// uses-cert: stamp GOLD 0130-3972-0B5B-AC3C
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

// uses-cert: stamp GOLD 2072-009E-A9BE-3D2E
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
