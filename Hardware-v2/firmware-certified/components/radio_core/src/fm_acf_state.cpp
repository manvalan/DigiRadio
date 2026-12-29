// uses-cert: stamp-file GOLD DF4F-8636-FD0D-A9E3
/// @file
/// Reading of the FM_ACF_STATUS reply.

#include "radio/fm_acf_state.hpp"

#include <span>

#include "radio/fm_acf_ranges.hpp"
#include "radio/fm_constants.hpp"

namespace radio {

namespace {

/// The function whose STATE and CONV flags are the given bits of RESP5.
// uses-cert: stamp GOLD 0022-3500-8A22-CB63
AcfFunctionState functionOf(std::uint8_t flags, std::uint8_t stateBit,
                            std::uint8_t convBit) noexcept
{
    return {.activity = (flags & stateBit) != 0 ? AcfActivity::Active
                                                : AcfActivity::Idle,
            .convergence = (flags & convBit) != 0
                               ? AcfConvergence::Settled
                               : AcfConvergence::Settling};
}

/// STBLEND, without the PILOT bit.
// uses-cert: stamp GOLD F25D-5CBC-26F8-CE17
std::uint8_t separationOf(std::uint8_t stereo) noexcept
{
    return static_cast<std::uint8_t>(stereo & kFmAcfSeparationMask);
}

/// The PILOT bit.
// uses-cert: stamp GOLD B557-21EE-0C54-93CC
StereoPilot pilotOf(std::uint8_t stereo) noexcept
{
    return (stereo & kFmAcfPilotBit) != 0 ? StereoPilot::Present
                                          : StereoPilot::Absent;
}

/// True when HIGHCUT and STBLEND are in the ranges of AN649.
// uses-cert: stamp GOLD E036-937C-8D03-2FA2
bool inRange(std::span<const std::uint8_t> payload) noexcept
{
    const std::uint8_t cut = payload[kFmAcfHighCutAt];
    return cut >= kFmAcfHighCutMinSteps && cut <= kFmAcfHighCutMaxSteps &&
           separationOf(payload[kFmAcfStereoAt]) <= kFmAcfSeparationMax;
}

/// Fields of a payload of at least kFmAcfMinPayload bytes.
// uses-cert: stamp GOLD 22E3-87E6-F64E-4A2D
FmAcfState readFields(std::span<const std::uint8_t> payload) noexcept
{
    const std::uint8_t flags = payload[kFmAcfFlagsAt];
    const std::uint8_t stereo = payload[kFmAcfStereoAt];
    const auto attenuation = static_cast<std::int32_t>(
        payload[kFmAcfAttenuationAt] & kFmAcfAttenuationMask);
    return FmAcfState{
        .softMute = functionOf(flags, kFmAcfSoftMuteStateBit,
                               kFmAcfSoftMuteConvBit),
        .highCut = functionOf(flags, kFmAcfHighCutStateBit,
                              kFmAcfHighCutConvBit),
        .blend = functionOf(flags, kFmAcfBlendStateBit, kFmAcfBlendConvBit),
        .attenuation = core::Level<core::dB>{attenuation},
        .highCutFrequency = kHighCutStep * payload[kFmAcfHighCutAt],
        .pilot = pilotOf(stereo),
        .separation = StereoSeparation{separationOf(stereo)}};
}

}  // namespace

// uses-cert: stamp GOLD 4095-E789-A1A3-920C
RadioResult<FmAcfState> parseFmAcf(const SiReply& reply) noexcept
{
    const auto accepted = reply.accepted();
    if (!accepted) {
        return std::unexpected(accepted.error());
    }
    const auto payload = reply.payload();
    if (payload.size() < kFmAcfMinPayload || !inRange(payload)) {
        return std::unexpected(RadioError::BadReply);
    }
    return readFields(payload);
}

}  // namespace radio
