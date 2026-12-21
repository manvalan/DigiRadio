// uses-cert: stamp-file GOLD BA75-F1B6-0D5C-1F72
/// @file
/// The six self-test checks, each reading one real condition of the board.

#include "boot_shell/self_test_runner.hpp"

#include "boot/boot_constants.hpp"
#include "boot/safe_slot.hpp"
#include "boot_shell/shell_constants.hpp"

namespace boot_shell {

/// Keeps the inputs the checks read; the report starts with every check
/// NotRun.
// uses-cert: stamp GOLD 2FBC-EB2D-3C3B-6B0F
SelfTestRunner::SelfTestRunner(SelfTestInputs inputs) noexcept
    : inputs_(inputs)
{
}

/// The boot checks describe the board as the start order finds it.
// uses-cert: stamp GOLD 89C3-066C-843E-874F
void SelfTestRunner::runBootChecks()
{
    record(boot::CheckId::Nvs, nvsCheck());
    record(boot::CheckId::GuardWrite, guardWriteCheck());
    record(boot::CheckId::SafeSlotPresent, safeSlotCheck());
}

/// The live checks describe the board as it runs now.
// uses-cert: stamp GOLD 6D84-3278-DA42-B3DA
void SelfTestRunner::runLiveChecks()
{
    record(boot::CheckId::Wifi, wifiCheck());
    record(boot::CheckId::HttpLoopback, httpCheck());
    record(boot::CheckId::TaskHeartbeat, taskCheck());
}

/// Every check runs again, so the outcome describes the board at this uptime.
// uses-cert: stamp GOLD 2A39-39B9-C66A-19E6
void SelfTestRunner::recheck()
{
    runBootChecks();
    runLiveChecks();
}

/// Outcome of the checks as last recorded.
// uses-cert: stamp GOLD AFCD-3319-9C77-E98A
boot::SelfTestReport SelfTestRunner::report() const
{
    return report_;
}

/// Opens the guard's namespace read-only, which proves the storage works
/// without writing a value. Every recheck runs this, so it must not write.
// uses-cert: stamp GOLD F797-130F-0737-8FAC
boot::CheckResult SelfTestRunner::nvsCheck()
{
    const auto session =
        inputs_.nvs.open(kBootGuardNamespace, NvsAccess::ReadOnly);
    if (!session) {
        return boot::CheckResult::Failed;
    }
    inputs_.nvs.close(*session);
    return boot::CheckResult::Passed;
}

/// The guard wrote the counter in this boot: proof. A boot that has not
/// recorded yet has no proof, so the check waits. A failed access is a fault.
// uses-cert: stamp GOLD A6E2-639D-BCEA-5ECA
boot::CheckResult SelfTestRunner::guardWriteCheck() const
{
    if (inputs_.guard.bootWasRecorded()) {
        return boot::CheckResult::Passed;
    }
    if (inputs_.guard.historyError().has_value()) {
        return boot::CheckResult::NotRun;
    }
    return boot::CheckResult::Failed;
}

/// A safe image is on the slot that is not running. Before the minimum
/// stability window the image may still be placed there, so the check waits.
/// Once the outcome is Passed or Failed the slot table is not read again: a
/// found image stays found, and a fault stays a fault.
// uses-cert: stamp GOLD A414-4FBA-528C-B466
boot::CheckResult SelfTestRunner::safeSlotCheck() const
{
    if (safeSlotSettled_) {
        return report_.result(boot::CheckId::SafeSlotPresent);
    }
    const auto safe = boot::findRestorableSafeSlot(inputs_.slots);
    if (safe && safe->has_value()) {
        return boot::CheckResult::Passed;
    }
    if (inputs_.clock.nowMs() < boot::kMinimumStabilityWindowMs) {
        return boot::CheckResult::NotRun;
    }
    return boot::CheckResult::Failed;
}

/// Not yet connected is not a fault: the image waits for the link.
// uses-cert: stamp GOLD BBFC-5476-DD6D-4E12
boot::CheckResult SelfTestRunner::wifiCheck() const
{
    if (inputs_.wifi.isConnected()) {
        return boot::CheckResult::Passed;
    }
    return boot::CheckResult::NotRun;
}

/// The loopback probe passes when the server answers. A server that does not
/// answer yet is NotRun: it may still be starting.
// uses-cert: stamp GOLD 2E87-FB61-DA55-2A78
boot::CheckResult SelfTestRunner::httpCheck() const
{
    if (inputs_.probe.probe() == boot::CheckResult::Passed) {
        return boot::CheckResult::Passed;
    }
    return boot::CheckResult::NotRun;
}

/// A supervised task that has stopped beating is a fault.
// uses-cert: stamp GOLD 1C92-E5EA-45A7-E402
boot::CheckResult SelfTestRunner::taskCheck() const
{
    if (inputs_.tasks.anyStuck(inputs_.clock.nowMs())) {
        return boot::CheckResult::Failed;
    }
    return boot::CheckResult::Passed;
}

/// A fault is never cleared: once a check has failed, NotRun and Passed
/// are both ignored for it.
// uses-cert: stamp GOLD 6780-AAF0-7A45-40E6
void SelfTestRunner::record(boot::CheckId check, boot::CheckResult outcome)
{
    if (report_.result(check) == boot::CheckResult::Failed) {
        return;
    }
    report_.record(check, outcome);
    if (check == boot::CheckId::SafeSlotPresent
        && outcome != boot::CheckResult::NotRun) {
        safeSlotSettled_ = true;
    }
}

}  // namespace boot_shell
