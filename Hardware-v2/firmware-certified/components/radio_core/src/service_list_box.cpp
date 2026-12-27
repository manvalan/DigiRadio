// uses-cert: stamp-file GOLD 4772-891E-3B67-5DA7
/// @file
/// The published list of services.

#include "radio/service_list_box.hpp"

namespace radio {

// uses-cert: stamp GOLD F2A8-649E-DBA3-00E9
void ServiceListBox::publish(const std::optional<ServiceList>& list)
{
    const std::lock_guard lock(mutex_);
    list_ = list;
}

// uses-cert: stamp GOLD 6F26-8402-1C0C-B983
std::optional<ServiceList> ServiceListBox::catalog() const
{
    const std::lock_guard lock(mutex_);
    return list_;
}

// uses-cert: stamp GOLD 284E-4125-508F-4ADA
bool ServiceListBox::hasServices() const
{
    const std::lock_guard lock(mutex_);
    return list_.has_value() && !list_->services().empty();
}

}  // namespace radio
