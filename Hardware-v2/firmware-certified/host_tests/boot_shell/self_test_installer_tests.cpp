// uses-cert: stamp-file GOLD 802C-9598-076B-5750
/// @file
/// Host tests of the safe-slot check while the installer rewrites the slot:
/// what was read before its last step does not count, and a trial image with
/// no recovery is not confirmed.

#include <gtest/gtest.h>

#include "board_rigs.hpp"
#include "boot/boot_constants.hpp"
#include "boot/confirm_cycle.hpp"
#include "boot/consent_endpoint.hpp"
#include "boot_shell/health_probe.hpp"
#include "boot_shell/self_test_runner.hpp"
#include "fake_boot_parts.hpp"
#include "fake_esp_nvs_api.hpp"
#include "fake_timing_apis.hpp"
#include "../boot_core/fake_confirmation.hpp"
#include "../boot_core/test_constants.hpp"
#include "shell_fixture.hpp"
#include "shell_test_constants.hpp"
#include "../instant_at.hpp"

namespace {

using boot::CardSlot;
using boot::CheckId;
using boot::CheckResult;
using boot::InstallStage;
using test_time::at;

/// The stages from the first erase until the slot is read back.
constexpr InstallStage kTouchedStages[] = {
    InstallStage::Erasing,  InstallStage::Writing,
    InstallStage::Sealing,  InstallStage::Checking,
    InstallStage::Recording, InstallStage::Restoring,
    InstallStage::Retrying};

/// The runner with the peripheral summary it does not record, passed.
// uses-cert: stamp GOLD 475F-52EB-4CBC-6CA0
class WithPeripherals final : public boot::ISelfTestSource {
public:
    // uses-cert: stamp GOLD 748C-B84E-CD19-28E7
    explicit WithPeripherals(boot::ISelfTestSource& inner) : inner_(inner) {}

    // uses-cert: stamp GOLD A9CD-47B7-C1A5-F32C
    void recheck() override { inner_.recheck(); }

    // uses-cert: stamp GOLD D119-C424-87C1-294F
    boot::SelfTestReport report() const override
    {
        boot::SelfTestReport report = inner_.report();
        report.record(CheckId::Peripherals, CheckResult::Passed);
        return report;
    }

private:
    boot::ISelfTestSource& inner_;
};

/// A board whose health lets an image be confirmed.
// uses-cert: stamp GOLD 5DFB-1733-E2F6-8C66
boot::HealthReport healthyAtTheWindow()
{
    boot::HealthReport report{};
    report.snapshot = boot::HealthSnapshot{
        at(boot_test::kOneHourMs), true, true, false,
        boot::HistoryHealth::Ok};
    return report;
}

/// The confirmation of a trial image: everything given but the checks.
// uses-cert: stamp GOLD ADDF-65DB-4DA5-9108
struct Trial {
    // uses-cert: stamp GOLD 008B-97FD-51A9-DD88
    explicit Trial(boot::ISelfTestSource& checks) : selfTest(checks)
    {
        conditions.stability.record(boot::StableWrite::Recorded);
        conditions.analog.powerOn();
        conditions.window.observe(boot::sampleOf(conditions.analog),
                                  at(core::Delay<core::ms>{0}));
        health.setReport(healthyAtTheWindow());
    }

    /// One step of the confirm cycle once the window has passed.
    // uses-cert: stamp GOLD 1876-C2B5-4D52-D36C
    void step()
    {
        static_cast<void>(cycle.step(at(boot_test::kOneHourMs)));
    }

    /// The answer to the consent of the owner.
    // uses-cert: stamp GOLD 56CA-3714-9AD0-2171
    boot::HttpStatus consentByRoute()
    {
        boot::ConsentEndpoint route{conditions.consent, conditions.progress};
        return route
            .handle({boot::HttpMethod::Post, boot::kConfirmConsentPath, {}})
            .status;
    }

    WithPeripherals selfTest;
    fakes::CallLog log;
    fakes::FakeHealthSource health;
    fakes::FakeBootControl control{log};
    fakes::FakeConfirmation conditions;
    boot::ConfirmCycle cycle{
        {health, selfTest, control, conditions.conditions(),
         conditions.switchNote},
        boot::kConfirmAnalogWindow};
};

}  // namespace

/// Fixture: the real runner on a board with a safe image on the other slot,
/// every check passed, and the status the installer publishes.
// uses-cert: stamp GOLD C7E0-23BF-770D-F827
class SafeSlotWhileInstalling : public boot_shell_test::OtaFixture {
protected:
    // uses-cert: stamp GOLD AA39-749F-9ED0-73B3
    void arrangeEveryCheckPassed()
    {
        installSlot(boot_shell_test::kOtherSlotIndex,
                    boot_shell_test::imageWithMarkerAt(
                        boot_shell_test::kMarkerMidOffset));
        runtime_.station.linkUp();
        ASSERT_TRUE(rig_.server.start().has_value());
        records_.guard.recordBoot();
        runner_.runBootChecks();
        runner_.runLiveChecks();
        ASSERT_EQ(safeSlot(), CheckResult::Passed);
    }

