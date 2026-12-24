// uses-cert: stamp-file GOLD BDE8-3C77-6244-2F45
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
// uses-cert: stamp GOLD 95B3-9307-9B15-64DE
class FailingFlash final : public recovery::ISlotFlash {
public:
    // uses-cert: stamp GOLD 7226-F161-7E68-E53D
    explicit FailingFlash(FakeSlotFlash& slot) : slot_(&slot) {}

    /// Writes of the first sector that fail, the earliest ones.
    std::size_t failures = 0;
    /// True when the image of the slot cannot be read back.
    bool blind = false;

    // uses-cert: stamp GOLD 2ADF-1E9B-9E05-A4C6
    void aim(const std::optional<recovery::RecoverySlot>& slot) override
    {
        slot_->aim(slot);
    }

    // uses-cert: stamp GOLD 092A-BE54-998D-5ADB
    Result erase(recovery::SlotOffset at, recovery::EraseChunk chunk) override
    {
        return slot_->erase(at, chunk);
    }

    // uses-cert: stamp GOLD FE98-C017-1D71-A3A6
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

    // uses-cert: stamp GOLD 3EB6-6D4B-DB1D-F1BF
    Result read(recovery::SlotOffset at,
                std::span<std::byte> into) const override
    {
        return slot_->read(at, into);
    }

    // uses-cert: stamp GOLD FC9D-A639-8E36-D87F
    std::expected<core::Sha256Digest, recovery::SlotFlashError> fileDigest(
        recovery::ImageSize length) const override
    {
        return slot_->fileDigest(length);
    }

    // uses-cert: stamp GOLD 2BFA-DF7D-4699-A7A2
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
// uses-cert: stamp GOLD 34ED-6666-C404-AF6B
struct Boot {
    Radio radio;
    FailingFlash flash{radio.flash};
    recovery::RecoveryEntry entry = entryOf(radio.source.published);
    std::optional<RecoveryInstaller> installer;

    /// The installer of this start, over the failing slot.
    // uses-cert: stamp GOLD B56E-ED41-3A9A-608E
    void start()
    {
        installer.emplace(radio.portsOver({flash, radio.backup}), entry);
    }

    /// Moves until the installer rests: the refusal, if there was one.
    // uses-cert: stamp GOLD D1B6-8D08-0B9F-9A79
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
    // uses-cert: stamp GOLD D0D3-12FA-90FB-0901
    std::optional<InstallRefusal> visitLater()
    {
        radio.clock.at = radio.clock.at + kHalfHour;
        return visit();
    }

    // uses-cert: stamp GOLD 8C19-EB08-00ED-3C36
    InstallStage recorded() const { return radio.record.kept->stage; }
};

/// Makes this many visits, each half an hour after the last one.
// uses-cert: stamp GOLD 2DDB-5A28-BB62-8A35
void visitTimes(Boot& boot, std::size_t count)
{
    for (std::size_t made = 0; made < count; ++made) {
        static_cast<void>(boot.visitLater());
    }
}

// uses-cert: stamp GOLD 1F1E-9C36-331B-6AE6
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

// uses-cert: stamp GOLD 3BDE-A142-6585-4782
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

// uses-cert: stamp GOLD 11C4-A25D-FC72-3453
TEST(InstallRestore, RecordsNoFailureForAnImageItCannotReadBack)
{
    Boot boot;
    boot.flash.blind = true;

    visitTimes(boot, kAllAttempts);

    EXPECT_EQ(boot.installer->stage(), InstallStage::Retrying);
    EXPECT_EQ(boot.recorded(), InstallStage::Erasing);
}

// uses-cert: stamp GOLD 3774-2A64-1184-8386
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

// uses-cert: stamp GOLD 2402-822C-C242-9273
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

// uses-cert: stamp GOLD 9DD5-E635-BE7A-C1D4
TEST(InstallRestore, ErasesNothingWhenTheOldImageCannotBeKept)
{
    Boot boot;
    boot.radio.backup.full = true;

    EXPECT_EQ(boot.visit(), InstallRefusal::Backup);

    EXPECT_TRUE(boot.radio.flash.log().empty());
    EXPECT_FALSE(boot.radio.record.kept.has_value());
    EXPECT_EQ(boot.visit(), InstallRefusal::RetryLater);
}

// uses-cert: stamp GOLD EE10-D715-8666-1CE8
TEST(InstallRestore, ErasesNothingOverAnImageOfUnknownLength)
{
    Boot boot;
    auto odd = oldRecoveryImage();
    odd[kHashAppendedAt] = kNoHash;
    boot.radio.flash = FakeSlotFlash(odd);

    EXPECT_EQ(boot.visit(), InstallRefusal::Backup);

    EXPECT_TRUE(boot.radio.flash.log().empty());
}

// uses-cert: stamp GOLD 1B55-F5E9-0458-C3C2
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

// uses-cert: stamp GOLD 2F73-6A92-9CDC-AC36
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
