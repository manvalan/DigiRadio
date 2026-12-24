// uses-cert: stamp-file GOLD C3E5-367A-8DA8-0A29
/// @file
/// Range check of the seconds of the SNTP client.

#include "svc_shell/sntp_delivery.hpp"

#include "svc/clock_constants.hpp"

namespace svc_shell {

// uses-cert: stamp GOLD 9835-F926-A925-744C
void deliverSntpSeconds(std::int64_t seconds, ISntpListener& listener)
{
    const svc::UtcTime utc{core::Delay<core::s>{seconds}};
    if (seconds < 0 || svc::kMaxPlausibleUtc < utc) {
        listener.onInvalidTime();
        return;
    }
    listener.onTime(utc);
}

}  // namespace svc_shell
