// uses-cert: stamp-file GOLD F381-FCAA-6A58-5CB6
/// @file
/// Host tests of the installer under a power cut at every step of every try.

#include <cstdint>

#include <gtest/gtest.h>

#include "installer_fakes.hpp"
#include "power_cut.hpp"
#include "recovery/recovery_installer.hpp"

namespace {

using namespace recovery_test;
using recovery::InstallStage;

/// Whether the body of the slot goes wrong before the first sector.
enum class Body { Sound, Worn };

/// One story: how the earlier tries are cut, then where the last one is.
// uses-cert: stamp GOLD A26F-C8B6-361D-B827
struct Story {
    /// Tries made before the one that is cut.
    std::uint8_t earlier;
    /// The operation each of them is cut at.
    std::size_t earlierAt;
    /// Whether the slot goes wrong.
    Body body;
    /// How the operation that loses the power ends.
    Tear tear;
};

/// A radio, the entry that offers the published image, and its restarts.
// uses-cert: stamp GOLD 1375-8BE3-32C3-8F07
struct Bench {
    Radio radio;
    recovery::RecoveryEntry entry = entryOf(radio.source.published);
    PowerCut power;
    CutFlash flash{radio.flash, power};
    CutRecord record{radio.record, power};

    /// The ports of an installer whose slot and record draw the power.
    // uses-cert: stamp GOLD C47C-C867-DFEB-BCEF
    recovery::InstallerPorts ports()
    {
        auto cut = radio.portsOver({flash, radio.backup, radio.arbiter});
        return {cut.facts,  cut.slots, record,   cut.source,
                cut.target, cut.sha,   cut.clock};
    }

    /// A fresh installer, with an empty RAM, moved until it ends or refuses.
    // uses-cert: stamp GOLD EF33-2247-2C84-75EF
    void restart()
    {
        radio.backup.discard();
        recovery::RecoveryInstaller installer{ports(), entry};
        for (std::size_t made = 0; made < kTickLimit; ++made) {
            const auto moved = installer.tick();
            if (!moved || *moved == InstallStage::Done) {
                return;
            }
        }
    }

    /// A start that loses the power at this operation.
    // uses-cert: stamp GOLD ED67-568E-1B36-B0BB
    void restartCut(std::size_t at, Tear tear)
    {
        power.cutAfter(at, tear);
        restart();
        power.restore();
    }

    /// Plays the earlier tries of the story.
    // uses-cert: stamp GOLD E382-F8D3-B370-9A9E
    void play(const Story& story)
    {
        if (story.body == Body::Worn) {
            flash.wear();
        }
        for (std::uint8_t made = 0; made < story.earlier; ++made) {
            restartCut(story.earlierAt, story.tear);
        }
    }

