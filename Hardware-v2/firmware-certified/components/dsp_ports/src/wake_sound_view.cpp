// uses-cert: stamp-file GOLD 0106-2712-7C93-F076
/// @file
/// The published sound and the reasons that hold it, for the alarm.

#include "dsp_ports/wake_sound_view.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <utility>

namespace dsp_ports {

namespace {

/// The reason of the gate for each reason of the alarm, in WakeHold order.
constexpr std::array kGateReasons{
    dsp::HoldReason::Stopping, dsp::HoldReason::SleepFade,
    dsp::HoldReason::DspDownload, dsp::HoldReason::Ota,
    dsp::HoldReason::Restart, dsp::HoldReason::Standby};

static_assert(kGateReasons.size()
                  == std::to_underlying(svc::WakeHold::Standby) + 1,
              "one reason of the gate for each reason of the alarm");

/// The reason of the gate that the reason of the alarm names.
// The two lists have the same names in the same order (see the assert).
// uses-cert: stamp GOLD 93A0-700E-0781-3A4E
dsp::HoldReason gateReasonOf(svc::WakeHold reason) noexcept
{
    return kGateReasons[std::to_underlying(reason)];
}

/// True while the program is being loaded or the chip is lent, as the DSP
/// task holds DspDownload.
// uses-cert: stamp GOLD A11E-E207-843E-D2EA
bool downloading(dsp::DspState state) noexcept
{
    return state == dsp::DspState::Booting
        || state == dsp::DspState::Loading
        || state == dsp::DspState::Maintenance;
}

/// The level in tenths of a dB, inside the range of the volume; none for
/// a reading that is not a number.
// uses-cert: stamp GOLD E050-A939-E459-5C3E
std::optional<core::VolumeLevel> levelOf(double decibels)
{
    using Tenth = core::ddB::Scale;
    if (!std::isfinite(decibels)) {
        return std::nullopt;
    }
    const core::Level<core::ddB> read{static_cast<core::ddB::Rep>(
        std::lround(decibels * Tenth::den / Tenth::num))};
    const auto level = core::VolumeLevel::make(std::clamp(
        read, core::VolumeRange::kMin, core::VolumeRange::kMax));
    return level ? std::optional{*level} : std::nullopt;
}

}  // namespace

// uses-cert: stamp GOLD 2156-CEBC-C768-B066
WakeSoundView::WakeSoundView(const WakeSoundSources& sources) noexcept
    : sources_{sources}
{
}

// uses-cert: stamp GOLD 5E4F-F661-2113-1089
bool WakeSoundView::ready() const
{
    const dsp::DspSnapshot status = sources_.snapshot.latest();
    return status.state == dsp::DspState::Running && status.audio.has_value();
}

// uses-cert: stamp GOLD 836C-4C94-9929-CA3B
bool WakeSoundView::holds(svc::WakeHold reason) const
{
    return sources_.hold.reason() == gateReasonOf(reason)
        || toldApart(reason);
}

// uses-cert: stamp GOLD C80E-DD54-0F1B-9BDA
std::optional<core::VolumeLevel> WakeSoundView::volume() const
{
    const dsp::DspSnapshot status = sources_.snapshot.latest();
    if (status.state != dsp::DspState::Running || !status.audio) {
        return std::nullopt;
    }
    return levelOf(status.audio->volumeDb);
}

// uses-cert: stamp GOLD 0893-E696-E23F-F856
bool WakeSoundView::toldApart(svc::WakeHold reason) const
{
    switch (reason) {
    case svc::WakeHold::Ota:
        return sources_.update.inProgress();
    case svc::WakeHold::Restart:
        return sources_.restart.pending() == core::RestartPending::Yes;
    case svc::WakeHold::DspDownload:
        return downloading(sources_.snapshot.latest().state);
    default:
        return false;
    }
}

}  // namespace dsp_ports
