// uses-cert: stamp-file GOLD BA4F-AE8B-FF41-B2D9
/// @file
/// Host tests of the old image of the slot: kept before the first erase, put
/// back after the last try, and tries with no end for a touched slot.

#include <optional>

#include <gtest/gtest.h>

#include "installer_fakes.hpp"
#include "recovery/recovery_installer.hpp"

namespace {

using namespace recovery_test;
using recovery::InstallRefusal;
using recovery::InstallStage;
using recovery::RecoveryInstaller;

/// The slot, whose first sector fails to be written this many times, and
/// whose image digest may be unreadable.
// uses-cert: stamp GOLD AABE-7EA6-3263-5B40
class FailingFlash final : public recovery::ISlotFlash {
public:
    // uses-cert: stamp GOLD 1741-FCF8-936A-D77A
    explicit FailingFlash(FakeSlotFlash& slot) : slot_(&slot) {}

    /// Writes of the first sector that fail, the earliest ones.
    std::size_t failures = 0;
    /// True when the image of the slot cannot be read back.
    bool blind = false;

    // uses-cert: stamp GOLD 7CE7-FF11-CB2A-84E3
    void aim(const std::optional<recovery::RecoverySlot>& slot) override
    {
        slot_->aim(slot);
    }

    // uses-cert: stamp GOLD 69D8-4E30-C3EE-4B16
    Result erase(recovery::SlotOffset at, recovery::EraseChunk chunk) override
    {
        return slot_->erase(at, chunk);
    }

    // uses-cert: stamp GOLD DC1C-6EC3-7179-C125
    Result write(recovery::SlotOffset at,
                 std::span<const std::byte> data) override
    {
        if (at.fromStart.value() == 0) {
            heads_.push_back(data.size());
            if (heads_.size() <= failures) {
                return std::unexpected(recovery::SlotFlashError::Failed);
            }
        }
        return slot_->write(at, data);
    }

    // uses-cert: stamp GOLD F2FF-F8E7-257B-5558
    Result read(recovery::SlotOffset at,
                std::span<std::byte> into) const override
    {
        return slot_->read(at, into);
    }

    // uses-cert: stamp GOLD 7774-0EFF-184D-C6CC
    std::expected<core::Sha256Digest, recovery::SlotFlashError> fileDigest(
        recovery::ImageSize length) const override
    {
        return slot_->fileDigest(length);
    }

    // uses-cert: stamp GOLD 5088-7B79-2EA6-7D02
    std::expected<core::Sha256Digest, recovery::SlotFlashError> imageDigest()
        const override
    {
        if (blind) {
            return std::unexpected(recovery::SlotFlashError::Failed);
        }
        return slot_->imageDigest();
    }

private:
    FakeSlotFlash* slot_;
    std::vector<std::size_t> heads_;
};

/// One start of the radio: one installer, whose clock the test moves.
// uses-cert: stamp GOLD D1FE-2739-0262-E14F
struct Boot {
    Radio radio;
    FailingFlash flash{radio.flash};
    recovery::RecoveryEntry entry = entryOf(radio.source.published);
    std::optional<RecoveryInstaller> installer;

    /// The installer of this start, over the failing slot.
    // uses-cert: stamp GOLD 14B3-D494-2EFF-3F84
    void start()
    {
        installer.emplace(radio.portsOver({flash, radio.backup, radio.arbiter}),
            entry);
    }

    /// Moves until the installer rests: the refusal, if there was one.
    // uses-cert: stamp GOLD 34D6-C2AA-952E-1622
    std::optional<InstallRefusal> visit()
    {
        if (!installer) {
            start();
        }
        for (std::size_t made = 0; made < kTickLimit; ++made) {
            const auto moved = installer->tick();
            if (!moved) {
                return moved.error();
            }
            if (*moved == InstallStage::Done) {
                return std::nullopt;
            }
        }
        ADD_FAILURE() << "no end";
        return std::nullopt;
    }

    /// The same, half an hour later.
    // uses-cert: stamp GOLD 820E-799C-F468-80A7
    std::optional<InstallRefusal> visitLater()
    {
        radio.clock.at = radio.clock.at + kHalfHour;
        return visit();
    }

