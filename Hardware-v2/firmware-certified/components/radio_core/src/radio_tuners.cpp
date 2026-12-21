// uses-cert: stamp-file GOLD 9173-6A2F-63B6-0DD6
/// @file
/// The tuners of the service.

#include "radio/radio_tuners.hpp"

namespace radio {

// uses-cert: stamp GOLD B2B8-4392-AE4B-A5BF
RadioTuners::RadioTuners(SiTransport& transport,
                         const IBootStatus& boot,
                         StcWaiter& stc) noexcept
    : transport_(transport), boot_(boot), stc_(stc)
{
    forget();
}

// uses-cert: stamp GOLD 6F2B-C478-DB1B-7042
void RadioTuners::forget() noexcept
{
    fm_.emplace(transport_, boot_, stc_);
    dab_.emplace(transport_, boot_, stc_);
}

// uses-cert: stamp GOLD F675-BCA8-0C15-F3B1
FmTuner& RadioTuners::fm() noexcept
{
    return *fm_;
}

// uses-cert: stamp GOLD 2C5C-DF40-F837-A075
void RadioTuners::addReadings(RadioHealth& readings) const noexcept
{
    readings.fm = fm_->signal();
    readings.dab = dab_->signal();
}

}  // namespace radio