    // uses-cert: stamp GOLD 36BE-E7C2-8994-22A9
    void installerAt(InstallStage stage, CardSlot slot = CardSlot::Unknown)
    {
        records_.install.set({stage, std::nullopt, slot});
    }

    // uses-cert: stamp GOLD 26FC-1A1F-9B49-4407
    CheckResult safeSlot() const
    {
        return runner_.report().result(CheckId::SafeSlotPresent);
    }

    boot_shell_test::ServerRig rig_{ota_, table_};
    boot_shell_test::RecordRig records_;
    boot_shell_test::RuntimeRig runtime_;
    boot_shell::HealthProbe probe_{rig_.http};
    boot_shell::SelfTestRunner runner_{boot_shell::SelfTestInputs{
        runtime_.nvs, runtime_.station,
        {probe_, boot::NetworkUpGate{runtime_.network}}, runtime_.monitor,
        runtime_.clock, records_.guard, {table_, records_.install}}};
};

/// The diagnostics read the report: it says so at once, with no recheck.
// uses-cert: stamp GOLD 6205-E431-23E6-5E5E
TEST_F(SafeSlotWhileInstalling, IsNotPassedFromTheFirstEraseOn)
{
    arrangeEveryCheckPassed();

    for (const InstallStage stage : kTouchedStages) {
        installerAt(stage);

        EXPECT_EQ(safeSlot(), CheckResult::NotRun) << nameOf(stage);
        runner_.recheck();
        EXPECT_EQ(safeSlot(), CheckResult::NotRun) << nameOf(stage);
    }
}

// uses-cert: stamp GOLD ABAD-0053-4BB9-3DD3
TEST_F(SafeSlotWhileInstalling, PassesAgainOnceTheNewImageIsReadBack)
{
    arrangeEveryCheckPassed();
    installerAt(InstallStage::Erasing);
    installerAt(InstallStage::Done);
    EXPECT_EQ(safeSlot(), CheckResult::NotRun);

    installerAt(InstallStage::Done, CardSlot::Safe);

    EXPECT_EQ(safeSlot(), CheckResult::Passed);
}

// uses-cert: stamp GOLD 1B62-1AE9-9F11-B217
TEST_F(SafeSlotWhileInstalling, PassesAgainOnceTheOldImageIsWrittenBack)
{
    arrangeEveryCheckPassed();
    installerAt(InstallStage::Restoring);

    installerAt(InstallStage::Failed, CardSlot::Safe);

    EXPECT_EQ(safeSlot(), CheckResult::Passed);
}

/// A check failed on the empty slot was read before the installer's steps.
// uses-cert: stamp GOLD A0EE-19D7-40BF-DC37
TEST_F(SafeSlotWhileInstalling, AFailureReadBeforeTheInstallationDoesNotStay)
{
    runtime_.clock.setUptime(boot::kSafeSlotGrace);
    runner_.recheck();
    ASSERT_EQ(safeSlot(), CheckResult::Failed);

    installerAt(InstallStage::Erasing);
    installerAt(InstallStage::Done, CardSlot::Safe);

    EXPECT_EQ(safeSlot(), CheckResult::Passed);
}

/// Looking at the slot is not a step: the check keeps its own reading.
// uses-cert: stamp GOLD 8F0E-804C-0F54-B8FD
TEST_F(SafeSlotWhileInstalling, KeepsItsReadingWhileTheSlotIsOnlyLookedAt)
{
    runtime_.clock.setUptime(boot::kSafeSlotGrace);
    runner_.recheck();

    installerAt(InstallStage::Idle, CardSlot::Production);

    EXPECT_EQ(safeSlot(), CheckResult::Failed);
}

/// The positive control of the two tests that follow.
// uses-cert: stamp GOLD 3066-6E2F-F8FE-F360
TEST_F(SafeSlotWhileInstalling, ATrialWithItsRecoveryIsConfirmed)
{
    arrangeEveryCheckPassed();
    Trial trial{runner_};
    trial.step();

    EXPECT_EQ(trial.consentByRoute(), boot::HttpStatus::Ok);
    trial.step();

    EXPECT_EQ(trial.log.countOf("control.confirm"), 1U);
}

/// The second defence alone: the status is forced as an installer started
/// before the trial would leave it.
// uses-cert: stamp GOLD F9CD-A7B4-64CC-40BA
TEST_F(SafeSlotWhileInstalling, ATrialWithAnEmptiedRecoveryIsNotConfirmed)
{
    arrangeEveryCheckPassed();
    for (const InstallStage stage : kTouchedStages) {
        Trial trial{runner_};
        static_cast<void>(trial.conditions.consent.grant());
        installerAt(stage);

        trial.step();

        EXPECT_TRUE(trial.log.calls().empty()) << nameOf(stage);
    }
}

// uses-cert: stamp GOLD 4164-9A82-A2D5-7A2C
TEST_F(SafeSlotWhileInstalling, ATrialWithAnEmptiedRecoveryRefusesTheConsent)
{
    arrangeEveryCheckPassed();
    Trial trial{runner_};
    installerAt(InstallStage::Erasing);
    trial.step();

    EXPECT_EQ(trial.consentByRoute(), boot::HttpStatus::Conflict);
    trial.step();

    EXPECT_TRUE(trial.log.calls().empty());
}
