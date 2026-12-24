// uses-cert: stamp-file GOLD 1DA0-F365-D3EA-7D27
/// @file
/// Stage of the confirmation: the image state first, then the readiness.

#include "boot/confirm_progress.hpp"

#include <cstddef>
#include <limits>

#include "boot/boot_constants.hpp"
#include "boot/json_constants.hpp"

namespace boot {

// uses-cert: stamp GOLD 233F-0507-2ADB-5865
ConfirmProgress::ConfirmProgress(const IBootStateQuery& image) noexcept
    : image_(image)
{
}

// uses-cert: stamp GOLD 68A0-2DC2-7BCF-46CF
std::unique_lock<std::mutex> ConfirmProgress::hold()
{
    return std::unique_lock<std::mutex>{mutex_};
}

// uses-cert: stamp GOLD 5981-BB3B-BBA9-E1E0
void ConfirmProgress::publish(ConfirmReadiness readiness) noexcept
{
    readiness_ = readiness;
}

// uses-cert: stamp GOLD A216-FDFA-8BB4-32FE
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

// uses-cert: stamp GOLD 5F91-5383-6A94-13F6
void ConfirmProgress::publishRejectFailure() noexcept
{
    rejectFailed_ = true;
}

// uses-cert: stamp GOLD 9792-9E0A-CAE1-38F6
void ConfirmProgress::publishWindow(core::Delay<core::s> window) noexcept
{
    window_ = window;
}

// uses-cert: stamp GOLD 9DD3-26F4-1582-CBBF
core::Delay<core::s> ConfirmProgress::window() const noexcept
{
    return window_;
}

// uses-cert: stamp GOLD A09F-4B98-76B3-199E
ConfirmFault ConfirmProgress::fault() const noexcept
{
    if (rejectFailed_) {
        return ConfirmFault::RejectFailed;
    }
    return requiredMissing_ ? ConfirmFault::MissingRequired
                            : ConfirmFault::None;
}

// uses-cert: stamp GOLD 193D-912B-BB81-D187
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

// uses-cert: stamp GOLD DC8D-D5C3-29BB-FE1E
ConfirmStage ConfirmProgress::stage() const noexcept
{
    if (image_.runningState() == BootImageState::Valid) {
        return ConfirmStage::Confirmed;
    }
    switch (readiness_.load()) {
    case ConfirmReadiness::Ready:
        return ConfirmStage::Ready;
    case ConfirmReadiness::Asking:
        return ConfirmStage::Asking;
    case ConfirmReadiness::NotReady:
        break;
    }
    return ConfirmStage::NotReady;
}

// uses-cert: stamp GOLD D59C-E405-7CD7-5C54
std::string_view confirmFaultName(ConfirmFault fault) noexcept
{
    if (fault == ConfirmFault::RejectFailed) {
        return kJsonConfirmFaultReject;
    }
    return fault == ConfirmFault::MissingRequired ? kJsonConfirmFaultMissing
                                                  : kJsonConfirmFaultNone;
}

}  // namespace boot
