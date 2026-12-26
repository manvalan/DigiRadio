// uses-cert: stamp-file GOLD 32D3-3788-04B7-BC0D
/// @file
/// The signal port before and after the radio exists.
#include "composition/late_signal_meter.hpp"

namespace composition {

// uses-cert: stamp GOLD E0AF-71B4-4880-B7B4
void LateSignalMeter::attach(const api::ISignalMeter& meter) noexcept
{
    meter_ = &meter;
}

std::expected<api::SignalQualityView, api::PortFailure>
// uses-cert: stamp GOLD FD08-FD06-313D-0CFB
LateSignalMeter::quality() const
{
    if (meter_ == nullptr) {
        return std::unexpected(api::PortFailure::Unavailable);
    }
    return meter_->quality();
}

}  // namespace composition
