// uses-cert: stamp-file GOLD 1534-52F8-CE14-24FE
/// @file
/// The curve port before and after the radio exists.
#include "composition/late_antenna_curve.hpp"

namespace composition {
namespace {

/// What a call answers while no radio is attached.
constexpr auto kNoCurve = std::unexpected(api::JobFailure::Unavailable);

}  // namespace

// uses-cert: stamp GOLD F88B-CD3C-186A-00B5
void LateAntennaCurve::attach(api::IAntennaCurve& curve) noexcept
{
    curve_ = &curve;
}

std::expected<api::CurveJobView, api::JobFailure>
// uses-cert: stamp GOLD 8056-3903-E1CE-3B3D
LateAntennaCurve::snapshot() const
{
    if (curve_ == nullptr) {
        return kNoCurve;
    }
    return curve_->snapshot();
}

// uses-cert: stamp GOLD ED2F-3FEE-F5A0-61D3
std::expected<void, api::JobFailure> LateAntennaCurve::start(
    const api::CurveChannels& channels)
{
    if (curve_ == nullptr) {
        return kNoCurve;
    }
    return curve_->start(channels);
}

// uses-cert: stamp GOLD C580-FDED-39D8-16E1
std::expected<void, api::JobFailure> LateAntennaCurve::cancel()
{
    if (curve_ == nullptr) {
        return kNoCurve;
    }
    return curve_->cancel();
}

std::expected<api::VaractorInUseView, api::JobFailure>
// uses-cert: stamp GOLD 5955-6171-BCC3-AE2C
LateAntennaCurve::apply()
{
    if (curve_ == nullptr) {
        return kNoCurve;
    }
    return curve_->apply();
}

std::expected<api::VaractorInUseView, api::JobFailure>
// uses-cert: stamp GOLD F08F-4B96-2460-95CC
LateAntennaCurve::factory()
{
    if (curve_ == nullptr) {
        return kNoCurve;
    }
    return curve_->factory();
}

}  // namespace composition
