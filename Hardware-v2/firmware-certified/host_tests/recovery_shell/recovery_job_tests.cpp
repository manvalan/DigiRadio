// uses-cert: stamp-file GOLD 6D2A-6D15-003A-C5D2
/// @file
/// The visits of the installer over the facts, the gate and the claim of
/// the board, with the flash and the site of recovery_core in memory.

#include <gtest/gtest.h>

#include <set>
#include <vector>

#include "../boot_shell/fake_esp_wifi_api.hpp"
#include "../recovery_core/installer_fakes.hpp"
#include "board_fakes.hpp"
#include "boot_shell/gated_wifi_api.hpp"
#include "boot_shell/wifi_station.hpp"
#include "person_command.hpp"
#include "recovery_shell/recovery_job.hpp"
#include "recovery_shell/recovery_periodic.hpp"
#include "recovery_shell_test_constants.hpp"

namespace {

using namespace recovery_shell_test;
using recovery::InstallStage;
using recovery_shell::InstallSnapshot;

/// The site offers the image the source serves.
// uses-cert: stamp GOLD C1A6-F2C1-643C-7C30
class FakeOffer final : public api::IRecoveryOffer {
public:
    std::optional<recovery::RecoveryEntry> offered;

    // uses-cert: stamp GOLD 640D-E91E-5538-42F7
    std::optional<recovery::RecoveryEntry> read() const override
    {
        return offered;
    }
};

/// The stages at which the claim said that the installer was at work.
// uses-cert: stamp GOLD 74FB-5EAB-74F2-4C5C
struct WorkWatch {
    const recovery_shell::SlotClaim& claim;
    std::set<InstallStage> atWork;
};

/// At every move a person asks for the analog section.
// uses-cert: stamp GOLD D8D6-DC87-569C-B7E7
class AnalogAsker final : public recovery_shell::IInstallObserver {
public:
    // uses-cert: stamp GOLD CD5D-1AA9-FB39-AE61
    explicit AnalogAsker(platform::AnalogGate& gate) : gate_(gate) {}

    /// The snapshots seen, and whether the power-on was refused at each.
    std::vector<std::pair<InstallStage, bool>> asked;
    InstallSnapshot last;
    WorkWatch* watch = nullptr;

    // uses-cert: stamp GOLD 5740-0FDD-5712-605B
    void onInstall(const InstallSnapshot& snapshot) override
    {
        last = snapshot;
        if (watch != nullptr && watch->claim.installing()) {
            watch->atWork.insert(snapshot.stage);
        }
        if (gate_.otaLocked()) {
            const auto made = gate_.enableAnalog(
                power_test::command(),
                core::Instant<core::ms>{kCommandedAt});
            asked.emplace_back(snapshot.stage, !made.has_value());
        }
    }

private:
    platform::AnalogGate& gate_;
};

// uses-cert: stamp GOLD CABF-0F51-3C48-3A44
class FakeDelay final : public boot::IDelay {
public:
    std::size_t waits = 0;

    // uses-cert: stamp GOLD C1DF-7D8E-BC5B-7BB8
    void wait(core::Delay<core::ms>) override { ++waits; }
};

/// The slot, noting whether the gate was locked at each change.
// uses-cert: stamp GOLD CE12-5585-327E-3C00
class GateWatchedFlash final : public recovery::ISlotFlash {
public:
    // uses-cert: stamp GOLD AE7F-63A5-AAF4-E5FE
    GateWatchedFlash(recovery::ISlotFlash& inner,
                     const platform::AnalogGate& gate)
        : inner_(inner), gate_(gate)
    {
    }

    /// Changes asked, and those asked with the gate open.
    std::size_t changes = 0;
    std::size_t unlocked = 0;

    // uses-cert: stamp GOLD CE4B-3C81-43D6-5A75
    void aim(const std::optional<recovery::RecoverySlot>& slot) override
    {
        inner_.aim(slot);
    }

