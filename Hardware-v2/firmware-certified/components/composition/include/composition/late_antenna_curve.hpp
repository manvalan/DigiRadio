// uses-cert: stamp-file GOLD E2DE-0390-F85B-189B
/// @file
/// The curve port the routes are built over before the start builds the
/// radio.
#pragma once

#include <expected>

#include "api/antenna_curve.hpp"

namespace composition {

/// Stands for the curve of the antenna until the start builds the radio, as
/// LateRadioScan does for the scans. Before attach() every call answers
/// Unavailable and touches nothing; after it, every call goes to the curve.
// uses-cert: stamp GOLD 802D-691C-300D-4A28
class LateAntennaCurve final : public api::IAntennaCurve {
public:
    /// Sends every later call to the curve; it must outlive this port.
    void attach(api::IAntennaCurve& curve) noexcept;

    /// The radio's answer, Unavailable without one.
    [[nodiscard]] std::expected<api::CurveJobView, api::JobFailure>
    snapshot() const override;

    /// The radio's answer, Unavailable without one.
    [[nodiscard]] std::expected<void, api::JobFailure> start(
        const api::CurveChannels& channels) override;

    /// The radio's answer, Unavailable without one.
    [[nodiscard]] std::expected<void, api::JobFailure> cancel() override;

    /// The radio's answer, Unavailable without one.
    [[nodiscard]] std::expected<api::VaractorInUseView, api::JobFailure>
    apply() override;

    /// The radio's answer, Unavailable without one.
    [[nodiscard]] std::expected<api::VaractorInUseView, api::JobFailure>
    factory() override;

private:
    api::IAntennaCurve* curve_ = nullptr;
};

}  // namespace composition
