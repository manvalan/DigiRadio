// uses-cert: stamp-file GOLD 0759-BE03-0D8D-30FF
/// @file
/// What the Bluetooth task does each period.

#include "bt_api/bt_task_body.hpp"

namespace bt_api {

// uses-cert: stamp GOLD E7C2-E4C8-8A44-A033
BtTaskBody::BtTaskBody(core::IPeriodic& service,
                       core::IPeriodic& reconnect) noexcept
    : service_(service), reconnect_(reconnect)
{
}

// uses-cert: stamp GOLD AD79-C330-5CDA-0C1A
void BtTaskBody::tick(core::Instant<core::ms> now)
{
    service_.tick(now);
    reconnect_.tick(now);
}

}  // namespace bt_api