    // uses-cert: stamp GOLD CE91-C25B-4EE9-C42F
    InstallStage recorded() const { return radio.record.kept->stage; }
};

/// Makes this many visits, each half an hour after the last one.
// uses-cert: stamp GOLD 7126-6D9E-AEA6-E6D6
void visitTimes(Boot& boot, std::size_t count)
{
    for (std::size_t made = 0; made < count; ++made) {
        static_cast<void>(boot.visitLater());
    }
}

// uses-cert: stamp GOLD 2D5C-4B3A-032E-D915
TEST(InstallRestore, PutsTheOldImageBackAfterTheLastTry)
{
    Boot boot;
    boot.flash.failures = kEveryTryFails;

    visitTimes(boot, kAllAttempts);

    EXPECT_EQ(boot.installer->stage(), InstallStage::Failed);
    EXPECT_EQ(boot.recorded(), InstallStage::Failed);
    EXPECT_TRUE(boot.radio.flash.holds(oldRecoveryImage()));
    EXPECT_EQ(boot.radio.flash.describe(), boot::SlotContent::Safe);
    EXPECT_FALSE(boot.radio.backup.kept().has_value());
}

// uses-cert: stamp GOLD EB04-824E-24CB-6373
TEST(InstallRestore, GoesOnWhenTheOldImageCannotGoBack)
{
    Boot boot;
    boot.flash.failures = kTriesAndRestoreFail;
    visitTimes(boot, kAllAttempts);
    EXPECT_EQ(boot.installer->stage(), InstallStage::Retrying);
    EXPECT_EQ(boot.recorded(), InstallStage::Erasing);
    EXPECT_EQ(boot.radio.flash.describe(), boot::SlotContent::Empty);

    EXPECT_EQ(boot.visitLater(), std::nullopt);

    EXPECT_TRUE(boot.radio.flash.holds(boot.radio.source.published));
}

// uses-cert: stamp GOLD F432-D9DA-C22C-984C
TEST(InstallRestore, RecordsNoFailureForAnImageItCannotReadBack)
{
    Boot boot;
    boot.flash.blind = true;

    visitTimes(boot, kAllAttempts);

    EXPECT_EQ(boot.installer->stage(), InstallStage::Retrying);
    EXPECT_EQ(boot.recorded(), InstallStage::Erasing);
}

// uses-cert: stamp GOLD 8B9C-47E0-7747-E4B3
TEST(InstallRestore, NeverStopsTryingAnEmptySlot)
{
    Boot boot;
    boot.radio.flash = FakeSlotFlash();
    boot.flash.failures = kManyTries;

    visitTimes(boot, kManyTries);

    EXPECT_EQ(boot.installer->stage(), InstallStage::Retrying);
    EXPECT_EQ(boot.visitLater(), std::nullopt);
    EXPECT_EQ(boot.radio.record.kept->attempts.value(), kAllAttempts);
}

// uses-cert: stamp GOLD 0399-6A37-A5A3-18B7
TEST(InstallRestore, WaitsHalfAnHourForATouchedSlot)
{
    Boot boot;
    boot.flash.failures = 1;
    EXPECT_EQ(boot.visit(), InstallRefusal::Flash);
    boot.radio.clock.at = boot.radio.clock.at + kHalfHour - kOneMilli;

    EXPECT_EQ(boot.visit(), InstallRefusal::RetryLater);

    EXPECT_EQ(boot.installer->stage(), InstallStage::Retrying);
    EXPECT_EQ(boot.radio.source.fetches, 1U);
    boot.radio.clock.at = boot.radio.clock.at + kOneMilli;
    EXPECT_EQ(boot.visit(), std::nullopt);
}

// uses-cert: stamp GOLD 1F25-2120-5506-C660
TEST(InstallRestore, ErasesNothingWhenTheOldImageCannotBeKept)
{
    Boot boot;
    boot.radio.backup.full = true;

    EXPECT_EQ(boot.visit(), InstallRefusal::Backup);

    EXPECT_TRUE(boot.radio.flash.log().empty());
    EXPECT_FALSE(boot.radio.record.kept.has_value());
    EXPECT_EQ(boot.visit(), InstallRefusal::RetryLater);
}

// uses-cert: stamp GOLD 6360-BC14-EB2A-A07F
TEST(InstallRestore, ErasesNothingOverAnImageOfUnknownLength)
{
    Boot boot;
    auto odd = oldRecoveryImage();
    odd[kHashAppendedAt] = kNoHash;
    boot.radio.flash = FakeSlotFlash(odd);

    EXPECT_EQ(boot.visit(), InstallRefusal::Backup);

    EXPECT_TRUE(boot.radio.flash.log().empty());
}

// uses-cert: stamp GOLD 4CAE-4024-928A-E6A0
TEST(InstallRestore, RemembersTheFileTheSlotHeld)
{
    Boot boot;
    const auto old = oldRecoveryImage();

    EXPECT_EQ(boot.visit(), std::nullopt);

    const auto& kept = boot.radio.record.kept->previous;
    ASSERT_TRUE(kept.has_value());
    EXPECT_EQ(kept->digest, fakeDigest(old));
    EXPECT_EQ(kept->size.value().value(), old.size());
}

// uses-cert: stamp GOLD FDED-B563-72C4-BB23
TEST(InstallRestore, CountsAnOldImageThatReadsBackAsIntact)
{
    Boot boot;
    const auto old = oldRecoveryImage();
    const core::Size<core::bytes> size{
        static_cast<core::bytes::Rep>(old.size())};
    auto record = recordOf(boot.entry.fileDigest(), kAllAttempts,
                           InstallStage::Erasing);
    record.previous = recovery::OldImage{
        recovery::ImageSize::make(size).value(), fakeDigest(old)};
    boot.radio.record.kept = record;

    EXPECT_EQ(boot.visit(), InstallRefusal::AttemptsExhausted);

    EXPECT_EQ(boot.recorded(), InstallStage::Failed);
    EXPECT_TRUE(boot.radio.flash.log().empty());
}

}  // namespace
