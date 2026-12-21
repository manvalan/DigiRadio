// uses-cert: stamp-file GOLD F210-4561-A7BB-7BB4
/// @file
/// Forwarding of the boot path waits to the delay seam.

#include "boot_shell/delay_adapter.hpp"

namespace boot_shell {

/// Keeps the seam to wait through.
// uses-cert: stamp GOLD 5E10-2B51-5363-5D9A
DelayAdapter::DelayAdapter(IEspDelayApi& seam) noexcept : seam_(seam) {}

/// Waits through the seam, unchanged: the caller chooses the period.
// uses-cert: stamp GOLD 0643-2689-FB77-C325
void DelayAdapter::waitMs(std::uint32_t milliseconds)
{
    seam_.delayMs(milliseconds);
}

}  // namespace boot_shell