    /// Checks what an end of the installation left in the slot.
    // uses-cert: stamp GOLD 20AB-D342-A8B0-A50A
    void expectSound() const
    {
        const auto& kept = radio.record.kept;
        if (kept && kept->stage == InstallStage::Failed) {
            EXPECT_TRUE(radio.flash.holds(oldRecoveryImage()));
        }
        if (kept && kept->stage == InstallStage::Done) {
            EXPECT_TRUE(radio.flash.holds(radio.source.published));
        }
    }
};

/// Cuts the last try of the story at every operation, then the start after
/// it at every operation, and checks every end.
// uses-cert: stamp GOLD CE4A-5013-E24E-ED57
void cutEverywhere(const Story& story)
{
    for (std::size_t at = 0; at < kCutLimit; ++at) {
        for (std::size_t again = 0; again < kCutLimit; ++again) {
            Bench bench;
            bench.play(story);
            bench.restartCut(at, story.tear);
            bench.restartCut(again, story.tear);
            bench.expectSound();
            bench.flash.wear();
            bench.restart();
            SCOPED_TRACE(testing::Message()
                         << +story.earlier << " tries, cut " << at
                         << " then " << again);
            bench.expectSound();
        }
    }
}

/// Every story with this many earlier tries.
// uses-cert: stamp GOLD D06C-B034-8405-F1D8
void cutAllStories(std::uint8_t earlier)
{
    for (const std::size_t earlierAt : kEarlierCuts) {
        for (const Body body : {Body::Sound, Body::Worn}) {
            cutEverywhere({earlier, earlierAt, body, Tear::Clean});
            cutEverywhere({earlier, earlierAt, body, Tear::Torn});
        }
    }
}

// uses-cert: stamp GOLD 1390-07C8-D1F1-C8CA
TEST(InstallCut, NeverLeavesAWrongSlotAtTheFirstTry) { cutAllStories(0); }

// uses-cert: stamp GOLD DB24-4952-FBA5-8B72
TEST(InstallCut, NeverLeavesAWrongSlotAtTheSecondTry) { cutAllStories(1); }

// uses-cert: stamp GOLD 07AF-7083-283D-8A6B
TEST(InstallCut, NeverLeavesAWrongSlotAtTheThirdTry) { cutAllStories(2); }

// uses-cert: stamp GOLD 2479-0F64-B685-F7AF
TEST(InstallCut, PutsTheOldImageBackOrGoesOnUnderACutDuringTheRestore)
{
    for (std::size_t at = 0; at < kRestoreCutLimit; ++at) {
        for (const Tear tear : {Tear::Clean, Tear::Torn}) {
            Bench bench;
            bench.play({2, 1, Body::Sound, tear});
            bench.flash.glitch();
            bench.restartCut(at, tear);
            SCOPED_TRACE(testing::Message() << "cut " << at);
            bench.expectSound();
            bench.restart();
            bench.expectSound();
        }
    }
}

// uses-cert: stamp GOLD FE60-34AC-1E29-570C
TEST(InstallCut, NeverGivesUpOnASlotThatWasEmpty)
{
    for (std::size_t at = 0; at < kCutLimit; ++at) {
        Bench bench;
        bench.radio.flash = FakeSlotFlash();
        for (std::uint8_t made = 0; made <= kAllAttempts; ++made) {
            bench.restartCut(at, Tear::Clean);
        }

        bench.restart();

        const auto& kept = bench.radio.record.kept;
        EXPECT_EQ(kept->stage, InstallStage::Done) << at;
        EXPECT_TRUE(bench.radio.flash.holds(bench.radio.source.published));
    }
}

// uses-cert: stamp GOLD CCE5-9314-CD55-29AE
TEST(InstallCut, KeepsTheOldImageWhenTheSlotWasNeverTouched)
{
    Bench bench;
    for (std::uint8_t made = 0; made < kAllAttempts; ++made) {
        bench.restartCut(1, Tear::Clean);
    }

    bench.restart();

    EXPECT_EQ(bench.radio.record.kept->stage, InstallStage::Failed);
    EXPECT_TRUE(bench.radio.flash.log().empty());
    EXPECT_TRUE(bench.radio.flash.holds(oldRecoveryImage()));
}

// uses-cert: stamp GOLD E974-FE9D-AC39-F3C9
TEST(InstallCut, SaysDoneForARightSlotAfterTheLastTry)
{
    Bench bench;
    for (std::uint8_t made = 1; made < kAllAttempts; ++made) {
        bench.restartCut(1, Tear::Clean);
    }
    bench.restartCut(kSealedOperations, Tear::Clean);

    bench.restart();

    EXPECT_EQ(bench.radio.record.kept->stage, InstallStage::Done);
    EXPECT_TRUE(bench.radio.flash.holds(bench.radio.source.published));
}

// uses-cert: stamp GOLD A6C0-8C7A-A9D7-F0BA
TEST(InstallCut, RecordsNoFailureWhileTheWrongSlotCannotBeErased)
{
    Bench bench;
    for (std::uint8_t made = 1; made < kAllAttempts; ++made) {
        bench.restartCut(1, Tear::Clean);
    }
    bench.flash.wear();
    bench.restartCut(kSealedOperations, Tear::Clean);
    bench.radio.flash.broken = true;

    bench.restart();

    EXPECT_EQ(bench.radio.record.kept->stage, InstallStage::Erasing);
}

// uses-cert: stamp GOLD 530B-79D1-21DC-AAA7
TEST(InstallCut, DoesNotTrustASlotWhoseImageIsNotApproved)
{
    Bench bench;
    for (std::uint8_t made = 1; made < kAllAttempts; ++made) {
        bench.restartCut(1, Tear::Clean);
    }
    bench.restartCut(kSealedOperations, Tear::Clean);
    bench.radio.flash.report(otherDigest());

    bench.restart();

    EXPECT_EQ(bench.radio.record.kept->stage, InstallStage::Erasing);
    EXPECT_EQ(bench.radio.flash.describe(), boot::SlotContent::Empty);
}

}  // namespace
