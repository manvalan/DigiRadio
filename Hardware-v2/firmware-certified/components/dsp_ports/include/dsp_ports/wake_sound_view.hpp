// uses-cert: stamp-file GOLD 3D73-0D6B-8DAA-2EDF
/// @file
/// The sound as the wake sequence of an alarm reads it: what the DSP task
/// published, the gate of the sound, the update and the pending restart.
#pragma once

#include <optional>

#include "boot/wifi_roaming.hpp"
#include "core/restart_pending.hpp"
#include "dsp/audio_snapshot.hpp"
#include "dsp/sound_hold.hpp"
#include "svc/alarm_wake_ports.hpp"

namespace dsp_ports {

/// What the view reads. All of it outlives the view.
// uses-cert: stamp GOLD 45AB-DFD4-6F4D-D809
struct WakeSoundSources {
    /// What the DSP task last published.
    const dsp::AudioSnapshot& snapshot;
    /// The reasons that hold the sound.
    const dsp::SoundHold& hold;
    /// The update, as the rest of the firmware asks it (FlashBusyState).
    const boot::IOtaState& update;
    /// Whether the board is about to reboot.
    const core::IRestartPending& restart;
};

/// The sound view of the wake sequence. Any task may ask it; it changes
/// nothing.
///
/// The gate tells only the first reason in force. So Ota and Restart are
/// read from the update and the restart themselves, and DspDownload also
/// from the published state of the program: none of them is hidden behind
/// another reason. Stopping is the first reason, so the gate tells it
/// exactly. SleepFade is not told while Stopping holds, and Standby is not
/// told while any other reason holds: a question per reason would need a
/// change of the gate (C).
// uses-cert: stamp GOLD E5A2-988A-A6D9-C8F2
class WakeSoundView final : public svc::IWakeSound {
public:
    /// Takes what it reads, without touching it.
    explicit WakeSoundView(const WakeSoundSources& sources) noexcept;

    /// True when the published program is Running and the audio of the chip
    /// was read.
    [[nodiscard]] bool ready() const override;

    /// Whether the reason holds the sound, within the limits told above.
    [[nodiscard]] bool holds(svc::WakeHold reason) const override;

    /// The volume of the chip as last read while the program runs, brought
    /// inside the range of the volume; none when the view is not ready.
    [[nodiscard]] std::optional<core::VolumeLevel> volume() const override;

private:
    /// Whether the reason is told by its own source, beside the gate.
    [[nodiscard]] bool toldApart(svc::WakeHold reason) const;

    WakeSoundSources sources_;
};

}  // namespace dsp_ports
