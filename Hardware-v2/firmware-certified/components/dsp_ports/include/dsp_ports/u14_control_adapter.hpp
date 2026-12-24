// uses-cert: stamp-file GOLD 989B-860E-3787-C9E5
/// @file
/// The EEPROM check of the HTTP layer over the U14 service.
#pragma once

#include <expected>

#include "api/u14_control.hpp"
#include "dsp/u14_service.hpp"

namespace dsp_ports {

/// Shows the report of the service and hands it the person's command. It
/// never touches the bus, so any task may call it.
// uses-cert: stamp GOLD 700B-F8EA-E2AB-DBE0
class U14ControlAdapter final : public api::IU14Control {
public:
    /// The service must outlive the adapter.
    // uses-cert: stamp GOLD 5733-5AA3-549E-6367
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
