// uses-cert: stamp-file GOLD CE19-A423-4BBD-E143
/// @file
/// Tests of the reset history: the reset kind from the chip code, and the
/// abnormal-reset counter in the boot guard's NVS namespace only.
#include <cstdint>
#include <string>

#include <gtest/gtest.h>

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
// uses-cert: stamp GOLD 99A3-2B51-092E-F7F8
class HistoryTest : public ::testing::Test {
public:
    /// Reset seam, set by the test to the chip code it wants.
    boot_shell_test::FakeEspResetApi reset_;

    /// NVS seam, which records the namespaces opened.
    boot_shell_test::FakeEspNvsApi nvs_;

    /// History under test.
    boot_shell::NvsResetHistory history_{reset_, nvs_};

    /// Reads the counter back through the history.
    // uses-cert: stamp GOLD 2CA7-51E1-86EF-F60E
    [[nodiscard]] std::uint8_t storedCount()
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

// uses-cert: stamp GOLD FABD-8C48-BA1F-8B0D
TEST_F(HistoryTest, AbnormalCountIsZeroWhenNothingIsStored)
{
    EXPECT_EQ(storedCount(), boot_shell::kNoStoredCount);
}

// uses-cert: stamp GOLD A5B8-8342-9600-98C3
TEST_F(HistoryTest, StoredCountIsReadBack)
{
    EXPECT_TRUE(storeKnownCount().has_value());
    EXPECT_EQ(storedCount(), boot_shell_test::kStoredCount);
}

// uses-cert: stamp GOLD C114-B110-54B2-E51A
TEST_F(HistoryTest, FailedOpenReadsAsZero)
{
    static_cast<void>(storeKnownCount());
    nvs_.state.faults.open = boot_shell_test::kEspErrNvsFailed;
    EXPECT_EQ(storedCount(), boot_shell::kNoStoredCount);
}

// uses-cert: stamp GOLD E50B-D82B-BF34-113B
TEST_F(HistoryTest, FailedReadReadsAsZero)
{
    static_cast<void>(storeKnownCount());
    nvs_.state.faults.get = boot_shell_test::kEspErrNvsFailed;
    EXPECT_EQ(storedCount(), boot_shell::kNoStoredCount);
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

// uses-cert: stamp GOLD 000D-9F81-7F3D-E46C
TEST_F(HistoryTest, EveryStoreClosesItsSession)
{
    static_cast<void>(storeKnownCount());
    EXPECT_TRUE(nvs_.state.openSessions.empty());
    EXPECT_EQ(nvs_.state.closes, 1);
}

// uses-cert: stamp GOLD 98FD-3E99-5936-2755
TEST_F(HistoryTest, OpenFailureIsWriteFailed)
{
    nvs_.state.faults.open = boot_shell_test::kEspErrNvsFailed;
    const auto stored = storeKnownCount();
    ASSERT_FALSE(stored.has_value());
    EXPECT_EQ(stored.error(), HistoryError::WriteFailed);
}

// uses-cert: stamp GOLD 527D-63C2-18B9-C158
TEST_F(HistoryTest, SetFailureIsWriteFailedAndStillCloses)
{
    nvs_.state.faults.set = boot_shell_test::kEspErrNvsFailed;
    const auto stored = storeKnownCount();
    ASSERT_FALSE(stored.has_value());
    EXPECT_EQ(stored.error(), HistoryError::WriteFailed);
    EXPECT_EQ(nvs_.state.closes, 1);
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
