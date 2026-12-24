// uses-cert: stamp-file GOLD AE5F-9FE3-B4E2-BDB0
/// @file
/// The tuner port before and after the radio exists.
#include "composition/late_tuner_control.hpp"

namespace composition {
namespace {

/// What a call answers while no tuner is attached.
constexpr auto kNoTuner = std::unexpected(api::PortFailure::Unavailable);

}  // namespace

// uses-cert: stamp GOLD 65DA-3836-3BBE-5A61
void LateTunerControl::attach(api::ITunerControl& tuner) noexcept
{
    tuner_ = &tuner;
}

std::expected<api::TunerStatusView, api::PortFailure>
// uses-cert: stamp GOLD 05AD-DC4D-E100-98AD
LateTunerControl::status() const
{
    if (tuner_ == nullptr) {
        return kNoTuner;
    }
    return tuner_->status();
}

// uses-cert: stamp GOLD FB37-B047-5284-83FA
std::expected<api::TunerStatusView, api::PortFailure> LateTunerControl::tune(
    const api::TuneRequest& request)
{
    if (tuner_ == nullptr) {
        return kNoTuner;
    }
    return tuner_->tune(request);
}

// uses-cert: stamp GOLD 283D-FE9F-B188-51DE
std::expected<void, api::PortFailure> LateTunerControl::play(
    const api::PlayRequest& request)
{
    if (tuner_ == nullptr) {
        return kNoTuner;
    }
    return tuner_->play(request);
}

std::expected<core::Frequency<core::kHz>, api::PortFailure>
// uses-cert: stamp GOLD CC1D-64E3-FF45-9D20
LateTunerControl::seek(api::SeekDirection direction,
                       core::Delay<core::ms> deadline)
{
    if (tuner_ == nullptr) {
        return kNoTuner;
    }
    return tuner_->seek(direction, deadline);
}

std::expected<std::vector<api::DabServiceView>, api::PortFailure>
// uses-cert: stamp GOLD 7CAD-9304-96C4-37DA
LateTunerControl::services() const
{
    if (tuner_ == nullptr) {
        return kNoTuner;
    }
    return tuner_->services();
}

}  // namespace composition
