// uses-cert: stamp-file GOLD DC76-8A4A-50F1-1397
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
// uses-cert: stamp GOLD 65DE-D260-724A-8303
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
    // uses-cert: stamp GOLD CADA-6E4B-D995-39E3
    [[nodiscard]] std::expected<std::uint8_t, HistoryError> storedCount()
    {
        return history_.abnormalCount();
    }

    /// Stores the count the tests use, and returns the outcome.
    // uses-cert: stamp GOLD B550-CACD-E911-F678
    [[nodiscard]] std::expected<void, HistoryError> storeKnownCount()
    {
        return history_.storeAbnormalCount(boot_shell_test::kStoredCount);
    }
};

// uses-cert: stamp GOLD E01C-3A56-649E-74B1
TEST_F(HistoryTest, UnknownChipCodesAreOther)
{
    reset_.setCauseCode(boot_shell_test::kUnknownChipCode);
    EXPECT_EQ(history_.lastReset(), ResetKind::Other);
    reset_.setCauseCode(boot_shell_test::kNegativeChipCode);
    EXPECT_EQ(history_.lastReset(), ResetKind::Other);
}

// uses-cert: stamp GOLD 3334-6D2E-7BF6-B1CD
TEST_F(HistoryTest, PowerOnChipCodeIsPowerOn)
{
    reset_.setCauseCode(1);
    EXPECT_EQ(history_.lastReset(), ResetKind::PowerOn);
}

// uses-cert: stamp GOLD 6BB0-1CBF-7849-3386
TEST_F(HistoryTest, AbnormalCountIsZeroWhenNothingIsStored)
{
    EXPECT_EQ(storedCount().value(), boot_shell::kNoStoredCount);
}

// uses-cert: stamp GOLD 87BF-F0B6-DB6F-5935
TEST_F(HistoryTest, StoredCountIsReadBack)
{
    EXPECT_TRUE(storeKnownCount().has_value());
    EXPECT_EQ(storedCount().value(), boot_shell_test::kStoredCount);
}

/// A namespace that does not exist yet means no counter has been stored.
// uses-cert: stamp GOLD 5007-9D4E-6B57-5954
TEST_F(HistoryTest, MissingNamespaceReadsAsZero)
{
    nvs_.state.faults.open = boot_shell::kEspErrNvsNotFound;
    EXPECT_EQ(storedCount().value(), boot_shell::kNoStoredCount);
}

/// A namespace that fails to open is a read failure, never a zero count.
// uses-cert: stamp GOLD FB60-E28A-A2CA-EE92
TEST_F(HistoryTest, FailedOpenIsReadFailed)
{
    static_cast<void>(storeKnownCount());
    nvs_.state.faults.open = boot_shell_test::kEspErrNvsFailed;
    const auto counted = storedCount();
    ASSERT_FALSE(counted.has_value());
    EXPECT_EQ(counted.error(), HistoryError::ReadFailed);
}

/// A value that fails to read is a read failure, never a zero count.
// uses-cert: stamp GOLD 4A20-C9C7-6BA7-E6D7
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
// uses-cert: stamp GOLD B718-7475-7D13-E7A6
TEST_F(HistoryTest, MissingKeyReadsAsZero)
{
    nvs_.state.faults.get = boot_shell::kEspErrNvsNotFound;
    EXPECT_EQ(storedCount().value(), boot_shell::kNoStoredCount);
}

/// First boot of a new board: nothing has ever been written to NVS, so the
/// lookup answers with the NVS not-found code. That is an ordinary boot, not
/// a read failure, so the guard must continue and the counter must read zero.
// uses-cert: stamp GOLD 9087-F5A8-7CDA-0727
TEST_F(HistoryTest, FirstBootWithEmptyNvsContinues)
{
    reset_.setCauseCode(1);
    boot::BootLoopGuard guard(history_, boot::kMaxAbnormalResets);
    guard.recordBoot();
    EXPECT_EQ(guard.action(), boot::GuardAction::ContinueBoot);
    EXPECT_EQ(storedCount().value(), boot_shell::kNoStoredCount);
}

// uses-cert: stamp GOLD 7395-2E3E-762C-249E
TEST_F(HistoryTest, ReadsOpenOnlyTheBootGuardNamespace)
{
    static_cast<void>(storedCount());
    static_cast<void>(history_.lastReset());
    for (const std::string& name : nvs_.state.openedNamespaces) {
        EXPECT_EQ(name, boot_shell::kBootGuardNamespace);
    }
    EXPECT_TRUE(nvs_.state.stored.empty());
}

