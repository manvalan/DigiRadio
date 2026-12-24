// uses-cert: stamp-file GOLD 9FCF-1593-240C-4E4C
/// @file
/// The six self-test checks, each reading one real condition of the board.

#include "boot_shell/self_test_runner.hpp"

#include "boot/boot_constants.hpp"
#include "boot/safe_slot.hpp"
#include "boot_shell/shell_constants.hpp"

namespace boot_shell {

/// Keeps the inputs the checks read; the report starts with every check
/// NotRun.
// uses-cert: stamp GOLD 4811-97EA-1848-AF45
SelfTestRunner::SelfTestRunner(SelfTestInputs inputs) noexcept
    : inputs_(inputs)
{
}

/// The boot checks describe the board as the start order finds it.
// uses-cert: stamp GOLD 11F1-2470-595B-85E2
void SelfTestRunner::runBootChecks()
{
    record(boot::CheckId::Nvs, nvsCheck());
    record(boot::CheckId::GuardWrite, guardWriteCheck());
    record(boot::CheckId::SafeSlotPresent, safeSlotCheck());
}

/// The live checks describe the board as it runs now.
// uses-cert: stamp GOLD EF8A-5A24-BCC7-62E1
void SelfTestRunner::runLiveChecks()
{
    record(boot::CheckId::Wifi, wifiCheck());
    record(boot::CheckId::HttpLoopback, httpCheck());
    record(boot::CheckId::TaskHeartbeat, taskCheck());
}

/// Every check runs again, so the outcome describes the board at this uptime.
// uses-cert: stamp GOLD 22D7-A51A-F40A-70C6
void SelfTestRunner::recheck()
{
    runBootChecks();
    runLiveChecks();
}

/// Outcome of the checks as last recorded.
// uses-cert: stamp GOLD 70AE-03FD-B190-4C81
boot::SelfTestReport SelfTestRunner::report() const
{
    return report_;
}

/// Opens the guard's namespace read-only, which proves the storage works
/// without writing a value. Every recheck runs this, so it must not write.
// uses-cert: stamp GOLD A196-4716-8474-3020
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
// uses-cert: stamp GOLD E024-4D82-2AF8-C51A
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

/// A safe image is on the slot that is not running. Before the grace time of
/// the safe slot the image may still be placed there, so the check waits.
/// Once the outcome is Passed or Failed the slot table is not read again: a
/// found image stays found, and a fault stays a fault.
// uses-cert: stamp GOLD 151B-EEBF-C144-C82C
boot::CheckResult SelfTestRunner::safeSlotCheck() const
{
    if (safeSlotSettled_) {
        return report_.result(boot::CheckId::SafeSlotPresent);
    }
    const auto safe = boot::findRestorableSafeSlot(inputs_.safeSlot.slots);
    if (safe && safe->has_value()) {
        return boot::CheckResult::Passed;
    }
    if (inputs_.clock.now().fromOrigin()
        < boot::kSafeSlotGrace) {
        return boot::CheckResult::NotRun;
    }
    return boot::CheckResult::Failed;
}

/// Not yet connected is not a fault: the image waits for the link.
// uses-cert: stamp GOLD 9C65-A7E2-D91F-DA2C
boot::CheckResult SelfTestRunner::wifiCheck() const
{
    if (inputs_.wifi.isConnected()) {
        return boot::CheckResult::Passed;
    }
    return boot::CheckResult::NotRun;
}

/// The loopback probe passes when the server answers. A server that does not
/// answer yet is NotRun: it may still be starting.
// uses-cert: stamp GOLD 2FCE-2260-EA78-53B2
boot::CheckResult SelfTestRunner::httpCheck() const
{
    if (inputs_.probe.probe() == boot::CheckResult::Passed) {
        return boot::CheckResult::Passed;
    }
    return boot::CheckResult::NotRun;
}

/// A supervised task that has stopped beating is a fault.
// uses-cert: stamp GOLD 315A-F994-DDC9-AE2C
boot::CheckResult SelfTestRunner::taskCheck() const
{
    if (inputs_.tasks.anyStuck(inputs_.clock.now())) {
        return boot::CheckResult::Failed;
    }
    return boot::CheckResult::Passed;
}

/// A fault is never cleared: once a check has failed, NotRun and Passed
/// are both ignored for it.
// uses-cert: stamp GOLD BC25-B65D-38FA-2AF2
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
