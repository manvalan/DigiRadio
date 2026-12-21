// uses-cert: stamp-file GOLD 5C64-7326-3610-44B8
/// @file
/// Byte layout of a stored tuning target.

#include "svc/tune_target_codec.hpp"

#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <span>
#include <utility>
#include <variant>
#include <vector>

#include "svc/little_endian.hpp"
#include "svc/tune_target_constants.hpp"

namespace svc {

namespace {

/// Appends a presence flag and the value, zero when there is none.
// uses-cert: stamp GOLD 0237-E4CC-C3CE-461E
void appendOptionalWord(std::vector<std::uint8_t>& out,
                        std::optional<std::uint32_t> value)
{
    out.push_back(static_cast<std::uint8_t>(value.has_value()));
    appendWord(out, value.value_or(0));
}

/// The optional field whose flag is at that offset, followed by its value.
// uses-cert: stamp GOLD D534-A73C-4B1C-2C80
std::optional<std::uint32_t> optionalWordAt(
    std::span<const std::uint8_t> bytes, std::size_t flagOffset)
{
    if (bytes[flagOffset] == 0) {
        return std::nullopt;
    }
    return readWord(bytes.subspan(flagOffset + 1));
}

/// The DAB target of the bytes; an index beyond a byte is refused before it
/// could be shortened into a valid one.
// uses-cert: stamp GOLD 8546-40D8-0FA9-67AC
std::expected<TuneTarget, StationError> dabAt(
    std::span<const std::uint8_t> bytes)
{
    const std::uint32_t index = readWord(bytes.subspan(kTargetValueOffset));
    if (!std::in_range<std::uint8_t>(index)) {
        return std::unexpected(StationError::OutOfRange);
    }
    return DabTarget{static_cast<std::uint8_t>(index),
                     optionalWordAt(bytes, kTargetHasSidOffset),
                     optionalWordAt(bytes, kTargetHasCidOffset)};
}

/// The target as it is written, before the rules are applied.
// uses-cert: stamp GOLD CB12-3DF1-F062-C936
std::expected<TuneTarget, StationError> targetAt(
    std::span<const std::uint8_t> bytes)
{
    if (bytes[kTargetBandOffset] == static_cast<std::uint8_t>(Band::Dab)) {
        return dabAt(bytes);
    }
    return TuneTarget{readWord(bytes.subspan(kTargetValueOffset))};
}

}  // namespace

// uses-cert: stamp GOLD C824-67C7-0787-9F09
void TuneTargetCodec::append(std::vector<std::uint8_t>& out,
                             const TuneTarget& target)
{
    const auto* khz = std::get_if<std::uint32_t>(&target);
    const DabTarget dab = khz ? DabTarget{} : std::get<DabTarget>(target);
    out.push_back(static_cast<std::uint8_t>(khz ? Band::Fm : Band::Dab));
    appendWord(out, khz ? *khz : dab.freqIndex);
    appendOptionalWord(out, dab.serviceId);
    appendOptionalWord(out, dab.componentId);
}

// uses-cert: stamp GOLD 7A79-4C7C-D66A-9595
bool TuneTargetCodec::hasKnownFields(std::span<const std::uint8_t> bytes)
{
    const std::uint8_t band = bytes[kTargetBandOffset];
    const std::uint8_t sid = bytes[kTargetHasSidOffset];
    const std::uint8_t cid = bytes[kTargetHasCidOffset];
    const bool idsFit = band == static_cast<std::uint8_t>(Band::Dab)
                            ? sid <= 1 && cid <= 1
                            : sid == 0 && cid == 0;
    return band <= static_cast<std::uint8_t>(Band::Dab) && idsFit;
}

// uses-cert: stamp GOLD 70A5-8C72-7629-AE2B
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
