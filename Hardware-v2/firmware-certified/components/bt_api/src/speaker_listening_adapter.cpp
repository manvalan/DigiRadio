// uses-cert: stamp-file GOLD 0A9C-A2DA-81F2-B13A
/// @file
/// The port of the speaker.

#include "bt_api/speaker_listening_adapter.hpp"

#include <array>
#include <utility>

namespace bt_api {

namespace {

/// The states of the port in the order of boot::SpeakerListening.
constexpr std::array kPortStates{
    svc::SpeakerListening::Unknown, svc::SpeakerListening::NoSpeaker,
    svc::SpeakerListening::Linked, svc::SpeakerListening::Listening,
    svc::SpeakerListening::Paused};

static_assert(std::to_underlying(boot::SpeakerListening::Paused) + 1 ==
                  kPortStates.size(),
              "one port state for each board state");

}  // namespace

// uses-cert: stamp GOLD F71E-BC43-DD21-5410
SpeakerListeningAdapter::SpeakerListeningAdapter(
    const boot::ISpeakerReading& published) noexcept
    : published_(published)
{
}

// uses-cert: stamp GOLD A297-0CBB-8EDD-A19A
svc::SpeakerListening SpeakerListeningAdapter::state() const noexcept
{
    return kPortStates[std::to_underlying(published_.reading().state)];
}

// uses-cert: stamp GOLD 984F-86C4-EC66-7F87
std::optional<core::Instant<core::ms>> SpeakerListeningAdapter::since()
    const noexcept
{
    const boot::SpeakerReading reading = published_.reading();
    if (reading.state == boot::SpeakerListening::Unknown) {
        return std::nullopt;
    }
    return reading.since;
}

}  // namespace bt_api
