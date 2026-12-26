// uses-cert: stamp-file GOLD 0103-CAD6-964A-0F51
/// @file
/// Stage of the confirmation: the image state first, then the readiness.

#include "boot/confirm_progress.hpp"

#include <cstddef>
#include <limits>
#include <utility>

#include "boot/boot_constants.hpp"
#include "boot/json_constants.hpp"

namespace boot {

// uses-cert: stamp GOLD C0E6-5359-4239-B767
ConfirmProgress::ConfirmProgress(const IBootStateQuery& image) noexcept
    : image_(image)
{
}

// uses-cert: stamp GOLD 25AE-813D-9279-7371
std::unique_lock<std::mutex> ConfirmProgress::hold()
{
    return std::unique_lock<std::mutex>{mutex_};
}

// uses-cert: stamp GOLD 0384-7261-7D0A-EC10
void ConfirmProgress::publish(ConfirmReadiness readiness) noexcept
{
    readiness_ = readiness;
}

// uses-cert: stamp GOLD 09F5-BD49-8FD4-E1FE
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
    const auto missing = std::to_underlying(FaultBit::RequiredMissing);
    if (report.result(CheckId::Peripherals) == CheckResult::Failed) {
        faults_.fetch_or(missing);
    } else {
        faults_.fetch_and(static_cast<std::uint8_t>(~missing));
    }
}

// uses-cert: stamp GOLD 06C0-4C1C-CE10-7EF8
void ConfirmProgress::publishRejectFailure() noexcept
{
    faults_.fetch_or(std::to_underlying(FaultBit::RejectFailed));
}

// uses-cert: stamp GOLD 37AA-AD83-363D-3FC1
void ConfirmProgress::publishWindow(ConsentScope scope,
                                    core::Delay<core::s> window) noexcept
{
    scope_ = scope;
    window_ = window;
}

// uses-cert: stamp GOLD 4700-E09C-3B4A-7DEF
ConsentScope ConfirmProgress::scope() const noexcept
{
    return scope_;
}

// uses-cert: stamp GOLD 3164-5FE7-AE71-E6A0
bool ConfirmProgress::has(FaultBit bit) const noexcept
{
    return (faults_.load() & std::to_underlying(bit)) != 0;
}

// uses-cert: stamp GOLD 4CF5-F309-3CB5-E5EF
core::Delay<core::s> ConfirmProgress::window() const noexcept
{
    return window_;
}

// uses-cert: stamp GOLD 2065-5606-05AD-5E49
ConfirmFault ConfirmProgress::fault() const noexcept
{
    if (has(FaultBit::RejectFailed)) {
        return ConfirmFault::RejectFailed;
    }
    return has(FaultBit::RequiredMissing) ? ConfirmFault::MissingRequired
                                          : ConfirmFault::None;
}

// uses-cert: stamp GOLD 8A6F-E5BD-3160-E8CB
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

// uses-cert: stamp GOLD CFFF-CC7A-21DF-627E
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
