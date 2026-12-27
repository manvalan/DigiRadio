// uses-cert: stamp-file GOLD BDF2-C469-0617-95C3
/// @file
/// The signal port the routes are built over before the start builds the
/// radio.
#pragma once

#include <expected>

#include "api/signal_meter.hpp"

namespace composition {

/// Stands for the signal meter of the tuner until the start builds the
/// radio, as LateRadioScan does for the scans. Before attach() a reading
/// answers Unavailable and touches nothing; after it, it goes to the meter.
// uses-cert: stamp GOLD 2AA4-A56F-8030-D6FD
class LateSignalMeter final : public api::ISignalMeter {
public:
    /// Sends every later reading to the meter; it must outlive this port.
    void attach(const api::ISignalMeter& meter) noexcept;

    /// The meter's reading, Unavailable without one.
    [[nodiscard]] std::expected<api::SignalQualityView, api::PortFailure>
    quality() const override;

private:
    const api::ISignalMeter* meter_ = nullptr;
};

}  // namespace composition
