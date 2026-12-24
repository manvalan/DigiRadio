// uses-cert: stamp-file GOLD B9BC-3D44-79EE-A1B8
/// @file
/// The port of the speaker.

#include "bt_api/speaker_listening_adapter.hpp"

namespace bt_api {

// uses-cert: stamp GOLD BAD0-815C-6805-F159
SpeakerListeningAdapter::SpeakerListeningAdapter(
    const boot::ISpeakerReading& published) noexcept
    : published_(published)
{
}

// uses-cert: stamp GOLD D448-01F9-E48C-9BAE
svc::SpeakerListening SpeakerListeningAdapter::state() const noexcept
{
    return published_.reading().state;
}

// uses-cert: stamp GOLD E67E-9DB8-1D55-DCA6
core::Instant<core::ms> SpeakerListeningAdapter::since() const noexcept
{
    return published_.reading().since;
}

}  // namespace bt_api
