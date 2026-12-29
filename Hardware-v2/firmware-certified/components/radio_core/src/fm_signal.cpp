// uses-cert: stamp-file GOLD C1AD-E583-44D8-C6D6
/// @file
/// Reading of the FM_RSQ_STATUS reply.

#include "radio/fm_signal.hpp"

#include <span>

#include "radio/fm_constants.hpp"

namespace radio {

namespace {

/// Byte of the reply as the signed number it carries.
// uses-cert: stamp GOLD 00D7-D413-EC84-1CD5
std::int8_t signedByte(std::uint8_t value) noexcept
{
    return static_cast<std::int8_t>(value);
}

/// MULT, absent from a payload that ends at SNR.
// uses-cert: stamp GOLD 5E28-F16E-B751-4430
std::optional<std::uint8_t> readMultipath(
    std::span<const std::uint8_t> payload) noexcept
{
    if (payload.size() <= kFmRsqMultipathAt) {
        return std::nullopt;
    }
    return payload[kFmRsqMultipathAt];
}

/// READFREQ in kHz.
// uses-cert: stamp GOLD FFD2-BF9C-6EF1-3249
core::Frequency<core::kHz> readFrequency(
    std::span<const std::uint8_t> payload) noexcept
{
    const std::uint32_t low = payload[kFmRsqFreqLowAt];
    const std::uint32_t high = payload[kFmRsqFreqHighAt];
    return core::Frequency<core::kHz>{static_cast<std::int32_t>(
        (low | (high << kBitsPerByte)) * kFmChipUnitKhz)};
}

/// The VALID flag.
// uses-cert: stamp GOLD E2FB-8467-2BAD-646F
SignalValidity validityOf(std::uint8_t flags) noexcept
{
    return (flags & kFmRsqValidBit) != 0 ? SignalValidity::Valid
                                         : SignalValidity::Invalid;
}

/// Fields of a payload of at least kFmRsqMinPayload bytes.
// uses-cert: stamp GOLD D1EC-49D4-2AE9-2557
FmSignal readFields(std::span<const std::uint8_t> payload) noexcept
{
    const std::uint8_t flags = payload[kFmRsqFlagsAt];
    const int offset = signedByte(payload[kFmRsqFreqOffAt]);
    return FmSignal{
        .rssi = {signedByte(payload[kFmRsqRssiAt])},
        .snr = core::Level<core::dB>{signedByte(payload[kFmRsqSnrAt])},
        .multipath = readMultipath(payload),
        .carrier = {.offset = core::Deviation<core::ppm>(
                        offset * kFmFreqOffPpm),
                    .afcRail = (flags & kFmRsqAfcRailBit) != 0},
        .validity = validityOf(flags),
        .frequency = readFrequency(payload)};
}

}  // namespace

// uses-cert: stamp GOLD 0DC3-CFB2-2B43-F611
bool stcReached(const SiReply& reply) noexcept
{
    return (reply.status().front() & kStatusStcInt) != 0;
}

// uses-cert: stamp GOLD F5AC-37AE-0D9A-677A
RadioResult<FmSignal> parseFmRsq(const SiReply& reply) noexcept
{
    const auto accepted = reply.accepted();
    if (!accepted) {
        return std::unexpected(accepted.error());
    }
    if (reply.payload().size() < kFmRsqMinPayload) {
        return std::unexpected(RadioError::BadReply);
    }
    return readFields(reply.payload());
}

}  // namespace radio
