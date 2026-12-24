// uses-cert: stamp-file GOLD A89C-7087-E20F-ACC1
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
// uses-cert: stamp GOLD 82C9-C86A-FD68-FF85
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
// uses-cert: stamp GOLD 0983-C8FB-140B-13F7
struct Bench {
    Radio radio;
    recovery::RecoveryEntry entry = entryOf(radio.source.published);
    PowerCut power;
    CutFlash flash{radio.flash, power};
    CutRecord record{radio.record, power};

    /// The ports of an installer whose slot and record draw the power.
    // uses-cert: stamp GOLD 27A1-C17B-8D40-16B3
    recovery::InstallerPorts ports()
    {
        const auto plain = radio.ports();
        return {plain.facts, plain.slots, record, plain.source,
                flash,       plain.sha,   plain.clock};
    }

    /// A fresh installer moved until it ends or refuses.
    // uses-cert: stamp GOLD 9F3D-EAA4-D6CE-200C
    void restart()
    {
        recovery::RecoveryInstaller installer{ports(), entry};
        for (std::size_t made = 0; made < kTickLimit; ++made) {
            const auto moved = installer.tick();
            if (!moved || *moved == InstallStage::Done) {
                return;
            }
        }
    }

    /// A start that loses the power at this operation.
    // uses-cert: stamp GOLD 1C6F-719C-2992-CE86
    void restartCut(std::size_t at, Tear tear)
    {
        power.cutAfter(at, tear);
        restart();
        power.restore();
    }

    /// Plays the earlier tries of the story.
    // uses-cert: stamp GOLD 7540-1D5F-8762-B9DB
    void play(const Story& story)
    {
        if (story.body == Body::Worn) {
            flash.wear();
        }
        for (std::uint8_t made = 0; made < story.earlier; ++made) {
            restartCut(story.earlierAt, story.tear);
        }
    }

    /// True when the slot is empty or holds what it held before.
    // uses-cert: stamp GOLD 4F52-1365-3738-767D
    bool harmless() const
    {
        return radio.flash.describe() == boot::SlotContent::Empty ||
               radio.flash.holds(oldRecoveryImage());
    }

    /// Checks what an end of the installation left in the slot.
    // uses-cert: stamp GOLD 2872-D4C9-8904-5B45
    void expectSound() const
    {
        const auto& kept = radio.record.kept;
        if (kept && kept->stage == InstallStage::Failed) {
            EXPECT_TRUE(harmless());
        }
        if (kept && kept->stage == InstallStage::Done) {
            EXPECT_TRUE(radio.flash.holds(radio.source.published));
        }
    }
};

/// Cuts the last try of the story at every operation, then the start after
/// it at every operation, and checks every end.
// uses-cert: stamp GOLD 7CDD-89F6-B91F-E76C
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
// uses-cert: stamp GOLD E892-AC69-4981-64E8
void cutAllStories(std::uint8_t earlier)
{
    for (const std::size_t earlierAt : kEarlierCuts) {
        for (const Body body : {Body::Sound, Body::Worn}) {
            cutEverywhere({earlier, earlierAt, body, Tear::Clean});
            cutEverywhere({earlier, earlierAt, body, Tear::Torn});
        }
    }
}

// uses-cert: stamp GOLD EE0A-17E8-F49A-EF3E
TEST(InstallCut, NeverLeavesAWrongSlotAtTheFirstTry) { cutAllStories(0); }

// uses-cert: stamp GOLD EBE2-BAAA-12F4-398C
TEST(InstallCut, NeverLeavesAWrongSlotAtTheSecondTry) { cutAllStories(1); }

// uses-cert: stamp GOLD A8D1-FC4C-8A08-E859
TEST(InstallCut, NeverLeavesAWrongSlotAtTheThirdTry) { cutAllStories(2); }

// uses-cert: stamp GOLD 025C-8413-8341-BB13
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

// uses-cert: stamp GOLD EB8B-61AA-CBBF-23FD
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

// uses-cert: stamp GOLD 1B9C-6B5D-8B6F-B655
TEST(InstallCut, RecordsNoFailureWhileTheWrongSlotCannotBeErased)
{
    Bench bench;
    for (std::uint8_t made = 1; made < kAllAttempts; ++made) {
        bench.restartCut(1, Tear::Clean);
    }
    bench.flash.wear();
    bench.restartCut(kSealedOperations, Tear::Clean);
    bench.radio.flash.breakDown();

    bench.restart();

    EXPECT_EQ(bench.radio.record.kept->stage, InstallStage::Erasing);
}

// uses-cert: stamp GOLD 7762-156D-B096-85BE
TEST(InstallCut, DoesNotTrustASlotWhoseImageIsNotApproved)
{
    Bench bench;
    for (std::uint8_t made = 1; made < kAllAttempts; ++made) {
        bench.restartCut(1, Tear::Clean);
    }
    bench.restartCut(kSealedOperations, Tear::Clean);
    bench.radio.flash.report(otherDigest());

    bench.restart();

    EXPECT_EQ(bench.radio.record.kept->stage, InstallStage::Failed);
    EXPECT_EQ(bench.radio.flash.describe(), boot::SlotContent::Empty);
}

}  // namespace
