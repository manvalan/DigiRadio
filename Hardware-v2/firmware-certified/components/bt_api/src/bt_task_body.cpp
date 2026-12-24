// uses-cert: stamp-file GOLD F477-4EB1-B8A6-514B
/// @file
/// What the Bluetooth task does each period.

#include "bt_api/bt_task_body.hpp"

namespace bt_api {

// uses-cert: stamp GOLD CB69-5A81-5ADB-EE35
BtTaskBody::BtTaskBody(core::IPeriodic& service,
                       core::IPeriodic& reconnect) noexcept
    : service_(service), reconnect_(reconnect)
{
}

// uses-cert: stamp GOLD 6B25-87E4-050B-5585
void BtTaskBody::tick(core::Instant<core::ms> now)
{
    service_.tick(now);
    reconnect_.tick(now);
}

}  // namespace bt_api
