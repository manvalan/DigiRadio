// uses-cert: stamp-file GOLD 066F-CD38-E39A-4250
/// @file
/// The tuners of the service.

#include "radio/radio_tuners.hpp"

#include <algorithm>
#include <span>

namespace radio {

namespace {

/// Whether the list has that component of that service.
// uses-cert: stamp GOLD EE3F-56F3-5C36-1220
bool isListed(const ServiceList& list, const DabServiceRef& wanted)
{
    return std::ranges::any_of(list.services(), [&](const DabService& each) {
        const auto ids =
            std::span(each.componentIds).first(each.componentCount);
        return each.serviceId == wanted.serviceId &&
               std::ranges::find(ids, wanted.componentId) != ids.end();
    });
}

}  // namespace

// uses-cert: stamp GOLD 6C2A-902E-AAB8-2904
RadioTuners::RadioTuners(SiTransport& transport,
                         const IBootStatus& boot,
                         StcWaiter& stc) noexcept
    : transport_(transport), boot_(boot), stc_(stc)
{
    forget();
}

// uses-cert: stamp GOLD 6FCC-C2E1-5EDF-FE64
void RadioTuners::forget() noexcept
{
    fm_.emplace(transport_, boot_, stc_);
    dab_.emplace(transport_, boot_, stc_);
    playing_.reset();
}

// uses-cert: stamp GOLD EE52-709E-72C8-079C
FmTuner& RadioTuners::fm() noexcept
{
    return *fm_;
}

// uses-cert: stamp GOLD B1BE-CE1A-013C-2589
DabTuner& RadioTuners::dab() noexcept
{
    return *dab_;
}

// uses-cert: stamp GOLD C156-E6F3-9713-7482
RadioStatus RadioTuners::tuneDab(DabChannel channel)
{
    playing_.reset();
    return dab_->tune(channel);
}

// uses-cert: stamp GOLD 9CEB-41D7-A23E-08CC
RadioStatus RadioTuners::startService(const DabServiceRef& service)
{
    const auto list = dab_->serviceList();
    if (!list) {
        return std::unexpected(RadioError::NotReady);
    }
    if (!isListed(*list, service)) {
        return std::unexpected(RadioError::UnknownService);
    }
    return stopService()
        .and_then([&] { return dab_->startService(service); })
        .transform([&] { playing_ = service; });
}

// uses-cert: stamp GOLD 3B47-3E72-5183-1CFC
RadioStatus RadioTuners::stopService()
{
    if (!playing_) {
        return {};
    }
    return dab_->stopService(*playing_).transform([&] { playing_.reset(); });
}

// uses-cert: stamp GOLD 2619-3FE8-D03B-B8E0
std::optional<ServiceList> RadioTuners::services() const noexcept
{
    return dab_->serviceList();
}

// uses-cert: stamp GOLD 6C72-F2E9-4526-1A53
void RadioTuners::addReadings(RadioHealth& readings) const noexcept
{
    readings.fm = fm_->signal();
    readings.dab = dab_->signal();
}

}  // namespace radio
