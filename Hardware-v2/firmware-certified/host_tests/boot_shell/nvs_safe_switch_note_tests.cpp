// uses-cert: stamp-file GOLD DE16-0BC7-EE4E-8F1A
/// @file
/// Tests of the note of the last switch to the safe image: one byte in the
/// boot guard's NVS namespace, never erased.

#include <algorithm>

#include <gtest/gtest.h>

#include "boot_shell/esp_constants.hpp"
#include "boot_shell/nvs_safe_switch_note.hpp"
#include "boot_shell/shell_constants.hpp"
#include "fake_esp_nvs_api.hpp"
#include "shell_test_constants.hpp"

namespace {

using boot::HistoryError;
using boot::SafeSwitchReason;

/// A note over the fake NVS seam.
// uses-cert: stamp GOLD 7BC6-0EEA-C125-5588
class SwitchNoteTest : public ::testing::Test {
public:
    /// NVS seam, which records the namespaces opened.
    boot_shell_test::FakeEspNvsApi nvs_;

    /// Note under test.
    boot_shell::NvsSafeSwitchNote note_{nvs_};
};

// uses-cert: stamp GOLD 26F9-3409-E140-916C
TEST_F(SwitchNoteTest, NothingStoredIsNothingNoted)
{
    EXPECT_EQ(note_.read().value(), std::nullopt);
    nvs_.state.faults.open = boot_shell::kEspErrNvsNotFound;
    EXPECT_EQ(note_.read().value(), std::nullopt);
}

// uses-cert: stamp GOLD 8D49-EC25-7D28-AFAC
TEST_F(SwitchNoteTest, ARecordIsReadBackAndCommitted)
{
    ASSERT_TRUE(note_.record(SafeSwitchReason::BootButton).has_value());
    ASSERT_TRUE(note_.record(SafeSwitchReason::GuardUnreadable).has_value());
    EXPECT_EQ(note_.read().value(), SafeSwitchReason::GuardUnreadable);
    EXPECT_EQ(nvs_.state.blobs.commits, 2);
}

// uses-cert: stamp GOLD 13A6-0DAB-D244-977F
TEST_F(SwitchNoteTest, OnlyTheGuardNamespaceIsUsed)
{
    ASSERT_TRUE(note_.record(SafeSwitchReason::Requested).has_value());
    static_cast<void>(note_.read());
    const auto& opened = nvs_.state.openedNamespaces;
    EXPECT_FALSE(opened.empty());
    EXPECT_TRUE(std::ranges::all_of(opened, [](const auto& name) {
        return name == boot_shell::kBootGuardNamespace;
    }));
    EXPECT_TRUE(nvs_.state.openSessions.empty());
}

// uses-cert: stamp GOLD BC72-7A4F-260E-15D0
TEST_F(SwitchNoteTest, AFailedReadOrABadNoteIsReadFailed)
{
    ASSERT_TRUE(note_.record(SafeSwitchReason::Requested).has_value());
    nvs_.state.faults.get = boot_shell_test::kEspErrNvsFailed;
    EXPECT_EQ(note_.read(), std::unexpected(HistoryError::ReadFailed));
    nvs_.state.faults.get = boot_shell::kEspErrNvsInvalidLength;
    EXPECT_EQ(note_.read(), std::unexpected(HistoryError::ReadFailed));
    nvs_.state.faults.open = boot_shell_test::kEspErrNvsFailed;
    EXPECT_EQ(note_.read(), std::unexpected(HistoryError::ReadFailed));
}

/// A byte written by a newer firmware names no reason of this one.
// uses-cert: stamp GOLD A65F-6364-477F-EC06
TEST_F(SwitchNoteTest, AnUnknownByteIsReadFailed)
{
    const auto next = static_cast<SafeSwitchReason>(
        static_cast<std::uint8_t>(SafeSwitchReason::Rollback) + 1);
    ASSERT_TRUE(note_.record(next).has_value());

    EXPECT_EQ(note_.read(), std::unexpected(HistoryError::ReadFailed));
}

// uses-cert: stamp GOLD D223-3575-ACC0-FB34
TEST_F(SwitchNoteTest, AFailedStoreOrCommitIsWriteFailed)
{
    const auto failed = std::unexpected(HistoryError::WriteFailed);
    nvs_.state.faults.setBlob = boot_shell_test::kEspErrNvsFailed;
    EXPECT_EQ(note_.record(SafeSwitchReason::Requested), failed);
    nvs_.state.faults.setBlob = boot_shell::kEspOk;
    nvs_.state.faults.commit = boot_shell_test::kEspErrNvsFailed;
    EXPECT_EQ(note_.record(SafeSwitchReason::Requested), failed);
    nvs_.state.faults.commit = boot_shell::kEspOk;
    nvs_.state.faults.open = boot_shell_test::kEspErrNvsFailed;
    EXPECT_EQ(note_.record(SafeSwitchReason::Requested), failed);
}

}  // namespace

// uses-cert: stamp GOLD 6A46-3164-1FA7-7A14
TEST_F(SwitchNoteTest, TheRejectionAndTheRollbackAreReadBack)
{
    for (const auto reason :
         {SafeSwitchReason::Rejected, SafeSwitchReason::Rollback}) {
        ASSERT_TRUE(note_.record(reason).has_value());
        EXPECT_EQ(note_.read().value(), reason);
    }
}
