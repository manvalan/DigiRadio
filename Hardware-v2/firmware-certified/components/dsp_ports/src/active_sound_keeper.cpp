// uses-cert: stamp-file GOLD 61FA-9681-2CCC-B9B4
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

// uses-cert: stamp GOLD 1D9D-97CD-1585-5182
void ActiveSoundKeeper::tick(core::Instant<core::ms> now)
{
    if (const auto playing = snapshot_.sound()) {
        // A record that may not be written over says so in its status.
        static_cast<void>(store_.take(activeStateOf(*playing), now));
    }
    store_.tick(now);
}

// uses-cert: stamp GOLD 54D0-92CC-763B-4884
boot::SectionName ActiveSoundKeeper::name() const
{
    return boot::SectionName::fixed(kSoundPartName);
}

// uses-cert: stamp GOLD F52F-A6A2-2D08-86EB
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
