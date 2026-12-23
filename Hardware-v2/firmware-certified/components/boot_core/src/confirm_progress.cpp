// uses-cert: stamp-file GOLD 337F-3B56-27F0-B381
/// @file
/// Stage of the confirmation: the image state first, then the readiness.

#include "boot/confirm_progress.hpp"

#include <cstddef>
#include <limits>

#include "boot/boot_constants.hpp"
#include "boot/json_constants.hpp"

namespace boot {

// uses-cert: stamp GOLD B354-73ED-78B3-D808
ConfirmProgress::ConfirmProgress(const IBootStateQuery& image) noexcept
    : image_(image)
{
}

// uses-cert: stamp GOLD C559-4F8E-206F-7132
std::unique_lock<std::mutex> ConfirmProgress::hold()
{
    return std::unique_lock<std::mutex>{mutex_};
}

// uses-cert: stamp GOLD 49E2-38FD-1115-0F90
void ConfirmProgress::publish(ConfirmReadiness readiness) noexcept
{
    readiness_ = readiness;
}

// uses-cert: stamp GOLD ABE2-5B13-CD40-C0E6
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
}

// uses-cert: stamp GOLD 9A77-A651-98DB-2FE3
void ConfirmProgress::publishRejectFailure() noexcept
{
    rejected_ = RejectOutcome::Failed;
}

// uses-cert: stamp GOLD 5029-9EDE-636E-1CA9
RejectOutcome ConfirmProgress::rejectOutcome() const noexcept
{
    return rejected_;
}

// uses-cert: stamp GOLD 163E-6816-1D1B-7484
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

// uses-cert: stamp GOLD E982-FE26-BD78-FDE6
ConfirmStage ConfirmProgress::stage() const noexcept
{
    if (image_.runningState() == BootImageState::Valid) {
        return ConfirmStage::Confirmed;
    }
    return readiness_ == ConfirmReadiness::Ready ? ConfirmStage::Ready
                                                 : ConfirmStage::NotReady;
}

// uses-cert: stamp GOLD F1F8-67D4-4D9C-2116
std::string_view rejectOutcomeName(RejectOutcome outcome) noexcept
{
    return outcome == RejectOutcome::Failed ? kJsonRejectFailed
                                            : kJsonRejectNone;
}

}  // namespace boot
