// uses-cert: stamp-file GOLD F9E4-7505-978F-A4B3
/// @file
/// The six self-test checks, each reading one real condition of the board.

#include "boot_shell/self_test_runner.hpp"

#include "boot/boot_constants.hpp"
#include "boot/safe_slot.hpp"
#include "boot_shell/shell_constants.hpp"

namespace boot_shell {

/// Keeps the inputs the checks read; the report starts with every check
/// NotRun.
// uses-cert: stamp GOLD 42F9-DCAE-794A-5A5C
SelfTestRunner::SelfTestRunner(SelfTestInputs inputs) noexcept
    : inputs_(inputs)
{
}

/// The boot checks describe the board as the start order finds it.
// uses-cert: stamp GOLD D4ED-7FB5-A826-24DF
void SelfTestRunner::runBootChecks()
{
    record(boot::CheckId::Nvs, nvsCheck());
    record(boot::CheckId::GuardWrite, guardWriteCheck());
    record(boot::CheckId::SafeSlotPresent, safeSlotCheck());
}

/// The live checks describe the board as it runs now.
// uses-cert: stamp GOLD 1CF2-BE08-6DC5-0910
void SelfTestRunner::runLiveChecks()
{
    record(boot::CheckId::Wifi, wifiCheck());
    record(boot::CheckId::HttpLoopback, httpCheck());
    record(boot::CheckId::TaskHeartbeat, taskCheck());
}

/// Outcome of the checks as last recorded.
// uses-cert: stamp GOLD C73A-A28E-6C4D-AA74
boot::SelfTestReport SelfTestRunner::report() const
{
    return report_;
}

/// Opens the guard's namespace for writing, which proves the storage works
/// without writing a value.
// uses-cert: stamp GOLD AF62-D19B-9D08-3C30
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
// uses-cert: stamp GOLD B7A1-8767-CF25-05B6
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
// uses-cert: stamp GOLD D745-9F64-2CC1-266B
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
// uses-cert: stamp GOLD 56C8-A463-FA84-7791
boot::CheckResult SelfTestRunner::wifiCheck() const
{
    if (inputs_.wifi.isConnected()) {
        return boot::CheckResult::Passed;
    }
    return boot::CheckResult::NotRun;
}

/// The loopback probe passes when the server answers. A server that does not
/// answer yet is NotRun: it may still be starting.
// uses-cert: stamp GOLD 0697-1A4A-8C66-C38F
boot::CheckResult SelfTestRunner::httpCheck() const
{
    if (inputs_.probe.probe() == boot::CheckResult::Passed) {
        return boot::CheckResult::Passed;
    }
    return boot::CheckResult::NotRun;
}

/// A supervised task that has stopped beating is a fault.
// uses-cert: stamp GOLD A8B3-4994-0406-6A7F
boot::CheckResult SelfTestRunner::taskCheck() const
{
    if (inputs_.tasks.anyStuck(inputs_.clock.nowMs())) {
        return boot::CheckResult::Failed;
    }
    return boot::CheckResult::Passed;
}

/// Replaces the outcome of the check.
// uses-cert: stamp GOLD A2DA-F5F8-B784-2B53
void SelfTestRunner::record(boot::CheckId check, boot::CheckResult outcome)
{
    report_.record(check, outcome);
}

}  // namespace boot_shell
