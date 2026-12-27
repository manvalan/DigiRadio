// uses-cert: stamp-file GOLD A533-29D7-0C8E-440D
/// @file
/// The active sound into its record.

#include "dsp_ports/active_sound_keeper.hpp"

#include <cstddef>

#include "boot/json_writer.hpp"
#include "dsp/mixer_names.hpp"
#include "dsp_ports/sound_health_constants.hpp"
#include "dsp_ports/stored_sound.hpp"

namespace dsp_ports {

namespace {

/// The word for the records of the user.
// uses-cert: stamp GOLD C087-4CFA-4D75-890D
std::string_view recordsWord(StoredCondition worst)
{
    return worst < StoredCondition::Corrupt
        ? kSoundRecordsOk
        : kStoredWords[static_cast<std::size_t>(worst)];
}

/// Names the input the start keeps closed, if there is one.
// uses-cert: stamp GOLD CD25-CE00-67E2-0CC9
void addWithheldInput(boot::JsonObjectBuilder& json,
                    const std::optional<dsp::PlayingSound>& playing)
{
    if (playing && playing->withheld) {
        json.addText(kSoundWithheldInputField,
                     dsp::nameOf(playing->withheld->input));
    }
}

}  // namespace

// uses-cert: stamp GOLD 6373-10EE-A89B-143A
void ActiveSoundKeeper::tick(core::Instant<core::ms> now)
{
    // Asked before the store reads again, so that no failure goes unseen.
    unread_ = unread_
        || store_.status().load == StoredCondition::ReadFailed;
    if (const auto playing = snapshot_.sound()) {
        offer(activeStateOf(*playing), now);
    }
    store_.tick(now);
}

// uses-cert: stamp GOLD CC07-0BF2-D923-231C
void ActiveSoundKeeper::offer(
    const dsp::ActiveSoundState& state, core::Instant<core::ms> now)
{
    if (unread_ && !standIn_) {
        standIn_ = state;
    }
    const StoredCondition load = store_.status().load;
    if (load == StoredCondition::ReadFailed
        || (load == StoredCondition::Saved && standIn_ == state)) {
        return;
    }
    unread_ = false;
    standIn_.reset();
    // A record that may not be written over says so in its status.
    static_cast<void>(store_.take(state, now));
}

// uses-cert: stamp GOLD 734E-45CE-F84B-2B38
boot::SectionName ActiveSoundKeeper::name() const
{
    return boot::SectionName::fixed(kSoundPartName);
}

// uses-cert: stamp GOLD C781-72EB-2AE1-0005
std::optional<boot::SectionValue> ActiveSoundKeeper::renderValue() const
{
    const ActiveSoundStatus status = store_.status();
    boot::JsonObjectBuilder json;
    json.addText(kSoundLoadField,
        kStoredWords[static_cast<std::size_t>(status.load)]);
    json.addText(kSoundWriteField,
        kActiveWriteWords[static_cast<std::size_t>(status.write)]);
    json.addText(kSoundRecordsField, recordsWord(records_.worst()));
    addWithheldInput(json, snapshot_.sound());
    return boot::sectionValueOrNone(json.str());
}

}  // namespace dsp_ports
