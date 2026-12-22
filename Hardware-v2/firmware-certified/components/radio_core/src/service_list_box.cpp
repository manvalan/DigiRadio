// uses-cert: stamp-file GOLD 3FA3-C3BB-3CBB-DD45
/// @file
/// The published list of services.

#include "radio/service_list_box.hpp"

namespace radio {

// uses-cert: stamp GOLD 13A5-F604-2AF1-22D5
void ServiceListBox::publish(const std::optional<ServiceList>& list)
{
    const std::lock_guard lock(mutex_);
    list_ = list;
}

// uses-cert: stamp GOLD 879E-673E-8624-D676
std::optional<ServiceList> ServiceListBox::catalog() const
{
    const std::lock_guard lock(mutex_);
    return list_;
}

}  // namespace radio
