// uses-cert: stamp-file GOLD 1DA0-F365-D3EA-7D27
/// @file
/// Stage of the confirmation: the image state first, then the readiness.

#include "boot/confirm_progress.hpp"

#include <cstddef>
#include <limits>

#include "boot/boot_constants.hpp"
#include "boot/json_constants.hpp"

namespace boot {

// uses-cert: stamp GOLD 794D-7839-6166-3587
ConfirmProgress::ConfirmProgress(const IBootStateQuery& image) noexcept
    : image_(image)
{
}

// uses-cert: stamp GOLD 5D2C-0070-5958-2655
std::unique_lock<std::mutex> ConfirmProgress::hold()
{
    return std::unique_lock<std::mutex>{mutex_};
}

// uses-cert: stamp GOLD 6E03-5E73-E745-5FBC
void ConfirmProgress::publish(ConfirmReadiness readiness) noexcept
{
    readiness_ = readiness;
}

// uses-cert: stamp GOLD 35DF-C741-DADB-A576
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

// uses-cert: stamp GOLD 65FD-317F-0320-7166
void ConfirmProgress::publishRejectFailure() noexcept
{
    rejectFailed_ = true;
}

// uses-cert: stamp GOLD B43E-896E-E28E-90AE
void ConfirmProgress::publishWindow(core::Delay<core::s> window) noexcept
{
    window_ = window;
}

// uses-cert: stamp GOLD 0185-71F5-9142-7EEF
core::Delay<core::s> ConfirmProgress::window() const noexcept
{
    return window_;
}

// uses-cert: stamp GOLD 6727-5EF5-A383-6350
ConfirmFault ConfirmProgress::fault() const noexcept
{
    if (rejectFailed_) {
        return ConfirmFault::RejectFailed;
    }
    return requiredMissing_ ? ConfirmFault::MissingRequired
                            : ConfirmFault::None;
}

// uses-cert: stamp GOLD 0BD8-C3BD-71BA-AE32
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

// uses-cert: stamp GOLD 8FB4-748B-6283-DD53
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
