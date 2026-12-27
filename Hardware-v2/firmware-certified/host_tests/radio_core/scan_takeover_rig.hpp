// uses-cert: stamp-file GOLD 3E75-5774-C474-A9A5
/// @file
/// A full FM scan under way, and the commands that may reach the radio
/// during it (table of the commands in scansione-completa-correzione.md).
#pragma once

#include <cstdint>

#include "scan_service_rig.hpp"

namespace radio_test {

/// An FM tune of this frequency, in kHz.
// uses-cert: stamp GOLD 328D-020F-DAEB-0C20
inline radio::RadioCommand fmTuneAt(std::int32_t khz)
{
    return radio::command::TuneFm{
        *radio::FmFrequency::make(core::Frequency<core::kHz>{khz})};
}

/// The tune a person asks: play, preset or tune of the app.
// uses-cert: stamp GOLD 5715-FEEE-0831-4BD8
inline radio::RadioCommand personTune()
{
    return fmTuneAt(kMidStationKhz);
}

/// The tune PlaybackResume asks by itself at a power-on of the analog
/// side (tuneAhead, restoreStation), to the saved station. Today it is the
/// same TuneFm a person sends: the command says nothing of who sends it.
/// K7 marks it with TuneOrigin::Resume here.
// uses-cert: stamp GOLD D461-B7E3-BF6A-4285
inline radio::RadioCommand resumeTune()
{
    return fmTuneAt(kHighStationKhz);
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
