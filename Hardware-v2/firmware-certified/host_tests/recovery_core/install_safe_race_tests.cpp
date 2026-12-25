// uses-cert: stamp-file GOLD 9182-BECF-DF1F-A906
/// @file
/// The safe slot chosen for the next boot is never erased, and a slot being
/// erased is never chosen.

#include <functional>

#include <gtest/gtest.h>

#include "../boot_core/fakes_io.hpp"
#include "../boot_core/fake_safe_switch_note.hpp"
#include "boot/http_constants.hpp"
#include "boot/recovery_endpoint.hpp"
#include "installer_fakes.hpp"
#include "installer_run.hpp"
#include "recovery/recovery_installer.hpp"

namespace {

using namespace recovery_test;
using recovery::InstallRefusal;
using recovery::InstallStage;
using boot::SafeSlotUse;

/// The facts of a ready board, with the restart the control was asked for.
// uses-cert: stamp GOLD 02C9-E886-8D19-EC3E
class ControlFacts final : public recovery::IInstallFacts {
public:
    // uses-cert: stamp GOLD 6CEB-1B67-70FD-9CB9
    explicit ControlFacts(const boot::IBootControl& control)
        : control_(control)
    {
    }

    // uses-cert: stamp GOLD 88C9-86D9-C334-F9BF
    recovery::BoardFacts board() const override
    {
        recovery::BoardFacts facts = readyBoard();
        if (control_.restartState() != boot::RestartState::Idle) {
            facts.safeSwitch = recovery::SafeSwitch::InProgress;
        }
        return facts;
    }

private:
    const boot::IBootControl& control_;
};

/// The slot, running something once at the first read, which the copy of
/// the old image makes.
// uses-cert: stamp GOLD B35D-2096-1067-89E6
class CopyHookFlash final : public recovery::ISlotFlash {
public:
    // uses-cert: stamp GOLD F6C1-2238-921B-8FCC
    explicit CopyHookFlash(recovery::ISlotFlash& inner) : inner_(inner) {}

    /// What happens while the old image is being copied.
    mutable std::function<void()> duringCopy;

    // uses-cert: stamp GOLD CA3B-E88B-F9CE-885B
    void aim(const std::optional<recovery::RecoverySlot>& slot) override
    {
        inner_.aim(slot);
    }
    // uses-cert: stamp GOLD E160-2EE8-AE06-C5FD
    Result erase(recovery::SlotOffset at,
                 recovery::EraseChunk chunk) override
    {
        return inner_.erase(at, chunk);
    }
    // uses-cert: stamp GOLD DD60-AF46-7F55-9954
    Result write(recovery::SlotOffset at,
                 std::span<const std::byte> data) override
    {
        return inner_.write(at, data);
    }
    // uses-cert: stamp GOLD DD76-CD08-601B-B3EE
    Result read(recovery::SlotOffset at,
                std::span<std::byte> into) const override
    {
        if (auto hook = std::exchange(duringCopy, nullptr)) {
            hook();
        }
        return inner_.read(at, into);
    }
    // uses-cert: stamp GOLD 2FB3-F914-B419-0302
    std::expected<core::Sha256Digest, recovery::SlotFlashError> fileDigest(
        recovery::ImageSize length) const override
    {
        return inner_.fileDigest(length);
    }
    std::expected<core::Sha256Digest, recovery::SlotFlashError>
    // uses-cert: stamp GOLD D663-46FB-A4A9-1549
    imageDigest() const override
    {
        return inner_.imageDigest();
    }

private:
    recovery::ISlotFlash& inner_;
};

/// The radio with the route that asks for the safe image.
// uses-cert: stamp GOLD CD36-3A2A-F61D-554C
struct Web {
    Radio radio;
    fakes::CallLog log;
    fakes::FakeBootControl control{log};
    boot::InstallStatusCell status;
    fakes::FakeSafeSwitchNote note{log};
    boot::RecoveryEndpoint endpoint{radio.slots, control, status,
                                    {radio.arbiter, note}};

    /// A person asks for the safe image.
    // uses-cert: stamp GOLD 274F-79E1-0502-22D8
    boot::HttpResponse post()
    {
        return endpoint.handle(
            {boot::HttpMethod::Post, boot::kRecoveryPath, {}});
    }
};

/// The installer beside that route, on the same radio.
// uses-cert: stamp GOLD 16FC-B741-7A57-77FF
struct Race : Web {
    ControlFacts facts{control};
    CopyHookFlash flash{radio.flash};
    recovery::RecoveryEntry entry = entryOf(radio.source.published);
    recovery::RecoveryInstaller installer{
        {facts, radio.slots, radio.record, radio.source,
         {flash, radio.backup, radio.arbiter}, radio.sha, radio.clock},
        entry};

