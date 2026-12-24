// uses-cert: stamp-file GOLD 0E80-6EC1-437F-356B
/// @file
/// Time limit of one boot.

#include "radio/boot_deadline.hpp"

#include "radio/transport_constants.hpp"

namespace radio {

// uses-cert: stamp GOLD A47E-A541-0B6E-CC01
BootDeadline::BootDeadline(const core::IMonotonicClock& clock) noexcept
    : clock_(clock), start_(clock.now())
{
}

// uses-cert: stamp GOLD 0484-3A78-A2E5-52CC
core::Delay<core::ms> BootDeadline::elapsed() const
{
    return clock_.now() - start_;
}

// uses-cert: stamp GOLD BD16-86B2-B540-F8A7
RadioStatus BootDeadline::inTime() const
{
    if (elapsed() > kBootTimeout) {
        return std::unexpected(RadioError::Timeout);
    }
    return {};
}

}  // namespace radio
