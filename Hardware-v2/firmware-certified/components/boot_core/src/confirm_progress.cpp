// uses-cert: stamp-file GOLD 80A7-2D01-8769-D736
/// @file
/// Stage of the confirmation: the image state first, then the readiness.

#include "boot/confirm_progress.hpp"

#include <cstddef>
#include <limits>

#include "boot/boot_constants.hpp"
#include "boot/json_constants.hpp"

namespace boot {

// uses-cert: stamp GOLD 1FFC-C0F5-B56C-608D
ConfirmProgress::ConfirmProgress(const IBootStateQuery& image) noexcept
    : image_(image)
{
}

// uses-cert: stamp GOLD C677-6742-DA0B-803E
std::unique_lock<std::mutex> ConfirmProgress::hold()
{
    return std::unique_lock<std::mutex>{mutex_};
}

// uses-cert: stamp GOLD 7E64-9350-CE86-811B
void ConfirmProgress::publish(ConfirmReadiness readiness) noexcept
{
    readiness_ = readiness;
}

// uses-cert: stamp GOLD 4F62-8D27-A21D-A61E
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

// uses-cert: stamp GOLD 7159-E979-4D1C-9C63
void ConfirmProgress::publishRejectFailure() noexcept
{
    rejectFailed_ = true;
}

// uses-cert: stamp GOLD 222A-52D4-78FD-06D9
void ConfirmProgress::publishWindow(core::Delay<core::s> window) noexcept
{
    window_ = window;
}

// uses-cert: stamp GOLD 6E93-9651-49D9-2CB7
core::Delay<core::s> ConfirmProgress::window() const noexcept
{
    return window_;
}

// uses-cert: stamp GOLD 1282-7B97-AB89-CAD8
ConfirmFault ConfirmProgress::fault() const noexcept
{
    if (rejectFailed_) {
        return ConfirmFault::RejectFailed;
    }
    return requiredMissing_ ? ConfirmFault::MissingRequired
                            : ConfirmFault::None;
}

// uses-cert: stamp GOLD 02F5-E6CD-2628-1B62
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

// uses-cert: stamp GOLD F58A-B3AE-9D49-18A8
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
