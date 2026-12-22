// uses-cert: stamp-file GOLD 5B6A-D7C3-8C98-AF09
/// @file
/// Reading of the FM_RSQ_STATUS reply.

#include "radio/fm_signal.hpp"

#include <span>

#include "radio/fm_constants.hpp"

namespace radio {

namespace {

/// Byte of the reply as the signed number it carries.
// uses-cert: stamp GOLD 4994-A7B5-42F6-512B
std::int8_t signedByte(std::uint8_t value) noexcept
{
    return static_cast<std::int8_t>(value);
}

/// MULT, absent from a payload that ends at SNR.
// uses-cert: stamp GOLD 8503-8F21-B534-2EE2
std::optional<std::uint8_t> readMultipath(
    std::span<const std::uint8_t> payload) noexcept
{
    if (payload.size() <= kFmRsqMultipathAt) {
        return std::nullopt;
    }
    return payload[kFmRsqMultipathAt];
}

/// READFREQ in kHz.
// uses-cert: stamp GOLD 990E-1DB2-1033-F11D
core::Frequency<core::kHz> readFrequency(
    std::span<const std::uint8_t> payload) noexcept
{
    const std::uint32_t low = payload[kFmRsqFreqLowAt];
    const std::uint32_t high = payload[kFmRsqFreqHighAt];
    return core::Frequency<core::kHz>{static_cast<std::int32_t>(
        (low | (high << kBitsPerByte)) * kFmChipUnitKhz)};
}

/// The VALID flag.
// uses-cert: stamp GOLD C4C0-C430-0A83-C027
SignalValidity validityOf(std::uint8_t flags) noexcept
{
    return (flags & kFmRsqValidBit) != 0 ? SignalValidity::Valid
                                         : SignalValidity::Invalid;
}

/// Fields of a payload of at least kFmRsqMinPayload bytes.
// uses-cert: stamp GOLD CB91-9056-6570-1FDC
FmSignal readFields(std::span<const std::uint8_t> payload) noexcept
{
    const std::uint8_t flags = payload[kFmRsqFlagsAt];
    const int offset = signedByte(payload[kFmRsqFreqOffAt]);
    return FmSignal{
        .rssi = {signedByte(payload[kFmRsqRssiAt])},
        .snr = core::Level<core::dB>{signedByte(payload[kFmRsqSnrAt])},
        .multipath = readMultipath(payload),
        .freqOffset = core::Deviation<core::ppm>(offset * kFmFreqOffPpm),
        .validity = validityOf(flags),
        .afcRail = (flags & kFmRsqAfcRailBit) != 0,
        .frequency = readFrequency(payload)};
}

}  // namespace

// uses-cert: stamp GOLD 0E91-3301-2296-1B48
bool stcReached(const SiReply& reply) noexcept
{
    return (reply.status().front() & kStatusStcInt) != 0;
}

// uses-cert: stamp GOLD D4C8-CF7C-992F-05A0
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
