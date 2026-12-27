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

// uses-cert: stamp GOLD 0785-BA5D-AC6F-0DBA
ConfirmProgress::ConfirmProgress(const IBootStateQuery& image) noexcept
    : image_(image)
{
}

// uses-cert: stamp GOLD 2015-CF7D-4114-2E65
std::unique_lock<std::mutex> ConfirmProgress::hold()
{
    return std::unique_lock<std::mutex>{mutex_};
}

// uses-cert: stamp GOLD A95D-67C5-9454-4B52
void ConfirmProgress::publish(ConfirmReadiness readiness) noexcept
{
    readiness_ = readiness;
}

// uses-cert: stamp GOLD E929-20CB-48BB-BE3C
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

// uses-cert: stamp GOLD B2EC-D34B-EFE6-3266
void ConfirmProgress::publishRejectFailure() noexcept
{
    faults_.fetch_or(std::to_underlying(FaultBit::RejectFailed));
}

// uses-cert: stamp GOLD 3621-E0D3-4677-7C26
void ConfirmProgress::publishWindow(ConsentScope scope,
                                    core::Delay<core::s> window) noexcept
{
    scope_ = scope;
    window_ = window;
}

// uses-cert: stamp GOLD EBD5-F666-7DCF-1238
ConsentScope ConfirmProgress::scope() const noexcept
{
    return scope_;
}

// uses-cert: stamp GOLD 2F3F-1995-161F-4B1F
bool ConfirmProgress::has(FaultBit bit) const noexcept
{
    return (faults_.load() & std::to_underlying(bit)) != 0;
}

// uses-cert: stamp GOLD E58F-C64D-E0DB-0D2D
core::Delay<core::s> ConfirmProgress::window() const noexcept
{
    return window_;
}

// uses-cert: stamp GOLD 3801-F85C-B444-7F2E
ConfirmFault ConfirmProgress::fault() const noexcept
{
    if (has(FaultBit::RejectFailed)) {
        return ConfirmFault::RejectFailed;
    }
    return has(FaultBit::RequiredMissing) ? ConfirmFault::MissingRequired
                                          : ConfirmFault::None;
}

// uses-cert: stamp GOLD 99C6-B26B-28E7-7BAF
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

// uses-cert: stamp GOLD A4A5-4F95-B2DB-8BE0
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
