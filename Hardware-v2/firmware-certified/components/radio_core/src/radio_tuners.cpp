// uses-cert: stamp-file GOLD A26E-EC93-EDA6-CB36
/// @file
/// The tuners of the service.

#include "radio/radio_tuners.hpp"

namespace radio {

// uses-cert: stamp GOLD DD83-310D-72B5-EF42
RadioTuners::RadioTuners(SiTransport& transport,
                         const IBootStatus& boot,
                         StcWaiter& stc) noexcept
    : transport_(transport), boot_(boot), stc_(stc)
{
    forget();
}

// uses-cert: stamp GOLD 8DFE-303E-1024-8C85
void RadioTuners::forget() noexcept
{
    fm_.emplace(transport_, boot_, stc_);
    dab_.emplace(transport_, boot_, stc_);
    playing_.reset();
}

// uses-cert: stamp GOLD 20D0-B66A-6AF0-06C8
FmTuner& RadioTuners::fm() noexcept
{
    return *fm_;
}

// uses-cert: stamp GOLD 9D19-EDFF-9872-2390
DabTuner& RadioTuners::dab() noexcept
{
    return *dab_;
}

// uses-cert: stamp GOLD 5E1B-5629-BC53-4ACB
RadioStatus RadioTuners::tuneDab(DabChannel channel)
{
    playing_.reset();
    return dab_->tune(channel);
}

// uses-cert: stamp GOLD 68FC-B270-8864-DA93
RadioStatus RadioTuners::startService(const DabServiceRef& service)
{
    if (!dab_->serviceList()) {
        return std::unexpected(RadioError::NotReady);
    }
    return dab_->startService(service).transform(
        [&] { playing_ = service; });
}

// uses-cert: stamp GOLD 2F43-7EFA-0E81-0C23
RadioStatus RadioTuners::stopService()
{
    if (!playing_) {
        return {};
    }
    return dab_->stopService(*playing_).transform([&] { playing_.reset(); });
}

// uses-cert: stamp GOLD 42C7-8F36-5449-CE67
std::optional<ServiceList> RadioTuners::services() const noexcept
{
    return dab_->serviceList();
}

// uses-cert: stamp GOLD 6C8A-8D61-8502-BB1A
void RadioTuners::addReadings(RadioHealth& readings) const noexcept
{
    readings.fm = fm_->signal();
    readings.dab = dab_->signal();
}

}  // namespace radio
