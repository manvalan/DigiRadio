// uses-cert: stamp-file GOLD 107D-0924-A139-9D76
/// @file
/// The tuner port the routes are built over before the start builds the
/// radio.
#pragma once

#include <expected>
#include <vector>

#include "api/tuner_control.hpp"

namespace composition {

/// Stands for the tuner until the start builds the radio, which reads the
/// NVS and the EEPROM and so cannot exist with the board. Before attach()
/// every call answers Unavailable and touches nothing; after it, every call
/// goes to the tuner.
// uses-cert: stamp GOLD FAFB-A3BC-9500-E059
class LateTunerControl final : public api::ITunerControl {
public:
    /// Sends every later call to the tuner; it must outlive this port.
    void attach(api::ITunerControl& tuner) noexcept;

    /// The tuner's answer, Unavailable without one.
    [[nodiscard]] std::expected<api::TunerStatusView, api::PortFailure>
    status() const override;

    /// The tuner's answer, Unavailable without one.
    [[nodiscard]] std::expected<api::TunerStatusView, api::PortFailure> tune(
        const api::TuneRequest& request) override;

    /// The tuner's answer, Unavailable without one.
    [[nodiscard]] std::expected<void, api::PortFailure> play(
        const api::PlayRequest& request) override;

    /// The tuner's answer, Unavailable without one.
    [[nodiscard]] std::expected<core::Frequency<core::kHz>, api::PortFailure>
    seek(api::SeekDirection direction,
         core::Delay<core::ms> deadline) override;

    /// The tuner's answer, Unavailable without one.
    [[nodiscard]] std::expected<std::vector<api::DabServiceView>,
                                api::PortFailure>
    services() const override;

private:
    api::ITunerControl* tuner_ = nullptr;
};

}  // namespace composition
