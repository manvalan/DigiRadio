// uses-cert: stamp-file GOLD AB03-3E44-8794-B78A
/// @file
/// The active sound into its record.

#include "dsp_ports/active_sound_keeper.hpp"

#include <cstddef>

#include "boot/json_writer.hpp"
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

}  // namespace

// uses-cert: stamp GOLD F270-0B09-C030-6C30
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

// uses-cert: stamp GOLD F190-BB5C-F3BC-92C0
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

// uses-cert: stamp GOLD 040B-42A0-4E0A-7FE3
boot::SectionName ActiveSoundKeeper::name() const
{
    return boot::SectionName::fixed(kSoundPartName);
}

// uses-cert: stamp GOLD 4D82-24BE-E62A-DA3C
std::optional<boot::SectionValue> ActiveSoundKeeper::renderValue() const
{
    const ActiveSoundStatus status = store_.status();
    boot::JsonObjectBuilder json;
    json.addText(kSoundLoadField,
        kStoredWords[static_cast<std::size_t>(status.load)]);
    json.addText(kSoundWriteField,
        kActiveWriteWords[static_cast<std::size_t>(status.write)]);
    json.addText(kSoundRecordsField, recordsWord(records_.worst()));
    return boot::sectionValueOrNone(json.str());
}

}  // namespace dsp_ports
