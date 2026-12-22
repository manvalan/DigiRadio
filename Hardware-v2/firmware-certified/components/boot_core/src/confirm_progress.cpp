// uses-cert: stamp-file GOLD ED52-EFF6-4134-38D2
/// @file
/// Stage of the confirmation: the image state first, then the readiness.

#include "boot/confirm_progress.hpp"

namespace boot {

// uses-cert: stamp GOLD A419-C60C-0F2C-6351
ConfirmProgress::ConfirmProgress(const IBootStateQuery& image) noexcept
    : image_(image)
{
}

// uses-cert: stamp GOLD 4556-8237-738D-B1EF
std::unique_lock<std::mutex> ConfirmProgress::hold()
{
    return std::unique_lock<std::mutex>{mutex_};
}

// uses-cert: stamp GOLD D24E-435F-871F-E317
void ConfirmProgress::publish(ConfirmReadiness readiness) noexcept
{
    readiness_ = readiness;
}

// uses-cert: stamp GOLD 1560-F89D-A366-EF48
ConfirmStage ConfirmProgress::stage() const noexcept
{
    if (image_.runningState() == BootImageState::Valid) {
        return ConfirmStage::Confirmed;
    }
    return readiness_ == ConfirmReadiness::Ready ? ConfirmStage::Ready
                                                 : ConfirmStage::NotReady;
}

}  // namespace boot
