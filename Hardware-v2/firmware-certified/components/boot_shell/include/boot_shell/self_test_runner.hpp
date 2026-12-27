// uses-cert: stamp-file GOLD E185-4F73-998C-C51B
/// @file
/// Self-test of the board: runs each check on the real board and keeps the
/// outcome for the confirm policy.
#pragma once

#include "boot/boot_loop_guard.hpp"
#include "boot/heartbeat_monitor.hpp"
#include "boot/install_status.hpp"
#include "boot/network_stack_status.hpp"
#include "boot/self_test_report.hpp"
#include "boot/self_test_source.hpp"
#include "boot/slot_table.hpp"
#include "boot/wifi.hpp"
#include "boot_shell/esp_nvs_api.hpp"
#include "boot_shell/health_probe.hpp"
#include "core/monotonic_clock.hpp"

namespace boot_shell {

/// What the safe-slot check reads: the flash, and what the installer says of
/// the slot it rewrites.
// uses-cert: stamp GOLD 274C-1EF2-542C-BD63
struct SafeSlotSources {
    /// Slot table the check reads.
    boot::ISlotTable& slots;
    /// Where the installation of the recovery image is.
    const boot::InstallStatusCell& install;
};

/// What the HTTP check reads: the probe, and whether the network it goes
/// through is up.
// uses-cert: stamp GOLD 0128-5494-7689-6621
struct LoopbackSources {
    /// Loopback probe of the HTTP server.
    const HealthProbe& probe;
    /// Gate the check asks before it probes.
    boot::NetworkUpGate network;
};

/// Everything the self-test checks read, as references that must outlive
/// the runner.
// uses-cert: stamp GOLD 8988-3082-544E-EBF1
struct SelfTestInputs {
    /// Storage the NVS check opens.
    IEspNvsApi& nvs;
    /// Station the Wi-Fi check reads.
    const boot::IWifi& wifi;
    /// What the HTTP check reads.
    LoopbackSources loopback;
    /// Heartbeat monitor the task check reads.
    const boot::HeartbeatMonitor& tasks;
    /// Clock the task check measures the silence with.
    const core::IMonotonicClock& clock;
    /// Guard whose last counter write the guard check reads.
    const boot::BootLoopGuard& guard;
    /// What the safe-slot check reads.
    SafeSlotSources safeSlot;
};

/// Runs the six self-test checks. The boot checks run once at the start and
/// again at each recheck; the live checks run at each recheck too. A check
/// that cannot pass yet is NotRun, which waits; a check that finds a fault is
/// Failed, which rejects and stays Failed.
// uses-cert: stamp GOLD DAFF-44E2-CDF7-CCF3
class SelfTestRunner final : public boot::ISelfTestSource {
public:
    /// Runs the checks against the given inputs.
    explicit SelfTestRunner(SelfTestInputs inputs) noexcept;

    /// Runs the checks that describe the boot: NVS, the guard write and the
    /// presence of the safe image. Run once, before the start order.
    void runBootChecks();

    /// Runs the checks that describe the running board: Wi-Fi, the loopback
    /// probe and the heartbeats.
    void runLiveChecks();

    /// Runs all six checks again at the instant of the clock. Called at each
    /// recheck period, so that a check that was NotRun can pass later.
    void recheck() override;

    /// Outcome of every check as last recorded; the safe-slot check follows
    /// the installer from the moment it touches the slot.
    [[nodiscard]] boot::SelfTestReport report() const override;

private:
    [[nodiscard]] boot::CheckResult nvsCheck();
    [[nodiscard]] boot::CheckResult guardWriteCheck() const;
    [[nodiscard]] boot::CheckResult safeSlotCheck() const;
    [[nodiscard]] boot::CheckResult wifiCheck() const;
    [[nodiscard]] boot::CheckResult httpCheck() const;
    [[nodiscard]] boot::CheckResult taskCheck() const;
    /// Stores an outcome, except that a Failed check is never replaced.
    void record(boot::CheckId check, boot::CheckResult outcome);

    SelfTestInputs inputs_;
    boot::SelfTestReport report_;
    /// True once the safe-slot check is Passed or Failed, so the slot table
    /// is no longer read.
    bool safeSlotSettled_ = false;
};

}  // namespace boot_shell
