// uses-cert: stamp-file GOLD 37B8-A509-8B12-4D40
/// @file
/// Delay of the retries of the application server.

#include "boot/app_server_retry.hpp"

#include "boot/stack_retry_constants.hpp"

namespace boot {

// uses-cert: stamp GOLD 7F15-2110-D3B3-7083
AppServerRetry::AppServerRetry(INetworkUpStart& networkUp,
                               const NetworkStackStatusCell& status) noexcept
    : networkUp_(networkUp), status_(status)
{
}

// uses-cert: stamp GOLD 0A17-D955-AA98-6907
void AppServerRetry::retry(core::Instant<core::ms> now)
{
    if (status_.appServer() != AppServerStatus::Failed) {
        next_.reset();
        return;
    }
    if (!next_) {
        next_ = now + kStackRetryFirst;
    }
    if (now < *next_) {
        return;
    }
    next_.reset();
    networkUp_.start(SetupAccess::Allowed);
}

}  // namespace boot
