// uses-cert: stamp-file GOLD E3A5-2D96-7B33-C36D
/// @file
/// Stage of the confirmation: the image state first, then the readiness.

#include "boot/confirm_progress.hpp"

#include <cstddef>
#include <limits>

#include "boot/boot_constants.hpp"
#include "boot/json_constants.hpp"

namespace boot {

// uses-cert: stamp GOLD A769-70E5-1AC1-168C
ConfirmProgress::ConfirmProgress(const IBootStateQuery& image) noexcept
    : image_(image)
{
}

// uses-cert: stamp GOLD 1C67-BD66-D2D7-49D8
std::unique_lock<std::mutex> ConfirmProgress::hold()
{
    return std::unique_lock<std::mutex>{mutex_};
}

// uses-cert: stamp GOLD F368-0F59-7A3B-844A
void ConfirmProgress::publish(ConfirmReadiness readiness) noexcept
{
    readiness_ = readiness;
}

// uses-cert: stamp GOLD 67B8-9512-C366-36A8
void ConfirmProgress::publishChecks(const SelfTestReport& report) noexcept
{
    static_assert(kCheckCount <= std::numeric_limits<std::uint32_t>::digits,
                  "one bit for each check");
    std::uint32_t passed = 0;
    for (std::size_t check = 0; check < kCheckCount; ++check) {
        if (report.result(static_cast<CheckId>(check)) ==
            CheckResult::Passed) {
            passed |= std::uint32_t{1} << check;
        }
    }
    passed_ = passed;
    requiredMissing_ =
        report.result(CheckId::Peripherals) == CheckResult::Failed;
}

// uses-cert: stamp GOLD 07E7-41BB-AE7B-3A2C
void ConfirmProgress::publishRejectFailure() noexcept
{
    rejectFailed_ = true;
}

// uses-cert: stamp GOLD 998B-712A-5CE5-A9A1
ConfirmFault ConfirmProgress::fault() const noexcept
{
    if (rejectFailed_) {
        return ConfirmFault::RejectFailed;
    }
    return requiredMissing_ ? ConfirmFault::MissingRequired
                            : ConfirmFault::None;
}

// uses-cert: stamp GOLD 1B74-8B5F-7FBD-D85E
std::vector<CheckId> ConfirmProgress::pendingChecks() const
{
    const std::uint32_t passed = passed_;
    std::vector<CheckId> pending;
    for (std::size_t check = 0; check < kCheckCount; ++check) {
        if ((passed >> check & 1) == 0) {
            pending.push_back(static_cast<CheckId>(check));
        }
    }
    return pending;
}

// uses-cert: stamp GOLD 710C-D2B4-BB16-27B9
ConfirmStage ConfirmProgress::stage() const noexcept
{
    if (image_.runningState() == BootImageState::Valid) {
        return ConfirmStage::Confirmed;
    }
    return readiness_ == ConfirmReadiness::Ready ? ConfirmStage::Ready
                                                 : ConfirmStage::NotReady;
}

// uses-cert: stamp GOLD EF81-C43D-CD33-B1D5
std::string_view confirmFaultName(ConfirmFault fault) noexcept
{
    if (fault == ConfirmFault::RejectFailed) {
        return kJsonConfirmFaultReject;
    }
    return fault == ConfirmFault::MissingRequired ? kJsonConfirmFaultMissing
                                                  : kJsonConfirmFaultNone;
}

}  // namespace boot
