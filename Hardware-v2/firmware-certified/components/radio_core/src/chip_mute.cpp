// uses-cert: stamp-file GOLD D3AF-DE88-FD29-AD04
/// @file
/// The mute of the chip.

#include "radio/chip_mute.hpp"

#include "radio/audio_properties.hpp"
#include "radio/si_command.hpp"

namespace radio {

// uses-cert: stamp GOLD DA38-9CB2-1A1C-261F
void muteChip(RadioHardware& radio, AudioMute mute)
{
    const RadioBoot chip = radio.band.chip();
    if (chip.run != ChipRun::Booted) {
        return;
    }
    TunerLink& link = chip.band == Band::Dab ? radio.dabLink : radio.fmLink;
    static_cast<void>(
        link.send(setProperty(DigitalAudioProperties::mute(mute))));
}

}  // namespace radio
