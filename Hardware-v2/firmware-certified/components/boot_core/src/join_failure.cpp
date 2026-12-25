// uses-cert: stamp-file GOLD D94F-B860-EBC5-4409
/// @file
/// The kinds of the reasons of the driver.

#include "boot/join_failure.hpp"
#include "boot/join_failure_constants.hpp"

namespace boot {

// uses-cert: stamp GOLD CCA2-21D6-C7B0-5D8A
JoinFailureCause causeOf(std::uint8_t reason) noexcept
{
    switch (reason) {
    case kReasonMicFailure:
    case kReasonFourWayTimeout:
    case kReasonAuthFail:
    case kReasonHandshakeTimeout:
        return JoinFailureCause::Authentication;
    case kReasonNoApFound:
        return JoinFailureCause::NoNetwork;
    default:
        return JoinFailureCause::Other;
    }
}

// uses-cert: stamp GOLD 6635-E03A-E781-A0E4
void JoinFailureLatch::note(std::uint8_t reason) noexcept
{
    if (cause_.load() != JoinFailureCause::Authentication) {
        cause_.store(causeOf(reason));
    }
}

// uses-cert: stamp GOLD DE43-830E-39C1-18AC
void JoinFailureLatch::clear() noexcept
{
    cause_.store(JoinFailureCause::None);
}

// uses-cert: stamp GOLD D399-124C-35D0-644A
JoinFailureCause JoinFailureLatch::cause() const noexcept
{
    return cause_.load();
}

}  // namespace boot
