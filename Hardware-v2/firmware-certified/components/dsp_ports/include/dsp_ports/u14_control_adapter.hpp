// uses-cert: stamp-file GOLD 72A9-97F3-8C8E-2641
/// @file
/// The EEPROM check of the HTTP layer over the U14 service.
#pragma once

#include <expected>

#include "api/u14_control.hpp"
#include "dsp/u14_service.hpp"

namespace dsp_ports {

/// Shows the report of the service and hands it the person's command. It
/// never touches the bus, so any task may call it.
// uses-cert: stamp GOLD C7FE-4C62-5700-7258
class U14ControlAdapter final : public api::IU14Control {
public:
    /// The service must outlive the adapter.
    // uses-cert: stamp GOLD A7E9-658E-874E-B11E
    explicit U14ControlAdapter(dsp::U14Service& service) noexcept
        : service_(service) {}

    /// The report of the service; it never fails.
    [[nodiscard]] std::expected<api::U14View, api::PortFailure>
    status() const override;

    /// AnalogOff without the supply; Rejected during an update, with the
    /// bridge open, with a read going on or for a command not over HTTP.
    [[nodiscard]] std::expected<void, api::PortFailure> read(
        const platform::ExplicitCommand& command) override;

private:
    dsp::U14Service& service_;
};

}  // namespace dsp_ports
