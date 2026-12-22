// uses-cert: stamp-file GOLD A82F-56E4-54C1-496E
/// @file
/// Puts the DSP back however the test ends.
#pragma once

#include "atest/ports.hpp"
#include "atest/report.hpp"

namespace atest {

/// Restores the test signal, the volume and the output mute when it goes out
/// of scope, and says whether all three were restored. The signal goes
/// first: while a tone cannot be stopped, the volume is left low.
// uses-cert: stamp GOLD 035F-458E-4908-1869
class RestoreGuard {
public:
    /// Everything must outlive the guard.
    // uses-cert: stamp GOLD 863D-2BA8-FBA1-36C8
    RestoreGuard(const Bench& bench, const dsp::DspRestorePoint& point,
        Restore& outcome) noexcept
        : bench_(bench), point_(point), outcome_(outcome) {}

    /// Restores.
    ~RestoreGuard();

    RestoreGuard(const RestoreGuard&) = delete;
    RestoreGuard& operator=(const RestoreGuard&) = delete;

private:
    const Bench& bench_;
    dsp::DspRestorePoint point_;
    Restore& outcome_;
};

}  // namespace atest
