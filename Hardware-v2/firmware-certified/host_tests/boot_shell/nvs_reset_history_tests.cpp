// uses-cert: stamp-file GOLD 33EF-1392-0C7D-E6B8
/// @file
/// Tests of the reset history: the reset kind from the chip code, and the
/// abnormal-reset counter, bound to the running image, in the boot guard's
/// NVS namespace only.
#include <cstdint>
#include <expected>
#include <string>

#include <gtest/gtest.h>

#include "boot/boot_constants.hpp"
#include "boot/boot_loop_guard.hpp"
#include "boot/partition_constants.hpp"
#include "boot/reset_history.hpp"
#include "core/ids.hpp"
#include "boot_shell/esp_constants.hpp"
#include "boot_shell/nvs_reset_history.hpp"
#include "boot_shell/shell_constants.hpp"
#include "fake_esp_board.hpp"
#include "fake_esp_nvs_api.hpp"
#include "shell_test_constants.hpp"

namespace {

using boot::HistoryError;
using boot::ResetKind;

/// Test fixture: a history over the fake reset and NVS seams.
// uses-cert: stamp GOLD CE14-4C94-42B1-0959
class HistoryTest : public ::testing::Test {
public:
    /// Reset seam, set by the test to the chip code it wants.
    boot_shell_test::FakeEspResetApi reset_;

    /// NVS seam, which records the namespaces opened.
    boot_shell_test::FakeEspNvsApi nvs_;

    /// App seam, whose digest a test changes to stand for an update.
    boot_shell_test::FakeEspAppApi app_;

    /// History under test.
    boot_shell::NvsResetHistory history_{reset_, nvs_, app_};

    /// Reads the counter back through the history.
    // uses-cert: stamp GOLD 18BC-3801-AE28-3693
    [[nodiscard]] std::expected<std::uint8_t, HistoryError> storedCount()
    {
        return history_.abnormalCount();
    }

