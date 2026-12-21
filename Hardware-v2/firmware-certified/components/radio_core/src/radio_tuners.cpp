// uses-cert: stamp-file GOLD 996D-C071-1614-462C
/// @file
/// The tuners of the service.

#include "radio/radio_tuners.hpp"

namespace radio {

// uses-cert: stamp GOLD 6455-B5FB-4C66-E703
RadioTuners::RadioTuners(SiTransport& transport,
                         const IBootStatus& boot,
                         StcWaiter& stc) noexcept
    : transport_(transport), boot_(boot), stc_(stc)
{
    forget();
}

// uses-cert: stamp GOLD A629-BC9A-6703-B996
void RadioTuners::forget() noexcept
{
    fm_.emplace(transport_, boot_, stc_);
    dab_.emplace(transport_, boot_, stc_);
}

// uses-cert: stamp GOLD 1E95-A266-33E1-3E16
void RadioTuners::addReadings(RadioHealth& readings) const noexcept
{
    readings.fm = fm_->signal();
    readings.dab = dab_->signal();
}

}  // namespace radio
