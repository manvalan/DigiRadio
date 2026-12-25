// uses-cert: stamp-file GOLD D8E6-5AED-6ACA-2E08
/// @file
/// The times of the installer.

#include "recovery/install_timer.hpp"

#include "recovery/recovery_constants.hpp"

namespace recovery {

// uses-cert: stamp GOLD D522-D662-7FC0-16D2
void InstallTimer::start() noexcept
{
    deadline_ = clock_->now() + kInstallDeadline;
}

// uses-cert: stamp GOLD BD84-1C37-6386-24F0
void InstallTimer::retryAfter(core::Delay<core::ms> wait) noexcept
{
    retryAt_ = clock_->now() + wait;
}

// uses-cert: stamp GOLD 342D-742C-7EB3-6E15
bool InstallTimer::waiting() const noexcept
{
    return retryAt_ && clock_->now() < *retryAt_;
}

// uses-cert: stamp GOLD 1D65-7156-2EB8-A045
bool InstallTimer::expired() const noexcept
{
    return deadline_ && !(clock_->now() < *deadline_);
}

}  // namespace recovery