    /// Stores the count the tests use, and returns the outcome.
    // uses-cert: stamp GOLD A82E-B7B2-51E4-2330
    [[nodiscard]] std::expected<void, HistoryError> storeKnownCount()
    {
        return history_.storeAbnormalCount(boot_shell_test::kStoredCount);
    }
};

// uses-cert: stamp GOLD 7F26-CF7B-9589-6453
TEST_F(HistoryTest, UnknownChipCodesAreOther)
{
    reset_.setCauseCode(boot_shell_test::kUnknownChipCode);
    EXPECT_EQ(history_.lastReset(), ResetKind::Other);
    reset_.setCauseCode(boot_shell_test::kNegativeChipCode);
    EXPECT_EQ(history_.lastReset(), ResetKind::Other);
}

// uses-cert: stamp GOLD 87B0-24D3-BD9B-E839
TEST_F(HistoryTest, PowerOnChipCodeIsPowerOn)
{
    reset_.setCauseCode(1);
    EXPECT_EQ(history_.lastReset(), ResetKind::PowerOn);
}

// uses-cert: stamp GOLD 4009-C4F7-E566-149C
TEST_F(HistoryTest, AbnormalCountIsZeroWhenNothingIsStored)
{
    EXPECT_EQ(storedCount().value(), boot_shell::kNoStoredCount);
}

// uses-cert: stamp GOLD B4D6-558A-D0CF-F55D
TEST_F(HistoryTest, StoredCountIsReadBack)
{
    EXPECT_TRUE(storeKnownCount().has_value());
    EXPECT_EQ(storedCount().value(), boot_shell_test::kStoredCount);
}

/// A namespace that does not exist yet means no counter has been stored.
// uses-cert: stamp GOLD 8358-95DF-2BF3-7CBF
TEST_F(HistoryTest, MissingNamespaceReadsAsZero)
{
    nvs_.state.faults.open = boot_shell::kEspErrNvsNotFound;
    EXPECT_EQ(storedCount().value(), boot_shell::kNoStoredCount);
}

/// A namespace that fails to open is a read failure, never a zero count.
// uses-cert: stamp GOLD 973A-81F5-E0FE-B1F5
TEST_F(HistoryTest, FailedOpenIsReadFailed)
{
    static_cast<void>(storeKnownCount());
    nvs_.state.faults.open = boot_shell_test::kEspErrNvsFailed;
    const auto counted = storedCount();
    ASSERT_FALSE(counted.has_value());
    EXPECT_EQ(counted.error(), HistoryError::ReadFailed);
}

/// A value that fails to read is a read failure, never a zero count.
// uses-cert: stamp GOLD 9F25-F416-844B-3F0B
TEST_F(HistoryTest, FailedReadIsReadFailed)
{
    static_cast<void>(storeKnownCount());
    nvs_.state.faults.get = boot_shell_test::kEspErrNvsFailed;
    const auto counted = storedCount();
    ASSERT_FALSE(counted.has_value());
    EXPECT_EQ(counted.error(), HistoryError::ReadFailed);
}

/// A key that was never written reads as zero: the storage works, the value
/// is simply absent.
// uses-cert: stamp GOLD 3DBF-1714-ED03-4276
TEST_F(HistoryTest, MissingKeyReadsAsZero)
{
    nvs_.state.faults.get = boot_shell::kEspErrNvsNotFound;
    EXPECT_EQ(storedCount().value(), boot_shell::kNoStoredCount);
}

/// First boot of a new board: nothing has ever been written to NVS, so the
/// lookup answers with the NVS not-found code. That is an ordinary boot, not
/// a read failure, so the guard must continue and the counter must read zero.
// uses-cert: stamp GOLD 1CCA-1828-39DE-81FD
TEST_F(HistoryTest, FirstBootWithEmptyNvsContinues)
{
    reset_.setCauseCode(1);
    boot::BootLoopGuard guard(history_, boot::kMaxAbnormalResets);
    guard.recordBoot();
    EXPECT_EQ(guard.action(), boot::GuardAction::ContinueBoot);
    EXPECT_EQ(storedCount().value(), boot_shell::kNoStoredCount);
}

// uses-cert: stamp GOLD B24D-CD85-D196-5AA2
TEST_F(HistoryTest, ReadsOpenOnlyTheBootGuardNamespace)
{
    static_cast<void>(storedCount());
    static_cast<void>(history_.lastReset());
    for (const std::string& name : nvs_.state.openedNamespaces) {
        EXPECT_EQ(name, boot_shell::kBootGuardNamespace);
    }
    EXPECT_TRUE(nvs_.state.stored.empty());
}

// uses-cert: stamp GOLD 01A3-7342-4B69-764C
TEST_F(HistoryTest, WritesOpenOnlyTheBootGuardNamespace)
{
    static_cast<void>(storeKnownCount());
    ASSERT_FALSE(nvs_.state.openedNamespaces.empty());
    for (const std::string& name : nvs_.state.openedNamespaces) {
        EXPECT_EQ(name, boot_shell::kBootGuardNamespace);
        EXPECT_NE(name, boot::kSafeWifiNamespace);
    }
}

// uses-cert: stamp GOLD 22F2-C621-361F-35A2
TEST_F(HistoryTest, EveryStoreClosesItsSession)
{
    static_cast<void>(storeKnownCount());
    EXPECT_TRUE(nvs_.state.openSessions.empty());
    EXPECT_EQ(nvs_.state.counts.closes, 1);
}

// uses-cert: stamp GOLD 0094-592C-9CD6-8E2F
TEST_F(HistoryTest, OpenFailureIsWriteFailed)
{
    nvs_.state.faults.open = boot_shell_test::kEspErrNvsFailed;
    const auto stored = storeKnownCount();
    ASSERT_FALSE(stored.has_value());
    EXPECT_EQ(stored.error(), HistoryError::WriteFailed);
}

// uses-cert: stamp GOLD 9C3F-AEED-DA09-6182
TEST_F(HistoryTest, SetFailureIsWriteFailedAndStillCloses)
{
    nvs_.state.faults.set = boot_shell_test::kEspErrNvsFailed;
    const auto stored = storeKnownCount();
    ASSERT_FALSE(stored.has_value());
    EXPECT_EQ(stored.error(), HistoryError::WriteFailed);
    EXPECT_EQ(nvs_.state.counts.closes, 1);
}

// uses-cert: stamp GOLD 001F-982C-43E8-ECBA
TEST_F(HistoryTest, CommitFailureIsWriteFailed)
{
    nvs_.state.faults.commit = boot_shell_test::kEspErrNvsFailed;
    const auto stored = storeKnownCount();
    ASSERT_FALSE(stored.has_value());
    EXPECT_EQ(stored.error(), HistoryError::WriteFailed);
}

/// Fixture with a counter at the limit, stored by the running image.
// uses-cert: stamp GOLD C83C-50A4-B9C4-AC50
class HeldCountTest : public HistoryTest {
public:
    /// Stores the count that holds the image off.
    // uses-cert: stamp GOLD 5647-6900-B7FE-A2F1
    void SetUp() override
    {
        ASSERT_TRUE(history_.storeAbnormalCount(boot::kMaxAbnormalResets)
                        .has_value());
    }

