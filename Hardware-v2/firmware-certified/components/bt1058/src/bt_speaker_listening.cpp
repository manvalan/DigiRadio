// uses-cert: stamp-file GOLD 9047-BC44-6290-22C1
/// @file
/// Whether the Bluetooth speaker is listening.

#include "bt1058/bt_speaker_listening.hpp"

#include "bt1058/bt_constants.hpp"

namespace bt1058 {

namespace {

/// What +PLAYSTAT=n asks; nothing for a value the board does not read.
// uses-cert: stamp GOLD 662A-4550-566B-38EF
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
// uses-cert: stamp GOLD DA30-5DDB-D5D0-58E5
bool isLinkUp(A2dpState link) noexcept
{
    return link == A2dpState::Connected || link == A2dpState::Streaming ||
           link == A2dpState::Paused;
}

}  // namespace

// uses-cert: stamp GOLD 9BC0-9BAD-2217-4161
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

// uses-cert: stamp GOLD D502-A129-B966-8BD1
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

// uses-cert: stamp GOLD D3AB-B731-E36B-33A7
void SpeakerIntent::onEvent(const BtEvent& event) noexcept
{
    intent_ = playIntentOf(event).value_or(intent_);
}

// uses-cert: stamp GOLD 122C-DCD8-9383-1228
void SpeakerIntent::seeLink(A2dpState link) noexcept
{
    if (isLinkUp(link_) && !isLinkUp(link)) {
        intent_ = PlayIntent::None;
    }
    link_ = link;
}

// uses-cert: stamp GOLD 047E-41F3-C16B-8A8B
PlayIntent SpeakerIntent::intent() const noexcept { return intent_; }

// uses-cert: stamp GOLD 4F87-8CBE-B311-F7DA
SpeakerWatch::SpeakerWatch(BtListeningCell& cell) noexcept : cell_(cell) {}

// uses-cert: stamp GOLD 664F-EFC5-E6B5-FDB7
void SpeakerWatch::hear(const BtEvent& event) noexcept
{
    intent_.onEvent(event);
}

// uses-cert: stamp GOLD C036-B442-F985-593F
void SpeakerWatch::publish(A2dpState link,
                           core::Instant<core::ms> now) noexcept
{
    intent_.seeLink(link);
    cell_.publish(speakerListeningOf(link, intent_.intent()), now);
}

// uses-cert: stamp GOLD 0A91-F24B-D519-3D2E
void SpeakerWatch::forget() noexcept
{
    intent_ = SpeakerIntent{};
    // The instant of Unknown says nothing: the last one stays.
    cell_.publish(SpeakerListening::Unknown, cell_.reading().since);
}

}  // namespace bt1058
