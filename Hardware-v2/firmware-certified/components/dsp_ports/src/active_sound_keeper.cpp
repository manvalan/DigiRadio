// uses-cert: stamp-file GOLD 4E55-7B72-9D78-25C8
/// @file
/// The active sound into its record.

#include "dsp_ports/active_sound_keeper.hpp"

#include <cstddef>
#include <cstdint>
#include <string>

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
// uses-cert: stamp GOLD 4E3C-AB04-03E7-2E80
void addClosedInput(boot::JsonObjectBuilder& json,
                    const std::optional<dsp::PlayingSound>& playing)
{
    if (playing && playing->withheld) {
        json.addText(kSoundClosedInputField,
                     dsp::nameOf(playing->withheld->input));
    }
}

/// The longest time of each kind of command told, as an object.
// uses-cert: stamp GOLD 6AEB-4E2F-8BDD-110F
std::string longestObject(const dsp::LongestCommands& longest)
{
    boot::JsonObjectBuilder json;
    for (std::size_t kind = 0; kind < kCommandKindWords.size(); ++kind) {
        const auto took = longest.of(static_cast<dsp::CommandKind>(kind));
        json.addNumber(kCommandKindWords[kind],
                       static_cast<std::uint64_t>(took.value()));
    }
    return json.str();
}

}  // namespace

// uses-cert: stamp GOLD E4BB-B5FD-D444-8768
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

// uses-cert: stamp GOLD FA9F-99DE-D29E-28F4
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

// uses-cert: stamp GOLD 4267-B4DE-A143-DCFC
boot::SectionName ActiveSoundKeeper::name() const
{
    return boot::SectionName::fixed(kSoundPartName);
}

// uses-cert: stamp GOLD 087D-0A6C-1C1F-F273
std::optional<boot::SectionValue> ActiveSoundKeeper::renderValue() const
{
    const ActiveSoundStatus status = store_.status();
    boot::JsonObjectBuilder json;
    json.addText(kSoundLoadField,
        kStoredWords[static_cast<std::size_t>(status.load)]);
    json.addText(kSoundWriteField,
        kActiveWriteWords[static_cast<std::size_t>(status.write)]);
    json.addText(kSoundRecordsField, recordsWord(records_.worst()));
    addClosedInput(json, snapshot_.sound());
    json.addLiteral(kSoundLongestField, longestObject(snapshot_.longest()));
    return boot::sectionValueOrNone(json.str());
}

}  // namespace dsp_ports
