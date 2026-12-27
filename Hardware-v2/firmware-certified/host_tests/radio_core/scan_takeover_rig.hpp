// uses-cert: stamp-file GOLD 8C13-F4F6-417E-726E
/// @file
/// A full FM scan under way, and the commands that may reach the radio
/// during it (table of the commands in scansione-completa-correzione.md).
#pragma once

#include <cstdint>

#include "scan_service_rig.hpp"

namespace radio_test {

/// An FM tune of this frequency, in kHz, asked by origin.
// uses-cert: stamp GOLD EAC5-3A5D-60AA-B6E8
inline radio::RadioCommand fmTuneAt(std::int32_t khz,
                                    radio::TuneOrigin origin)
{
    return radio::command::TuneFm{
        *radio::FmFrequency::make(core::Frequency<core::kHz>{khz}), origin};
}

/// The tune a person asks: play, preset or tune of the app.
// uses-cert: stamp GOLD AF87-A035-459B-C01F
inline radio::RadioCommand personTune()
{
    return fmTuneAt(kMidStationKhz, radio::TuneOrigin::Person);
}

/// The tune PlaybackResume asks by itself at a power-on of the analog
/// side (tuneAhead, restoreStation), to the saved station.
// uses-cert: stamp GOLD 4A0A-2FC2-17BA-A89B
inline radio::RadioCommand resumeTune()
{
    return fmTuneAt(kHighStationKhz, radio::TuneOrigin::Resume);
}

/// Three stations, and a full FM scan that has taken its first turn.
// uses-cert: stamp GOLD D628-187B-35F7-1492
struct TakeoverRig : ScanServiceRig {
    /// Starts the scan.
    // uses-cert: stamp GOLD 83DA-77F6-F997-B034
    TakeoverRig()
    {
        band.air(kLowStation);
        band.air(kMidStation);
        band.air(kHighStation);
        static_cast<void>(start({.kind = radio::ScanKind::Full}));
        static_cast<void>(give(radio::command::AdvanceScan{}));
    }

    /// Whether the scan still runs.
    // uses-cert: stamp GOLD B4A8-F425-0B93-83CF
    [[nodiscard]] bool isScanning() const
    {
        return base.service.scanActivity() == radio::ScanActivity::Running;
    }

    /// Hands over the command; whether it ended the scan as a failure.
    // uses-cert: stamp GOLD 9D35-EF0F-1033-1ED2
    [[nodiscard]] bool endsTheScan(const radio::RadioCommand& command)
    {
        static_cast<void>(give(command));
        return !isScanning() &&
               report().state == radio::ScanState::Failed;
    }
};

}  // namespace radio_test
