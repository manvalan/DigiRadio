// uses-cert: stamp-file GOLD BC6F-E505-7E28-0393
/// @file
/// The visits of the installer over the facts, the gate and the claim of
/// the board, with the flash and the site of recovery_core in memory.

#include <gtest/gtest.h>

#include <set>
#include <vector>

#include "../recovery_core/installer_fakes.hpp"
#include "board_fakes.hpp"
#include "person_command.hpp"
#include "recovery_shell/recovery_job.hpp"
#include "recovery_shell_test_constants.hpp"

namespace {

using namespace recovery_shell_test;
using recovery::InstallStage;
using recovery_shell::InstallSnapshot;

/// The site offers the image the source serves.
// uses-cert: stamp GOLD 3F78-EA90-BA77-30F2
class FakeOffer final : public api::IRecoveryOffer {
public:
    std::optional<recovery::RecoveryEntry> offered;

    // uses-cert: stamp GOLD 0E11-6197-C9C7-312A
    std::optional<recovery::RecoveryEntry> read() const override
    {
        return offered;
    }
};

/// At every move a person asks for the analog section.
// uses-cert: stamp GOLD B189-2A3C-896C-CF1C
class AnalogAsker final : public recovery_shell::IInstallObserver {
public:
    // uses-cert: stamp GOLD 6A5A-AAA9-8DAB-F6F8
    explicit AnalogAsker(platform::AnalogGate& gate) : gate_(gate) {}

    /// The snapshots seen, and whether the power-on was refused at each.
    std::vector<std::pair<InstallStage, bool>> asked;
    InstallSnapshot last;

    // uses-cert: stamp GOLD EA79-F6B4-9912-E028
    void onInstall(const InstallSnapshot& snapshot) override
    {
        last = snapshot;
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

// uses-cert: stamp GOLD FF5F-7778-1FA6-2DA8
class FakeDelay final : public boot::IDelay {
public:
    std::size_t waits = 0;

    // uses-cert: stamp GOLD CF60-27BF-2A46-A910
    void wait(core::Delay<core::ms>) override { ++waits; }
};

// uses-cert: stamp GOLD 1B1C-0473-41E5-B106
struct Rig {
    recovery_test::Radio radio;
    FakeBoard board;
    FakeOffer offer;
    FakeDelay delay;
    AnalogAsker observer{board.domain.gate};
    recovery_shell::RecoveryJob job{
        {offer,
         {board.facts, radio.slots, radio.record, radio.source, radio.flash,
          radio.sha, radio.clock},
         board.lock, delay, observer}};

    // uses-cert: stamp GOLD 5B2B-469F-945A-8D26
    Rig()
    {
        offer.offered = recovery_test::entryOf(radio.source.published);
    }

    /// Nothing is left locked or claimed.
    // uses-cert: stamp GOLD 514B-C8C4-13A0-7F8A
    void expectReleased()
    {
        EXPECT_FALSE(board.domain.gate.otaLocked());
        EXPECT_EQ(board.claim.holder(),
                  recovery_shell::FlashUser::Nobody);
    }

    /// The stages at which the gate was locked.
    // uses-cert: stamp GOLD 8265-1224-25B5-D620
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

// uses-cert: stamp GOLD 9C26-7336-501B-A24E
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

// uses-cert: stamp GOLD B067-A474-0BD7-D4A2
TEST(RecoveryJob, AnAnalogOnIsRefusedFromTheFirstEraseToTheEnd)
{
    Rig rig;

    rig.job.run();

    const std::set<InstallStage> wanted = {
        InstallStage::Erasing, InstallStage::Writing,
        InstallStage::Sealing, InstallStage::Checking,
        InstallStage::Recording, InstallStage::Done};
    EXPECT_EQ(rig.lockedStages(), wanted);
    EXPECT_FALSE(rig.board.domain.gate.analogEnabled());
}

// uses-cert: stamp GOLD 49A6-9651-CDB7-D76C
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

// uses-cert: stamp GOLD 34E5-D523-53B2-601E
TEST(RecoveryJob, AFailedWriteReleasesAndFailsForGoodAfterThreeTries)
{
    Rig rig;
    rig.radio.flash.breakDown();

    for (std::size_t visit = 0; visit < kAllTries; ++visit) {
        rig.job.run();
        rig.expectReleased();
    }

    EXPECT_EQ(rig.observer.last.stage, InstallStage::Failed);
}

// uses-cert: stamp GOLD C111-168D-0915-A315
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

// uses-cert: stamp GOLD F9B2-557C-67C5-6424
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

// uses-cert: stamp GOLD FB50-81A6-EACE-839B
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
