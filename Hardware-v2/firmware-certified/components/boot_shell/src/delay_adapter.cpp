// uses-cert: stamp-file GOLD EEBD-7F8F-8873-3D3C
/// @file
/// Forwarding of the boot path waits to the delay seam.

#include "boot_shell/delay_adapter.hpp"

namespace boot_shell {

/// Keeps the seam to wait through.
// uses-cert: stamp GOLD 229A-AE34-07EE-ECF8
DelayAdapter::DelayAdapter(IEspDelayApi& seam) noexcept : seam_(seam) {}

/// Waits through the seam, unchanged: the caller chooses the period.
// uses-cert: stamp GOLD 2EDB-A6B1-2711-76EF
void DelayAdapter::wait(core::Delay<core::ms> duration)
{
    seam_.delay(duration);
}

}  // namespace boot_shell