    // uses-cert: stamp GOLD C486-E858-86A9-72B2
    Result erase(recovery::SlotOffset at,
                 recovery::EraseChunk chunk) override
    {
        note();
        return inner_.erase(at, chunk);
    }
    // uses-cert: stamp GOLD F0CA-68AF-D7FE-EBC5
    Result write(recovery::SlotOffset at,
                 std::span<const std::byte> data) override
    {
        note();
        return inner_.write(at, data);
    }
    // uses-cert: stamp GOLD 2087-C2A4-50FE-B014
    Result read(recovery::SlotOffset at,
                std::span<std::byte> into) const override
    {
        return inner_.read(at, into);
    }
    // uses-cert: stamp GOLD 7DE7-3A65-2BED-BD96
    std::expected<core::Sha256Digest, recovery::SlotFlashError> fileDigest(
        recovery::ImageSize length) const override
    {
        return inner_.fileDigest(length);
    }
    std::expected<core::Sha256Digest, recovery::SlotFlashError>
    // uses-cert: stamp GOLD 873D-1130-650A-AFFA
    imageDigest() const override
    {
        return inner_.imageDigest();
    }

private:
    // uses-cert: stamp GOLD 9FB8-0610-EAB3-F9B9
    void note()
    {
        ++changes;
        unlocked += gate_.otaLocked() ? 0 : 1;
    }

    recovery::ISlotFlash& inner_;
    const platform::AnalogGate& gate_;
};

/// The site, the radio and the pause.
// uses-cert: stamp GOLD 567B-5908-F02A-0714
struct RigParts {
    recovery_test::Radio radio;
    FakeOffer offer;
    FakeDelay delay;
};

// uses-cert: stamp GOLD 5527-6F4D-CCE5-1B2F
struct Rig : RigParts {
    FakeBoard board;
    GateWatchedFlash flash{radio.flash, board.domain.gate};
    AnalogAsker observer{board.domain.gate};
    recovery_shell::RecoveryJob job{
        {offer,
         {board.facts, radio.slots, radio.record, radio.source,
          {flash, radio.backup, radio.arbiter}, radio.sha, radio.clock},
         board.lock, delay, observer}};

    // uses-cert: stamp GOLD 7642-88CE-81D4-6EE9
    Rig()
    {
        offer.offered = recovery_test::entryOf(radio.source.published);
    }

    /// Nothing is left locked or claimed.
    // uses-cert: stamp GOLD 0D77-266A-3267-6EEB
    void expectReleased()
    {
        EXPECT_FALSE(board.domain.gate.otaLocked());
        EXPECT_EQ(board.claim.holder(),
                  recovery_shell::FlashUser::Nobody);
    }

    /// The stages at which the gate was locked.
    // uses-cert: stamp GOLD B5D6-1225-4AF8-008E
    std::set<InstallStage> lockedStages() const
    {
        std::set<InstallStage> stages;
        for (const auto& [stage, refused] : observer.asked) {
            EXPECT_TRUE(refused);
            stages.insert(stage);
        }
        return stages;
    }
};

}  // namespace

/// Runs what it takes at once.
// uses-cert: stamp GOLD 5723-BB11-0E43-97A4
class RunningSlot final : public net_shell::IJobSlot {
public:
    /// Runs the job and takes it.
    // uses-cert: stamp GOLD F52C-2816-EF6E-1C70
    std::expected<void, api::PortFailure> submitJob(
        net_shell::IBackgroundJob& job) override
    {
        job.run();
        return {};
    }
};

/// The station of the board over its gated seam, whose driver would give an
/// address.
// uses-cert: stamp GOLD CAAA-C6E7-F77D-4DB3
struct GatedRadio {
    /// The driver.
    boot_shell_test::FakeEspWifiApi driver;
    /// The gate over it.
    boot_shell::GatedWifiApi api{driver};
    /// The status the gate reads.
    boot::NetworkStackStatusCell stack;
    /// The turn of the radio.
    boot_shell::ScanTurn turn;
    /// The station of the board.
    boot_shell::WifiStation station{api, turn};

    /// Gives the address and watches the status.
    // uses-cert: stamp GOLD D3F7-C52D-F56E-6316
    GatedRadio()
    {
        driver.setAddress("192.168.1.20");
        api.watch(stack);
    }
};

