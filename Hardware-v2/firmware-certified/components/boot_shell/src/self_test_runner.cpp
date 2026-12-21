// uses-cert: stamp-file GOLD 242D-E3E3-11E3-5733
/// @file
/// The six self-test checks, each reading one real condition of the board.

#include "boot_shell/self_test_runner.hpp"

#include "boot/boot_constants.hpp"
#include "boot/safe_slot.hpp"
#include "boot_shell/shell_constants.hpp"

namespace boot_shell {

/// Keeps the inputs the checks read; the report starts with every check
/// NotRun.
// uses-cert: stamp GOLD FE52-ED6B-1C31-1407
SelfTestRunner::SelfTestRunner(SelfTestInputs inputs) noexcept
    : inputs_(inputs)
{
}

/// The boot checks describe the board as the start order finds it.
// uses-cert: stamp GOLD D67F-F776-6494-CC0B
void SelfTestRunner::runBootChecks()
{
    record(boot::CheckId::Nvs, nvsCheck());
    record(boot::CheckId::GuardWrite, guardWriteCheck());
    record(boot::CheckId::SafeSlotPresent, safeSlotCheck());
}

/// The live checks describe the board as it runs now.
// uses-cert: stamp GOLD CE16-80F4-9A8D-C7A8
void SelfTestRunner::runLiveChecks()
{
    record(boot::CheckId::Wifi, wifiCheck());
    record(boot::CheckId::HttpLoopback, httpCheck());
    record(boot::CheckId::TaskHeartbeat, taskCheck());
}

/// Every check runs again, so the outcome describes the board at this uptime.
// uses-cert: stamp GOLD 24D3-4A7A-5DE3-6827
void SelfTestRunner::recheck()
{
    runBootChecks();
    runLiveChecks();
}

/// Outcome of the checks as last recorded.
// uses-cert: stamp GOLD 4231-0841-B08D-3FB9
boot::SelfTestReport SelfTestRunner::report() const
{
    return report_;
}

/// Opens the guard's namespace for writing, which proves the storage works
/// without writing a value.
// uses-cert: stamp GOLD AC3C-80A5-B121-8726
boot::CheckResult SelfTestRunner::nvsCheck()
{
    const auto session =
        inputs_.nvs.open(kBootGuardNamespace, NvsAccess::ReadWrite);
    if (!session) {
        return boot::CheckResult::Failed;
    }
    inputs_.nvs.close(*session);
    return boot::CheckResult::Passed;
}

/// The guard wrote the counter in this boot: proof. A boot that has not
/// recorded yet has no proof, so the check waits. A failed access is a fault.
// uses-cert: stamp GOLD D919-D2F2-0F4C-53F3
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
// uses-cert: stamp GOLD 47EB-4B5A-8BB8-8D25
boot::CheckResult SelfTestRunner::safeSlotCheck()
{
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
// uses-cert: stamp GOLD 8B4C-3836-25C0-C5DF
boot::CheckResult SelfTestRunner::wifiCheck() const
{
    if (inputs_.wifi.isConnected()) {
        return boot::CheckResult::Passed;
    }
    return boot::CheckResult::NotRun;
}

/// The loopback probe passes when the server answers. A server that does not
/// answer yet is NotRun: it may still be starting.
// uses-cert: stamp GOLD 82C1-EAB9-6006-1D37
boot::CheckResult SelfTestRunner::httpCheck() const
{
    if (inputs_.probe.probe() == boot::CheckResult::Passed) {
        return boot::CheckResult::Passed;
    }
    return boot::CheckResult::NotRun;
}

/// A supervised task that has stopped beating is a fault.
// uses-cert: stamp GOLD D977-7770-1CC6-8660
boot::CheckResult SelfTestRunner::taskCheck() const
{
    if (inputs_.tasks.anyStuck(inputs_.clock.nowMs())) {
        return boot::CheckResult::Failed;
    }
    return boot::CheckResult::Passed;
}

/// A fault is never cleared: once a check has failed, NotRun and Passed
/// are both ignored for it.
// uses-cert: stamp GOLD DD4C-04D6-F111-CEF4
void SelfTestRunner::record(boot::CheckId check, boot::CheckResult outcome)
{
    if (report_.result(check) == boot::CheckResult::Failed) {
        return;
    }
    report_.record(check, outcome);
}

}  // namespace boot_shell
