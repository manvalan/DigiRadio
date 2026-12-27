// uses-cert: stamp-file GOLD F5B0-1CD3-9772-4CEF
/// @file
/// The six self-test checks, each reading one real condition of the board.

#include "boot_shell/self_test_runner.hpp"

#include "boot/boot_constants.hpp"
#include "boot/safe_slot.hpp"
#include "boot_shell/shell_constants.hpp"

namespace boot_shell {

/// Keeps the inputs the checks read; the report starts with every check
/// NotRun.
// uses-cert: stamp GOLD 287A-9402-55D9-900A
SelfTestRunner::SelfTestRunner(SelfTestInputs inputs) noexcept
    : inputs_(inputs)
{
}

/// The boot checks describe the board as the start order finds it.
// uses-cert: stamp GOLD 27DA-6007-5F4B-346D
void SelfTestRunner::runBootChecks()
{
    record(boot::CheckId::Nvs, nvsCheck());
    record(boot::CheckId::GuardWrite, guardWriteCheck());
    record(boot::CheckId::SafeSlotPresent, safeSlotCheck());
}

/// The live checks describe the board as it runs now.
// uses-cert: stamp GOLD 33D7-DDAF-A58C-DC5A
void SelfTestRunner::runLiveChecks()
{
    record(boot::CheckId::Wifi, wifiCheck());
    record(boot::CheckId::HttpLoopback, httpCheck());
    record(boot::CheckId::TaskHeartbeat, taskCheck());
}

/// Every check runs again, so the outcome describes the board at this uptime.
// uses-cert: stamp GOLD 1B03-2D57-7EDB-42E8
void SelfTestRunner::recheck()
{
    runBootChecks();
    runLiveChecks();
}

/// Outcome of the checks as last recorded. Once the installer has touched
/// the safe slot, that check is what the installer says now: a reading made
/// before its last step is worth nothing, and no recheck need come first.
// uses-cert: stamp GOLD 3136-8B72-E5F5-5E41
boot::SelfTestReport SelfTestRunner::report() const
{
    boot::SelfTestReport shown = report_;
    const auto standing = inputs_.safeSlot.install.standingSinceTouched();
    if (standing) {
        shown.record(boot::CheckId::SafeSlotPresent,
                     *standing ? boot::CheckResult::Passed
                               : boot::CheckResult::NotRun);
    }
    return shown;
}

/// Opens the guard's namespace read-only, which proves the storage works
/// without writing a value. Every recheck runs this, so it must not write.
// uses-cert: stamp GOLD 0219-8197-61C6-4DAB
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
// uses-cert: stamp GOLD 168A-BE99-F45E-1E7F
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
/// found image stays found, and a fault stays a fault, until the installer
/// touches the slot (see report).
// uses-cert: stamp GOLD 3E2A-D314-079E-276E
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

/// Not yet connected is not a fault: the image waits for the link. With the
/// stack down the station is not asked.
// uses-cert: stamp GOLD 492B-6CC9-932B-9FCE
boot::CheckResult SelfTestRunner::wifiCheck() const
{
    if (inputs_.loopback.network.isOpen() && inputs_.wifi.isConnected()) {
        return boot::CheckResult::Passed;
    }
    return boot::CheckResult::NotRun;
}

/// The loopback probe passes when the server answers. A server that does not
/// answer yet is NotRun: it may still be starting. With the stack down the
/// probe is not asked at all, because lwIP would assert and restart the board.
// uses-cert: stamp GOLD E385-10D4-4046-B548
boot::CheckResult SelfTestRunner::httpCheck() const
{
    const LoopbackSources& loopback = inputs_.loopback;
    if (loopback.network.isOpen()
        && loopback.probe.probe() == boot::CheckResult::Passed) {
        return boot::CheckResult::Passed;
    }
    return boot::CheckResult::NotRun;
}

/// A supervised task that has stopped beating is a fault.
// uses-cert: stamp GOLD 8724-F5D9-F7E6-4FE2
boot::CheckResult SelfTestRunner::taskCheck() const
{
    if (inputs_.tasks.anyStuck(inputs_.clock.now())) {
        return boot::CheckResult::Failed;
    }
    return boot::CheckResult::Passed;
}

/// A fault is never cleared: once a check has failed, NotRun and Passed
/// are both ignored for it.
// uses-cert: stamp GOLD BEEC-C782-8955-6587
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
