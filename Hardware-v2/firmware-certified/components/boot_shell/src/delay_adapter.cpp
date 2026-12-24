// uses-cert: stamp-file GOLD 6BD6-BCAE-A7E0-9769
/// @file
/// Forwarding of the boot path waits to the delay seam.

#include "boot_shell/delay_adapter.hpp"

namespace boot_shell {

/// Keeps the seam to wait through.
// uses-cert: stamp GOLD 2488-645F-D6E5-BF10
DelayAdapter::DelayAdapter(IEspDelayApi& seam) noexcept : seam_(seam) {}

/// Waits through the seam, unchanged: the caller chooses the period.
// uses-cert: stamp GOLD BCE2-B167-3561-63D6
void DelayAdapter::wait(core::Delay<core::ms> duration)
{
    seam_.delay(duration);
}

}  // namespace boot_shell
