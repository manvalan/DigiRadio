// uses-cert: stamp-file GOLD 872D-6AB8-597C-B4A9
/// @file
/// The active sound into its record.

#include "dsp_ports/active_sound_keeper.hpp"

#include <cstddef>

#include "boot/json_writer.hpp"
#include "dsp_ports/sound_health_constants.hpp"
#include "dsp_ports/stored_sound.hpp"

namespace dsp_ports {

// uses-cert: stamp GOLD 982F-FE57-EE4C-5508
void ActiveSoundKeeper::tick(core::Instant<core::ms> now)
{
    if (const auto playing = snapshot_.sound()) {
        // A record that may not be written over says so in its status.
        static_cast<void>(store_.take(activeStateOf(*playing), now));
    }
    store_.tick(now);
}

// uses-cert: stamp GOLD 6009-18AB-6994-3CDA
boot::SectionName ActiveSoundKeeper::name() const
{
    return boot::SectionName::fixed(kSoundPartName);
}

// uses-cert: stamp GOLD 565E-2580-C485-EF0A
std::optional<boot::SectionValue> ActiveSoundKeeper::renderValue() const
{
    const ActiveSoundStatus status = store_.status();
    boot::JsonObjectBuilder json;
    json.addText(kSoundLoadField,
        kStoredWords[static_cast<std::size_t>(status.load)]);
    json.addText(kSoundWriteField,
        kActiveWriteWords[static_cast<std::size_t>(status.write)]);
    return boot::sectionValueOrNone(json.str());
}

}  // namespace dsp_ports