// uses-cert: stamp GOLD 6D20-8714-2C4E-220E
TEST_F(HistoryTest, WritesOpenOnlyTheBootGuardNamespace)
{
    static_cast<void>(storeKnownCount());
    ASSERT_FALSE(nvs_.state.openedNamespaces.empty());
    for (const std::string& name : nvs_.state.openedNamespaces) {
        EXPECT_EQ(name, boot_shell::kBootGuardNamespace);
        EXPECT_NE(name, boot::kSafeWifiNamespace);
    }
}

// uses-cert: stamp GOLD B229-864C-CD02-CE3E
TEST_F(HistoryTest, EveryStoreClosesItsSession)
{
    static_cast<void>(storeKnownCount());
    EXPECT_TRUE(nvs_.state.openSessions.empty());
    EXPECT_EQ(nvs_.state.counts.closes, 1);
}

// uses-cert: stamp GOLD 98FD-3E99-5936-2755
TEST_F(HistoryTest, OpenFailureIsWriteFailed)
{
    nvs_.state.faults.open = boot_shell_test::kEspErrNvsFailed;
    const auto stored = storeKnownCount();
    ASSERT_FALSE(stored.has_value());
    EXPECT_EQ(stored.error(), HistoryError::WriteFailed);
}

// uses-cert: stamp GOLD BEF0-C78A-EC7D-013C
TEST_F(HistoryTest, SetFailureIsWriteFailedAndStillCloses)
{
    nvs_.state.faults.set = boot_shell_test::kEspErrNvsFailed;
    const auto stored = storeKnownCount();
    ASSERT_FALSE(stored.has_value());
    EXPECT_EQ(stored.error(), HistoryError::WriteFailed);
    EXPECT_EQ(nvs_.state.counts.closes, 1);
}

// uses-cert: stamp GOLD A4BB-8743-287B-4E45
TEST_F(HistoryTest, CommitFailureIsWriteFailed)
{
    nvs_.state.faults.commit = boot_shell_test::kEspErrNvsFailed;
    const auto stored = storeKnownCount();
    ASSERT_FALSE(stored.has_value());
    EXPECT_EQ(stored.error(), HistoryError::WriteFailed);
}

/// Fixture with a counter at the limit, stored by the running image.
// uses-cert: stamp GOLD 6802-289A-8A8B-0E60
class HeldCountTest : public HistoryTest {
public:
    /// Stores the count that holds the image off.
    // uses-cert: stamp GOLD 9762-25CF-AF15-9F2B
    void SetUp() override
    {
        ASSERT_TRUE(history_.storeAbnormalCount(boot::kMaxAbnormalResets)
                        .has_value());
    }

    /// Runs one boot after a reset of the given chip code.
    // uses-cert: stamp GOLD F18A-C526-AE10-98F9
    [[nodiscard]] boot::GuardAction bootAfter(boot_shell::EspCode code)
    {
        reset_.setCauseCode(code);
        boot::BootLoopGuard guard(history_, boot::kMaxAbnormalResets);
        guard.recordBoot();
        return guard.action();
    }
};

// uses-cert: stamp GOLD 2680-CE3D-1529-8E7E
TEST_F(HistoryTest, CounterOfAnotherImageReadsAsZero)
{
    static_cast<void>(storeKnownCount());
    app_.setImageDigest(boot_shell_test::kNewImageDigest);
    EXPECT_EQ(storedCount().value(), boot_shell::kNoStoredCount);
}

/// An update whose restart finds the count at the limit is tried in full.
// uses-cert: stamp GOLD 1D3E-2657-25F9-D529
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
// uses-cert: stamp GOLD D823-B197-9D88-1747
TEST_F(HeldCountTest, SoftwareRestartOfTheSameImageIsCounted)
{
    EXPECT_EQ(bootAfter(boot_shell_test::kChipSoftwareReset),
              boot::GuardAction::GoToSafe);
    EXPECT_EQ(storedCount().value(), boot::kMaxAbnormalResets);
}