    /// Runs one boot after a reset of the given chip code.
    // uses-cert: stamp GOLD 2C37-0E4D-FA47-7B5F
    [[nodiscard]] boot::GuardAction bootAfter(boot_shell::EspCode code)
    {
        reset_.setCauseCode(code);
        boot::BootLoopGuard guard(history_, boot::kMaxAbnormalResets);
        guard.recordBoot();
        return guard.action();
    }
};

// uses-cert: stamp GOLD 40A9-42D8-CFA2-0447
TEST_F(HistoryTest, CounterOfAnotherImageReadsAsZero)
{
    static_cast<void>(storeKnownCount());
    app_.setImageDigest(boot_shell_test::kNewImageDigest);
    EXPECT_EQ(storedCount().value(), boot_shell::kNoStoredCount);
}

/// An update whose restart finds the count at the limit is tried in full.
// uses-cert: stamp GOLD 84EC-25C7-28FA-76E1
TEST_F(HeldCountTest, NewImageGetsAFullTrial)
{
    app_.setImageDigest(boot_shell_test::kNewImageDigest);
    EXPECT_EQ(bootAfter(boot_shell_test::kChipSoftwareReset),
              boot::GuardAction::ContinueBoot);
    EXPECT_EQ(storedCount().value(), boot_shell::kNoStoredCount);
    for (int left = 1; left < boot::kMaxAbnormalResets; ++left) {
        EXPECT_EQ(bootAfter(boot_shell_test::kChipPanicReset),
                  boot::GuardAction::ContinueBoot);
    }
    EXPECT_EQ(bootAfter(boot_shell_test::kChipPanicReset),
              boot::GuardAction::GoToSafe);
}

/// A command or esp_restart does not free the image that was held.
// uses-cert: stamp GOLD A096-4017-341C-DB0D
TEST_F(HeldCountTest, SoftwareRestartOfTheSameImageIsCounted)
{
    EXPECT_EQ(bootAfter(boot_shell_test::kChipSoftwareReset),
              boot::GuardAction::GoToSafe);
    EXPECT_EQ(storedCount().value(), boot::kMaxAbnormalResets);
}

/// The record of the earlier format has no image: it is nobody's count, and
/// the boot that finds it binds the counter, so the limit is still reached.
// uses-cert: stamp GOLD 1AC3-A255-03E9-8DA8
TEST_F(HistoryTest, RecordWithoutImageIsAnotherImage)
{
    nvs_.state.stored[boot_shell_test::kStoredCountEntry] =
        boot::kMaxAbnormalResets;
    EXPECT_EQ(storedCount().value(), boot_shell::kNoStoredCount);
    static_cast<void>(history_.storeAbnormalCount(1));
    EXPECT_EQ(storedCount().value(), 1);
    EXPECT_TRUE(nvs_.state.blobs.values.contains(
        boot_shell_test::kStoredImageEntry));
}

// uses-cert: stamp GOLD A2B6-085A-D81C-F272
TEST_F(HistoryTest, TruncatedImageRecordIsAnotherImage)
{
    static_cast<void>(storeKnownCount());
    nvs_.state.blobs.values[boot_shell_test::kStoredImageEntry].resize(1);
    EXPECT_EQ(storedCount().value(), boot_shell::kNoStoredCount);
}

// uses-cert: stamp GOLD CEE9-540A-8B70-CBBB
TEST_F(HistoryTest, ImageRecordTooLongIsAnotherImage)
{
    static_cast<void>(storeKnownCount());
    nvs_.state.blobs.values[boot_shell_test::kStoredImageEntry].resize(
        core::Sha256Tag::kLength + 1);
    EXPECT_EQ(storedCount().value(), boot_shell::kNoStoredCount);
}

// uses-cert: stamp GOLD 1109-FA41-0EF1-38E7
TEST_F(HistoryTest, ImageIsWrittenOnlyWhenItChanges)
{
    static_cast<void>(storeKnownCount());
    const int first = nvs_.state.counts.writes;
    static_cast<void>(storeKnownCount());
    EXPECT_LT(nvs_.state.counts.writes - first, first);
}

/// A counter that cannot be bound to its image was not stored.
// uses-cert: stamp GOLD 8B26-B112-6206-2BB2
TEST_F(HistoryTest, ImageWriteFailureIsWriteFailed)
{
    nvs_.state.faults.setBlob = boot_shell_test::kEspErrNvsFailed;
    const auto stored = storeKnownCount();
    ASSERT_FALSE(stored.has_value());
    EXPECT_EQ(stored.error(), HistoryError::WriteFailed);
    EXPECT_EQ(nvs_.state.counts.closes, 1);
}

// uses-cert: stamp GOLD F878-ACA8-D9E0-EEAF
TEST_F(HistoryTest, BrownoutCountIsZeroWhenNothingIsStored)
{
    EXPECT_EQ(history_.brownoutCount().value(), boot_shell::kNoStoredCount);
}

/// The counter is of the power supply: an update does not clear it.
// uses-cert: stamp GOLD 7B08-E8BA-B578-E18C
TEST_F(HistoryTest, BrownoutCountSurvivesAnotherImage)
{
    EXPECT_TRUE(history_.storeBrownoutCount(boot_shell_test::kStoredCount)
                    .has_value());
    app_.setImageDigest(boot_shell_test::kNewImageDigest);
    EXPECT_EQ(history_.brownoutCount().value(),
              boot_shell_test::kStoredCount);
}

// uses-cert: stamp GOLD 058B-1A24-C8DF-04D7
TEST_F(HistoryTest, BrownoutCountStaysInTheBootGuardNamespace)
{
    static_cast<void>(history_.storeBrownoutCount(1));
    ASSERT_FALSE(nvs_.state.openedNamespaces.empty());
    for (const std::string& name : nvs_.state.openedNamespaces) {
        EXPECT_EQ(name, boot_shell::kBootGuardNamespace);
    }
    EXPECT_TRUE(nvs_.state.openSessions.empty());
}

// uses-cert: stamp GOLD 976D-9AD3-E94D-FC12
TEST_F(HistoryTest, BrownoutStoreFailuresAreWriteFailed)
{
    nvs_.state.faults.commit = boot_shell_test::kEspErrNvsFailed;
    EXPECT_FALSE(history_.storeBrownoutCount(1).has_value());
    nvs_.state.faults.set = boot_shell_test::kEspErrNvsFailed;
    EXPECT_FALSE(history_.storeBrownoutCount(1).has_value());
    nvs_.state.faults.open = boot_shell_test::kEspErrNvsFailed;
    EXPECT_FALSE(history_.storeBrownoutCount(1).has_value());
}

// uses-cert: stamp GOLD 25CE-C492-6AB7-A210
TEST_F(HistoryTest, FailedBrownoutReadIsReadFailed)
{
    static_cast<void>(history_.storeBrownoutCount(1));
    nvs_.state.faults.get = boot_shell_test::kEspErrNvsFailed;
    EXPECT_FALSE(history_.brownoutCount().has_value());
}

}  // namespace