    /// Moves until the image is verified and the copy comes next.
    // uses-cert: stamp GOLD 9CAF-9E97-14A0-BA97
    void reachVerified()
    {
        while (installer.stage() != InstallStage::Verified) {
            ASSERT_TRUE(installer.tick().has_value());
        }
    }

    /// Given up with the slot as it was and no try spent.
    // uses-cert: stamp GOLD C37F-1374-DEDD-FBAB
    void expectUntouched()
    {
        EXPECT_TRUE(radio.flash.log().empty());
        EXPECT_FALSE(radio.record.kept.has_value());
        EXPECT_EQ(installer.stage(), InstallStage::Idle);
    }
};

}  // namespace

// uses-cert: stamp GOLD 2F61-244F-28EB-6BB7
TEST(InstallSafeRace, ARestartAskedDuringTheCopyErasesNothing)
{
    Race race;
    race.flash.duringCopy = [&race] { race.control.restart(); };

    EXPECT_EQ(run(race.installer), InstallRefusal::SafeSwitchInProgress);

    race.expectUntouched();
}

// uses-cert: stamp GOLD C12B-03A4-DE56-E0BD
TEST(InstallSafeRace, APostDuringTheCopyBootsTheIntactSlot)
{
    Race race;
    boot::HttpResponse answer;
    race.flash.duringCopy = [&] { answer = race.post(); };

    EXPECT_EQ(run(race.installer), InstallRefusal::SafeSwitchInProgress);

    EXPECT_EQ(answer.status, boot::HttpStatus::Ok);
    EXPECT_EQ(race.log.countOf("control.restart"), 1U);
    race.expectUntouched();
}

/// The card may still say verified when the slot is already the installer's.
// uses-cert: stamp GOLD EFE9-19A1-7DD5-7E9F
TEST(InstallSafeRace, APostAfterTheCopyIsRefused)
{
    Race race;
    race.reachVerified();
    ASSERT_TRUE(race.installer.tick().has_value());
    race.status.set({InstallStage::Verified, std::nullopt,
                     boot::CardSlot::Safe});

    const auto answer = race.post();

    EXPECT_EQ(answer.status, boot::HttpStatus::Conflict);
    EXPECT_NE(answer.body.find("recovery_installing"), std::string::npos);
    EXPECT_EQ(race.log.countOf("control.restart"), 0U);
    EXPECT_EQ(run(race.installer), std::nullopt);
}

/// A way into the safe slot that has chosen and not yet asked to restart.
// uses-cert: stamp GOLD 5367-E1F8-1AA9-8038
TEST(InstallSafeRace, AChoiceUnderWayErasesNothing)
{
    Race race;
    ASSERT_TRUE(race.radio.arbiter.claim(SafeSlotUse::Boot));

    EXPECT_EQ(run(race.installer), InstallRefusal::SafeSwitchInProgress);

    race.expectUntouched();
}

// uses-cert: stamp GOLD D408-DDCB-5523-19A7
TEST(InstallSafeRace, AChoiceUnderWayKeepsTheSlotOfAnInterruptedTry)
{
    Race race;
    race.radio.flash = FakeSlotFlash(race.radio.source.published);
    race.radio.flash.report(otherDigest());
    race.radio.record.kept = recordOf(race.entry.fileDigest(), 1,
                                      InstallStage::Erasing);
    ASSERT_TRUE(race.radio.arbiter.claim(SafeSlotUse::Boot));

    EXPECT_EQ(run(race.installer), InstallRefusal::SafeSwitchInProgress);

    EXPECT_TRUE(race.radio.flash.log().empty());
    EXPECT_EQ(race.installer.stage(), InstallStage::Retrying);
}

// uses-cert: stamp GOLD 7FEC-A210-D112-1F4A
TEST(InstallSafeRace, TheSlotIsFreeAgainOnceTheInstallationEnds)
{
    Race race;

    EXPECT_EQ(run(race.installer), std::nullopt);

    EXPECT_EQ(race.post().status, boot::HttpStatus::Ok);
}

// uses-cert: stamp GOLD 4F12-6D0E-7D31-D848
TEST(InstallSafeRace, TheSlotIsFreeAgainAfterARefusal)
{
    Race race;
    race.radio.record.broken = true;

    EXPECT_EQ(run(race.installer), InstallRefusal::Record);

    EXPECT_TRUE(race.radio.arbiter.claim(SafeSlotUse::Boot));
}

// uses-cert: stamp GOLD 7B28-89E3-9612-6559
TEST(SafeSlotArbiter, IsTakenForOneUseUntilThatUseGivesItBack)
{
    boot::SafeSlotArbiter arbiter;

    EXPECT_TRUE(arbiter.claim(SafeSlotUse::Boot));
    arbiter.release(SafeSlotUse::Rewrite);
    EXPECT_FALSE(arbiter.claim(SafeSlotUse::Rewrite));
    arbiter.release(SafeSlotUse::Boot);
    EXPECT_TRUE(arbiter.claim(SafeSlotUse::Rewrite));
}
