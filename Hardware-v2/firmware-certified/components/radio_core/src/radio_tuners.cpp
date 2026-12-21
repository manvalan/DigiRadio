// uses-cert: stamp-file GOLD A408-C3C4-D2F2-683E
/// @file
/// The tuners of the service.

#include "radio/radio_tuners.hpp"

namespace radio {

// uses-cert: stamp GOLD D8C0-2454-F02A-789F
RadioTuners::RadioTuners(SiTransport& transport,
                         const IBootStatus& boot,
                         StcWaiter& stc) noexcept
    : transport_(transport), boot_(boot), stc_(stc)
{
    forget();
}

// uses-cert: stamp GOLD 151B-34C8-1F77-15E2
void RadioTuners::forget() noexcept
{
    fm_.emplace(transport_, boot_, stc_);
    dab_.emplace(transport_, boot_, stc_);
}

// uses-cert: stamp GOLD 38AD-3706-C984-7307
FmTuner& RadioTuners::fm() noexcept
{
    return *fm_;
}

// uses-cert: stamp GOLD B730-E1B3-C9F1-B5D2
DabTuner& RadioTuners::dab() noexcept
{
    return *dab_;
}

// uses-cert: stamp GOLD A845-F0DE-A15B-AF6D
void RadioTuners::addReadings(RadioHealth& readings) const noexcept
{
    readings.fm = fm_->signal();
    readings.dab = dab_->signal();
}

}  // namespace radio
