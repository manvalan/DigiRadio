// uses-cert: stamp-file GOLD 42B3-A57B-32A3-59E3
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
// uses-cert: stamp GOLD B544-37CB-9B08-5E76
std::uint32_t readFrequencyKhz(
    std::span<const std::uint8_t> payload) noexcept
{
    const std::uint32_t low = payload[kFmRsqFreqLowAt];
    const std::uint32_t high = payload[kFmRsqFreqHighAt];
    return (low | (high << kBitsPerByte)) * kFmChipUnitKhz;
}

/// Fields of a payload of at least kFmRsqMinPayload bytes.
// uses-cert: stamp GOLD 3F43-C521-4395-8D9C
FmSignal readFields(std::span<const std::uint8_t> payload) noexcept
{
    const std::uint8_t flags = payload[kFmRsqFlagsAt];
    const int offset = signedByte(payload[kFmRsqFreqOffAt]);
    return FmSignal{
        .rssiDbuv = signedByte(payload[kFmRsqRssiAt]),
        .snrDb = signedByte(payload[kFmRsqSnrAt]),
        .multipath = readMultipath(payload),
        .freqOffsetPpm = static_cast<std::int16_t>(offset * kFmFreqOffPpm),
        .valid = (flags & kFmRsqValidBit) != 0,
        .afcRail = (flags & kFmRsqAfcRailBit) != 0,
        .frequencyKhz = readFrequencyKhz(payload)};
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