/// The installer that reads the board through that station.
// uses-cert: stamp GOLD 76B3-C107-ED5E-E34B
struct StackRig : Rig {
    /// The station and its seam.
    GatedRadio radioSide;
    /// The facts of the board, read from the station.
    recovery_shell::BoardInstallFacts facts{
        {board.read.image, radioSide.station, board.read.control,
         board.read.power, board.domain.gate, board.lock}};
    /// The long worker.
    RunningSlot worker;
    /// The turn that submits the visit.
    recovery_shell::RecoveryPeriodic periodic{{facts, worker, job}};
};

/// The chain of the board: with the stack down the station reads down, so
/// the installer is not submitted and nothing is downloaded.
// uses-cert: stamp GOLD A5E7-F7D0-37F6-C709
TEST(RecoveryJob, NoDownloadWithStackDown)
{
    StackRig rig;
    for (const auto down : {boot::NetworkStackStatus::Failed,
                            boot::NetworkStackStatus::Retrying}) {
        rig.radioSide.stack.set(down);
        rig.periodic.tick(core::Instant<core::ms>{kFirstTick});
    }
    EXPECT_EQ(rig.radio.source.fetches, 0U);
    EXPECT_EQ(rig.radioSide.driver.addressAsks, 0U);

    rig.radioSide.stack.set(boot::NetworkStackStatus::Started);
    rig.periodic.tick(core::Instant<core::ms>{kFirstTick});

    EXPECT_GT(rig.radio.source.fetches, 0U);
}

/// The first defence alone: the installer does not start on a trial image.
// uses-cert: stamp GOLD D290-9AAC-AA98-D69C
TEST(RecoveryJob, NeverStartsOnATrialImage)
{
    Rig rig;
    rig.board.read.image.state = boot::BootImageState::PendingVerify;

    rig.job.run();

    EXPECT_EQ(rig.flash.changes, 0U);
    EXPECT_EQ(rig.observer.last.stage, InstallStage::Idle);
    EXPECT_EQ(rig.observer.last.last,
              recovery::InstallRefusal::NotConfirmed);
    rig.expectReleased();
}

// uses-cert: stamp GOLD 2F6D-21A8-6F0C-CCBA
TEST(RecoveryJob, OneVisitInstallsAndReportsTheSlot)
{
    Rig rig;

    rig.job.run();

    EXPECT_EQ(rig.observer.last.stage, InstallStage::Done);
    EXPECT_EQ(rig.observer.last.slot, boot::SlotContent::Safe);
    EXPECT_FALSE(rig.observer.last.last.has_value());
    EXPECT_GT(rig.delay.waits, 0U);
    rig.expectReleased();
}

// uses-cert: stamp GOLD 6847-6A0C-B2C8-69E2
TEST(RecoveryJob, AnAnalogOnIsRefusedFromTheFirstEraseToTheEnd)
{
    Rig rig;

    rig.job.run();

    const std::set<InstallStage> wanted = {
        InstallStage::Erasing, InstallStage::Writing,
        InstallStage::Sealing, InstallStage::Checking,
        InstallStage::Recording};
    EXPECT_EQ(rig.lockedStages(), wanted);
    EXPECT_FALSE(rig.board.domain.gate.analogEnabled());
}

// uses-cert: stamp GOLD 2BEE-8C79-5241-95D3
TEST(RecoveryJob, TheAnalogSectionOnStopsItBeforeAnyDownload)
{
    Rig rig;
    ASSERT_TRUE(rig.board.domain.gate.enableAnalog(
        power_test::command(), core::Instant<core::ms>{kCommandedAt}));

    rig.job.run();

    EXPECT_EQ(rig.radio.source.fetches, 0U);
    EXPECT_EQ(rig.observer.last.last, recovery::InstallRefusal::AudioOn);
    rig.expectReleased();
}

