// uses-cert: stamp-file GOLD 57AD-533E-DF9F-C12F
/// @file
/// Stage of the confirmation: the image state first, then the readiness.

#include "boot/confirm_progress.hpp"

#include <cstddef>
#include <limits>

#include "boot/boot_constants.hpp"

namespace boot {

// uses-cert: stamp GOLD 0599-BAEB-0340-AF66
ConfirmProgress::ConfirmProgress(const IBootStateQuery& image) noexcept
    : image_(image)
{
}

// uses-cert: stamp GOLD 2AAD-382B-4494-F8D9
std::unique_lock<std::mutex> ConfirmProgress::hold()
{
    return std::unique_lock<std::mutex>{mutex_};
}

// uses-cert: stamp GOLD B3B4-FB14-51CC-0805
void ConfirmProgress::publish(ConfirmReadiness readiness) noexcept
{
    readiness_ = readiness;
}

// uses-cert: stamp GOLD 1144-FC74-08B1-9D1F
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

// uses-cert: stamp GOLD 64DB-878F-EA56-BE55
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

// uses-cert: stamp GOLD 902B-67A4-7FE1-0125
ConfirmStage ConfirmProgress::stage() const noexcept
{
    if (image_.runningState() == BootImageState::Valid) {
        return ConfirmStage::Confirmed;
    }
    return readiness_ == ConfirmReadiness::Ready ? ConfirmStage::Ready
                                                 : ConfirmStage::NotReady;
}

}  // namespace boot
