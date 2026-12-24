// uses-cert: stamp-file GOLD 97D4-61AF-2871-D9E6
/// @file
/// Stage of the confirmation: the image state first, then the readiness.

#include "boot/confirm_progress.hpp"

#include <cstddef>
#include <limits>

#include "boot/boot_constants.hpp"
#include "boot/json_constants.hpp"

namespace boot {

// uses-cert: stamp GOLD 9BEC-9EC1-F961-68FB
ConfirmProgress::ConfirmProgress(const IBootStateQuery& image) noexcept
    : image_(image)
{
}

// uses-cert: stamp GOLD 8080-2CC4-71B4-8942
std::unique_lock<std::mutex> ConfirmProgress::hold()
{
    return std::unique_lock<std::mutex>{mutex_};
}

// uses-cert: stamp GOLD 1C94-F9A1-8495-BA99
void ConfirmProgress::publish(ConfirmReadiness readiness) noexcept
{
    readiness_ = readiness;
}

// uses-cert: stamp GOLD 914E-63D2-BC1D-6C07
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

// uses-cert: stamp GOLD 15BB-A18A-1093-D265
void ConfirmProgress::publishRejectFailure() noexcept
{
    rejectFailed_ = true;
}

// uses-cert: stamp GOLD 8F90-5ED8-4BE1-8457
ConfirmFault ConfirmProgress::fault() const noexcept
{
    if (rejectFailed_) {
        return ConfirmFault::RejectFailed;
    }
    return requiredMissing_ ? ConfirmFault::MissingRequired
                            : ConfirmFault::None;
}

// uses-cert: stamp GOLD A4F7-DD81-0C77-0A11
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

// uses-cert: stamp GOLD CF7A-2428-5A3F-BF80
ConfirmStage ConfirmProgress::stage() const noexcept
{
    if (image_.runningState() == BootImageState::Valid) {
        return ConfirmStage::Confirmed;
    }
    return readiness_ == ConfirmReadiness::Ready ? ConfirmStage::Ready
                                                 : ConfirmStage::NotReady;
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
