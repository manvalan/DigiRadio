// uses-cert: stamp-file GOLD 82E6-DD4A-EFDB-8937
/// @file
/// The tuner port before and after the radio exists.
#include "composition/late_tuner_control.hpp"

namespace composition {
namespace {

/// What a call answers while no tuner is attached.
constexpr auto kNoTuner = std::unexpected(api::PortFailure::Unavailable);

}  // namespace

// uses-cert: stamp GOLD 20A1-89C2-EB7B-633D
void LateTunerControl::attach(api::ITunerControl& tuner) noexcept
{
    tuner_ = &tuner;
}

std::expected<api::TunerStatusView, api::PortFailure>
// uses-cert: stamp GOLD 9CB9-2EEF-31A9-591A
LateTunerControl::status() const
{
    if (tuner_ == nullptr) {
        return kNoTuner;
    }
    return tuner_->status();
}

// uses-cert: stamp GOLD 9BD9-DFE1-BA55-D716
std::expected<api::TunerStatusView, api::PortFailure> LateTunerControl::tune(
    const api::TuneRequest& request)
{
    if (tuner_ == nullptr) {
        return kNoTuner;
    }
    return tuner_->tune(request);
}

// uses-cert: stamp GOLD CB2C-C174-ED62-7AC2
std::expected<void, api::PortFailure> LateTunerControl::play(
    const api::PlayRequest& request)
{
    if (tuner_ == nullptr) {
        return kNoTuner;
    }
    return tuner_->play(request);
}

std::expected<core::Frequency<core::kHz>, api::PortFailure>
// uses-cert: stamp GOLD CC2C-969E-2119-C88E
LateTunerControl::seek(api::SeekDirection direction,
                       core::Delay<core::ms> deadline)
{
    if (tuner_ == nullptr) {
        return kNoTuner;
    }
    return tuner_->seek(direction, deadline);
}

std::expected<std::vector<api::DabServiceView>, api::PortFailure>
// uses-cert: stamp GOLD 9B58-3CE2-E6F2-EA5C
LateTunerControl::services() const
{
    if (tuner_ == nullptr) {
        return kNoTuner;
    }
    return tuner_->services();
}

}  // namespace composition
