// uses-cert: stamp-file GOLD 0408-93A4-4718-83C8
/// @file
/// Tests of the reset history: the reset kind from the chip code, and the
/// abnormal-reset counter in the boot guard's NVS namespace only.
#include <cstdint>
#include <expected>
#include <string>

#include <gtest/gtest.h>

#include "boot/boot_constants.hpp"
#include "boot/boot_loop_guard.hpp"
#include "boot/partition_constants.hpp"
#include "boot/reset_history.hpp"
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
// uses-cert: stamp GOLD 11A8-6E64-FA33-5214
class HistoryTest : public ::testing::Test {
public:
    /// Reset seam, set by the test to the chip code it wants.
    boot_shell_test::FakeEspResetApi reset_;

    /// NVS seam, which records the namespaces opened.
    boot_shell_test::FakeEspNvsApi nvs_;

    /// History under test.
    boot_shell::NvsResetHistory history_{reset_, nvs_};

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

}  // namespace
