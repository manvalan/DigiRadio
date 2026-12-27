// uses-cert: stamp-file GOLD 641E-EB9F-9E03-73E6
/// @file
/// The wait for a settled service list.

#include "radio/service_list_settle.hpp"

#include "radio/scan_constants.hpp"

namespace radio {

namespace {

/// The sign of the list the chip holds; that of an empty one without.
// uses-cert: stamp GOLD 07B6-0031-6192-415E
ListSign signOf(const std::optional<ServiceList>& list) noexcept
{
    ListSign sign{};
    if (!list) {
        return sign;
    }
    for (const DabService& service : list->services()) {
        ++sign.count;
        sign.idSum += service.serviceId.value();
    }
    return sign;
}

}  // namespace

// uses-cert: stamp GOLD A51D-7C77-5837-9D2B
ServiceListSettle::ServiceListSettle(core::Instant<core::ms> start) noexcept
    : start_(start), since_(start)
{
}

// uses-cert: stamp GOLD 5837-7A94-FDE0-8DF2
void ServiceListSettle::note(const std::optional<ServiceList>& list,
                             core::Instant<core::ms> now) noexcept
{
    const ListSign sign = signOf(list);
    if (sign != sign_) {
        sign_ = sign;
        since_ = now;
    }
}

// uses-cert: stamp GOLD 99DF-ACA2-B2DA-93F5
ListWait ServiceListSettle::verdict(core::Instant<core::ms> now) const noexcept
{
    if (sign_.count > 0 && now - since_ >= kServiceListSettle) {
        return ListWait::Settled;
    }
    if (now - start_ >= kServiceListWait) {
        return ListWait::TimedOut;
    }
    return ListWait::Waiting;
}

}  // namespace radio