/// The record of the earlier format has no image: it is nobody's count, and
/// the boot that finds it binds the counter, so the limit is still reached.
// uses-cert: stamp GOLD 4276-D1F2-29AF-B7BE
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

// uses-cert: stamp GOLD 06A1-1A73-09A5-FCAA
TEST_F(HistoryTest, TruncatedImageRecordIsAnotherImage)
{
    static_cast<void>(storeKnownCount());
    nvs_.state.blobs.values[boot_shell_test::kStoredImageEntry].resize(1);
    EXPECT_EQ(storedCount().value(), boot_shell::kNoStoredCount);
}

// uses-cert: stamp GOLD BBC7-ACD6-FB1E-4D08
TEST_F(HistoryTest, ImageRecordTooLongIsAnotherImage)
{
    static_cast<void>(storeKnownCount());
    nvs_.state.blobs.values[boot_shell_test::kStoredImageEntry].resize(
        core::Sha256Tag::kLength + 1);
    EXPECT_EQ(storedCount().value(), boot_shell::kNoStoredCount);
}

// uses-cert: stamp GOLD 93F1-5B60-39F9-2054
TEST_F(HistoryTest, ImageIsWrittenOnlyWhenItChanges)
{
    static_cast<void>(storeKnownCount());
    const int first = nvs_.state.counts.writes;
    static_cast<void>(storeKnownCount());
    EXPECT_LT(nvs_.state.counts.writes - first, first);
}

/// A counter that cannot be bound to its image was not stored.
// uses-cert: stamp GOLD 751B-918B-163C-EE4E
TEST_F(HistoryTest, ImageWriteFailureIsWriteFailed)
{
    nvs_.state.faults.setBlob = boot_shell_test::kEspErrNvsFailed;
    const auto stored = storeKnownCount();
    ASSERT_FALSE(stored.has_value());
    EXPECT_EQ(stored.error(), HistoryError::WriteFailed);
    EXPECT_EQ(nvs_.state.counts.closes, 1);
}

// uses-cert: stamp GOLD EA08-5B41-7FD3-BF41
TEST_F(HistoryTest, BrownoutCountIsZeroWhenNothingIsStored)
{
    EXPECT_EQ(history_.brownoutCount().value(), boot_shell::kNoStoredCount);
}

/// The counter is of the power supply: an update does not clear it.
// uses-cert: stamp GOLD D543-7D00-F5C4-5940
TEST_F(HistoryTest, BrownoutCountSurvivesAnotherImage)
{
    EXPECT_TRUE(history_.storeBrownoutCount(boot_shell_test::kStoredCount)
                    .has_value());
    app_.setImageDigest(boot_shell_test::kNewImageDigest);
    EXPECT_EQ(history_.brownoutCount().value(),
              boot_shell_test::kStoredCount);
}

// uses-cert: stamp GOLD 6839-BE60-AB48-99F8
TEST_F(HistoryTest, BrownoutCountStaysInTheBootGuardNamespace)
{
    static_cast<void>(history_.storeBrownoutCount(1));
    ASSERT_FALSE(nvs_.state.openedNamespaces.empty());
    for (const std::string& name : nvs_.state.openedNamespaces) {
        EXPECT_EQ(name, boot_shell::kBootGuardNamespace);
    }
    EXPECT_TRUE(nvs_.state.openSessions.empty());
}

// uses-cert: stamp GOLD EC5C-63B7-AA1D-3491
TEST_F(HistoryTest, BrownoutStoreFailuresAreWriteFailed)
{
    nvs_.state.faults.commit = boot_shell_test::kEspErrNvsFailed;
    EXPECT_FALSE(history_.storeBrownoutCount(1).has_value());
    nvs_.state.faults.set = boot_shell_test::kEspErrNvsFailed;
    EXPECT_FALSE(history_.storeBrownoutCount(1).has_value());
    nvs_.state.faults.open = boot_shell_test::kEspErrNvsFailed;
    EXPECT_FALSE(history_.storeBrownoutCount(1).has_value());
}

// uses-cert: stamp GOLD AB73-1BFB-5CA8-85AE
TEST_F(HistoryTest, FailedBrownoutReadIsReadFailed)
{
    static_cast<void>(history_.storeBrownoutCount(1));
    nvs_.state.faults.get = boot_shell_test::kEspErrNvsFailed;
    EXPECT_FALSE(history_.brownoutCount().has_value());
}

}  // namespace
