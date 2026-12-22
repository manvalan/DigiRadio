// uses-cert: stamp-file GOLD 4950-8424-BA67-80B8
/// @file
/// Puts the DSP back however the test ends.
#pragma once

#include "atest/ports.hpp"
#include "atest/report.hpp"

namespace atest {

/// Restores the test signal, the volume and the output mute when it goes out
/// of scope, and says how it went. The signal goes first and is tried again;
/// while it cannot be put back the speaker is muted and the DSP program is
/// downloaded again, once. Without the analog supply nothing is reloaded:
/// the chip does it by itself at the next power-up.
// uses-cert: stamp GOLD CDAE-6CA2-0ACE-2E3B
class RestoreGuard {
public:
    /// Everything must outlive the guard.
    // uses-cert: stamp GOLD D1A7-37D0-FE56-2E80
    RestoreGuard(const AudioTestPorts& ports,
        const dsp::DspRestorePoint& point, Restore& outcome) noexcept
        : ports_(ports), point_(point), outcome_(outcome) {}

    /// Restores.
    ~RestoreGuard();

    RestoreGuard(const RestoreGuard&) = delete;
    RestoreGuard& operator=(const RestoreGuard&) = delete;

private:
    const AudioTestPorts& ports_;
    dsp::DspRestorePoint point_;
    Restore& outcome_;
};

}  // namespace atest
