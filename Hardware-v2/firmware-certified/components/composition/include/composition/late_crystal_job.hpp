// uses-cert: stamp-file GOLD 3480-C13A-3142-A86B
/// @file
/// The crystal job port the routes are built over before the start builds
/// the radio.
#pragma once

#include <expected>

#include "api/crystal_job.hpp"

namespace composition {

/// Stands for the crystal job until the start builds the radio, as
/// LateAntennaCurve does for the curve. Before attach() every call answers
/// Unavailable and touches nothing; after it, every call goes to the job.
// uses-cert: stamp GOLD 8946-9E30-9AAC-7A07
class LateCrystalJob final : public api::ICrystalJob {
public:
    /// Sends every later call to the job; it must outlive this port.
    void attach(api::ICrystalJob& job) noexcept;

    /// The radio's answer, Unavailable without one.
    [[nodiscard]] std::expected<api::CrystalJobView, api::JobFailure>
    snapshot() const override;

    /// The radio's answer, Unavailable without one.
    [[nodiscard]] std::expected<void, api::JobFailure> start(
        const api::CrystalJobRequest& request) override;

    /// The radio's answer, Unavailable without one.
    [[nodiscard]] std::expected<void, api::JobFailure> cancel() override;

    /// The radio's answer, Unavailable without one.
    [[nodiscard]] std::expected<api::CrystalInUseView, api::JobFailure>
    factory() override;

private:
    api::ICrystalJob* job_ = nullptr;
};

}  // namespace composition
