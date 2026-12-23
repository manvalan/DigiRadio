// uses-cert: stamp-file GOLD 3F2C-45A6-D5BF-AF7F
/// @file
/// Enhancement levels of the HTTP layer over the DSP task.

#include "dsp_ports/enhancement_adapter.hpp"

#include <chrono>

#include "api/api_constants.hpp"
#include "dsp_ports/command_call.hpp"
#include "dsp_ports/dsp_ports_constants.hpp"
#include "dsp_ports/profile_mapping.hpp"

namespace dsp_ports {

static_assert(kCommandTimeout
                  < std::chrono::milliseconds{api::kPortReplyTimeoutMs},
              "a level must answer within the reply time of the port");

namespace {

/// The command of the effect at this level.
// uses-cert: stamp GOLD 7AD0-52D1-D9A4-7B6C
dsp::SoundCommand commandOf(api::EnhanceKind kind, dsp::EnhanceLevel level)
{
    switch (kind) {
    case api::EnhanceKind::Stereo:
        return dsp::SetSpread{level};
    case api::EnhanceKind::Bass:
        break;
    }
    return dsp::SetBassBoost{level};
}

}  // namespace

// uses-cert: stamp GOLD 2F65-AA91-647B-BDE3
std::expected<void, api::PortFailure> EnhancementAdapter::setLevel(
    api::EnhanceKind kind, api::EnhanceLevel level)
{
    const auto running = runningAudio(snapshot_.latest());
    if (!running) {
        return std::unexpected(running.error());
    }
    return dsp::EnhanceLevel::make(level.value())
        .and_then([this, kind](dsp::EnhanceLevel depth) {
            return carryOut(mailbox_, commandOf(kind, depth),
                            kCommandTimeout);
        })
        .transform_error(portFailureOf);
}

// uses-cert: stamp GOLD C080-FB2D-6CCB-B354
std::expected<void, api::PortFailure> EnhancementAdapter::setBeep(
    api::BeepState /*state*/)
{
    return std::unexpected(api::PortFailure::Unavailable);
}

// uses-cert: stamp GOLD A4D8-AC53-4D70-25F7
std::expected<void, api::PortFailure> EnhancementAdapter::resetProfile()
{
    return std::unexpected(api::PortFailure::Unavailable);
}

}  // namespace dsp_ports
