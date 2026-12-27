// uses-cert: stamp-file GOLD 707F-1CEE-8D04-210F
/// @file
/// The published list of services.

#include "radio/service_list_box.hpp"

namespace radio {

// uses-cert: stamp GOLD 07D2-ADF0-BCD9-4428
void ServiceListBox::publish(const std::optional<ServiceList>& list)
{
    const std::lock_guard lock(mutex_);
    list_ = list;
}

// uses-cert: stamp GOLD 806F-C1D6-7670-B0C2
std::optional<ServiceList> ServiceListBox::catalog() const
{
    const std::lock_guard lock(mutex_);
    return list_;
}

}  // namespace radio