// uses-cert: stamp GOLD 5232-8725-C43D-2409
TEST(RecoveryJob, AFailedWriteReleasesAndGoesOnTrying)
{
    Rig rig;
    rig.radio.flash.broken = true;

    for (std::size_t visit = 0; visit < kVisitsPastTheTries; ++visit) {
        rig.job.run();
        rig.expectReleased();
        rig.radio.clock.at = rig.radio.clock.at + recovery_test::kHalfHour;
    }

    EXPECT_EQ(rig.observer.last.stage, InstallStage::Retrying);
    rig.radio.flash.broken = false;
    rig.job.run();
    EXPECT_EQ(rig.observer.last.stage, InstallStage::Done);
}
// uses-cert: stamp GOLD 114F-78EF-2AFE-A84C
TEST(RecoveryJob, ASettledEntryIsNotVisitedAgain)
{
    Rig rig;
    rig.job.run();
    const std::size_t saves = rig.radio.record.saves;
    const std::size_t fetches = rig.radio.source.fetches;

    rig.job.run();

    EXPECT_EQ(rig.radio.record.saves, saves);
    EXPECT_EQ(rig.radio.source.fetches, fetches);
}

// uses-cert: stamp GOLD 81AC-D77E-F246-072E
TEST(RecoveryJob, ANewFileIsVisitedAgain)
{
    Rig rig;
    rig.job.run();
    rig.radio.source.published = recovery_test::oldRecoveryImage();
    recovery_test::seal(rig.radio.source.published);
    rig.offer.offered =
        recovery_test::entryOf(rig.radio.source.published);

    rig.job.run();

    EXPECT_EQ(rig.observer.last.stage, InstallStage::Done);
    EXPECT_EQ(rig.radio.source.fetches, 2U);
}

// uses-cert: stamp GOLD 50CE-FE3B-F7C2-6C8A
TEST(RecoveryJob, WithNothingOfferedOnlyTheSlotIsTold)
{
    Rig rig;
    rig.offer.offered.reset();
    rig.radio.slots.forced = boot::SlotContent::Empty;

    rig.job.run();

    EXPECT_EQ(rig.observer.last.stage, InstallStage::Idle);
    EXPECT_EQ(rig.observer.last.slot, boot::SlotContent::Empty);
    EXPECT_EQ(rig.radio.source.fetches, 0U);
}

// uses-cert: stamp GOLD 578A-AB57-73D8-8AFA
TEST(RecoveryJob, TheSlotOfAnInterruptedTryIsErasedUnderTheLock)
{
    Rig rig;
    rig.radio.flash = recovery_test::FakeSlotFlash(rig.radio.source.published);
    rig.radio.flash.report(recovery_test::otherDigest());
    rig.radio.record.kept = recovery_test::recordOf(
        rig.offer.offered->fileDigest(), kAllTries,
        InstallStage::Erasing);

    rig.job.run();

    EXPECT_EQ(rig.flash.changes, 1U);
    EXPECT_EQ(rig.flash.unlocked, 0U);
    EXPECT_EQ(rig.observer.last.stage, InstallStage::Retrying);
    rig.expectReleased();
}
// uses-cert: stamp GOLD 8A65-6C43-5BC1-13D4
TEST(RecoveryJob, EveryChangeOfTheFlashIsMadeUnderTheLock)
{
    Rig rig;

    rig.job.run();

    EXPECT_GT(rig.flash.changes, 0U);
    EXPECT_EQ(rig.flash.unlocked, 0U);
}

/// From the start of the download to the rest, the claim says that the
/// installer is at work, so that uploads are refused by name.
// uses-cert: stamp GOLD E9B0-C1C3-10CB-4EBE
TEST(RecoveryJob, TheInstallerIsAtWorkFromTheDownloadToTheEnd)
{
    Rig rig;
    WorkWatch watch{rig.board.claim, {}};
    rig.observer.watch = &watch;

    rig.job.run();

    const std::set<InstallStage> wanted = {
        InstallStage::Fetching,  InstallStage::Verified,
        InstallStage::Erasing,   InstallStage::Writing,
        InstallStage::Sealing,   InstallStage::Checking,
        InstallStage::Recording};
    EXPECT_EQ(watch.atWork, wanted);
    EXPECT_FALSE(rig.board.claim.installing());
}
