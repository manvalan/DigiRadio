// uses-cert: stamp-file GOLD 707F-1CEE-8D04-210F
/// @file
/// The published list of services.

#include "radio/service_list_box.hpp"

namespace radio {

// uses-cert: stamp GOLD 870A-666F-8C73-A5A5
void ServiceListBox::publish(const std::optional<ServiceList>& list)
{
    const std::lock_guard lock(mutex_);
    list_ = list;
}

// uses-cert: stamp GOLD 5190-8B45-1C05-1301
std::optional<ServiceList> ServiceListBox::catalog() const
{
    const std::lock_guard lock(mutex_);
    return list_;
}

}  // namespace radio
