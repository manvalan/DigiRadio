// uses-cert: stamp-file GOLD 65BE-7C33-D05D-DEF2
/// @file
/// Whether the Bluetooth speaker is listening.

#include "bt1058/bt_speaker_listening.hpp"

#include "bt1058/bt_constants.hpp"

namespace bt1058 {

namespace {

/// What +PLAYSTAT=n asks; nothing for a value the board does not read.
// uses-cert: stamp GOLD F100-DC90-CA67-5DD0
std::optional<PlayIntent> intentOfStatus(std::string_view text) noexcept
{
    const auto number = btNumber(text);
    if (number == kPlayStatusPlaying) {
        return PlayIntent::Play;
    }
    if (number == kPlayStatusStopped || number == kPlayStatusPaused) {
        return PlayIntent::Pause;
    }
    return std::nullopt;
}

/// Whether a speaker is connected in this state.
// uses-cert: stamp GOLD D66E-9C33-2738-2C96
bool isLinkUp(A2dpState link) noexcept
{
    return link == A2dpState::Connected || link == A2dpState::Streaming ||
           link == A2dpState::Paused;
}

}  // namespace

// uses-cert: stamp GOLD 73DC-288B-8EE9-DE78
std::optional<PlayIntent> playIntentOf(const BtEvent& event) noexcept
{
    if (event.key == kKeyRemotePlay) {
        return PlayIntent::Play;
    }
    if (event.key == kKeyRemotePause || event.key == kKeyRemoteStop) {
        return PlayIntent::Pause;
    }
    if (event.key == kKeyPlayStatus) {
        return intentOfStatus(event.text);
    }
    return std::nullopt;
}

// uses-cert: stamp GOLD 3C85-3443-2798-B0B7
SpeakerListening speakerListeningOf(A2dpState link, PlayIntent intent) noexcept
{
    if (link == A2dpState::Streaming) {
        return intent == PlayIntent::Pause ? SpeakerListening::Paused
                                           : SpeakerListening::Listening;
    }
    if (isLinkUp(link)) {
        return SpeakerListening::Linked;
    }
    return link == A2dpState::Unknown ? SpeakerListening::Unknown
                                      : SpeakerListening::NoSpeaker;
}

// uses-cert: stamp GOLD 3908-7BDB-3F2F-CEB8
void SpeakerIntent::onEvent(const BtEvent& event) noexcept
{
    intent_ = playIntentOf(event).value_or(intent_);
}

// uses-cert: stamp GOLD 5FEF-662E-872D-E3E9
void SpeakerIntent::seeLink(A2dpState link) noexcept
{
    if (isLinkUp(link_) && !isLinkUp(link)) {
        intent_ = PlayIntent::None;
    }
    link_ = link;
}

// uses-cert: stamp GOLD 6AB6-9DA0-A68B-D322
PlayIntent SpeakerIntent::intent() const noexcept { return intent_; }

// uses-cert: stamp GOLD 2175-3CE6-7933-EDBF
SpeakerWatch::SpeakerWatch(BtListeningCell& cell) noexcept : cell_(cell) {}

// uses-cert: stamp GOLD 3E99-3576-6C6B-8DC9
void SpeakerWatch::hear(const BtEvent& event) noexcept
{
    intent_.onEvent(event);
}

// uses-cert: stamp GOLD A839-C71E-F457-2FEF
void SpeakerWatch::publish(A2dpState link,
                           core::Instant<core::ms> now) noexcept
{
    intent_.seeLink(link);
    cell_.publish(speakerListeningOf(link, intent_.intent()), now);
}

// uses-cert: stamp GOLD 8FF4-7479-9DF2-DCBB
void SpeakerWatch::forget() noexcept
{
    intent_ = SpeakerIntent{};
    // The instant of Unknown says nothing: the last one stays.
    cell_.publish(SpeakerListening::Unknown, cell_.reading().since);
}

}  // namespace bt1058
