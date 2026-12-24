// uses-cert: stamp-file GOLD D649-5C42-BF20-47B0
/// @file
/// Tests of the note of the restart after a failed rejection: bound to the
/// running image, in the boot guard's NVS namespace only.

#include <algorithm>
#include <array>
#include <cstdint>

#include <gtest/gtest.h>

#include "boot_shell/esp_constants.hpp"
#include "boot_shell/nvs_reject_restart_note.hpp"
#include "boot_shell/shell_constants.hpp"
#include "fake_esp_board.hpp"
#include "fake_esp_nvs_api.hpp"
#include "shell_test_constants.hpp"

namespace {

using boot::HistoryError;
using boot::RejectRestartMade;

/// Test fixture: a note over the fake NVS and app seams.
// uses-cert: stamp GOLD 71D3-C171-206A-233C
class RejectNoteTest : public ::testing::Test {
public:
    /// NVS seam, which records the namespaces opened.
    boot_shell_test::FakeEspNvsApi nvs_;

    /// App seam, whose digest a test changes to stand for another image.
    boot_shell_test::FakeEspAppApi app_;

    /// Note under test.
    boot_shell::NvsRejectRestartNote note_{nvs_, app_};
};

// uses-cert: stamp GOLD 6870-8747-777C-D848
TEST_F(RejectNoteTest, NothingStoredIsNo)
{
    EXPECT_EQ(note_.read(), RejectRestartMade::No);
    nvs_.state.faults.open = boot_shell::kEspErrNvsNotFound;
    EXPECT_EQ(note_.read(), RejectRestartMade::No);
}

// uses-cert: stamp GOLD 4912-4738-C3F3-1781
TEST_F(RejectNoteTest, ANoteOfAnotherLengthIsNo)
{
    nvs_.state.faults.get = boot_shell::kEspErrNvsInvalidLength;
    EXPECT_EQ(note_.read(), RejectRestartMade::No);
}

// uses-cert: stamp GOLD C1D3-5F4A-C838-C3F9
TEST_F(RejectNoteTest, ARecordIsReadBackAndCommitted)
{
    ASSERT_TRUE(note_.record().has_value());
    EXPECT_EQ(note_.read(), RejectRestartMade::Yes);
    EXPECT_EQ(nvs_.state.blobs.commits, 1);
}

// uses-cert: stamp GOLD E47D-AC09-EB8A-3E2A
TEST_F(RejectNoteTest, TheNoteOfAnotherImageIsNo)
{
    ASSERT_TRUE(note_.record().has_value());
    const std::array<std::uint8_t, core::Sha256Tag::kLength> other{};
    app_.setImageDigest(core::Sha256Digest{other});
    EXPECT_EQ(note_.read(), RejectRestartMade::No);
}

// uses-cert: stamp GOLD 4F4E-BF01-C5A2-9B1D
TEST_F(RejectNoteTest, OnlyTheGuardNamespaceIsUsed)
{
    ASSERT_TRUE(note_.record().has_value());
    static_cast<void>(note_.read());
    const auto& opened = nvs_.state.openedNamespaces;
    EXPECT_TRUE(std::ranges::all_of(opened, [](const auto& name) {
        return name == boot_shell::kBootGuardNamespace;
    }));
    EXPECT_TRUE(nvs_.state.openSessions.empty());
}

// uses-cert: stamp GOLD 0459-A161-68D4-010A
TEST_F(RejectNoteTest, AFailedOpenOrReadIsReadFailed)
{
    ASSERT_TRUE(note_.record().has_value());
    nvs_.state.faults.get = boot_shell_test::kEspErrNvsFailed;
    EXPECT_EQ(note_.read(), std::unexpected(HistoryError::ReadFailed));
    nvs_.state.faults.open = boot_shell_test::kEspErrNvsFailed;
    EXPECT_EQ(note_.read(), std::unexpected(HistoryError::ReadFailed));
}

// uses-cert: stamp GOLD D496-305E-681F-F1A2
TEST_F(RejectNoteTest, AFailedStoreOrCommitIsWriteFailed)
{
    nvs_.state.faults.setBlob = boot_shell_test::kEspErrNvsFailed;
    EXPECT_EQ(note_.record(), std::unexpected(HistoryError::WriteFailed));
    nvs_.state.faults.setBlob = boot_shell::kEspOk;
    nvs_.state.faults.commit = boot_shell_test::kEspErrNvsFailed;
    EXPECT_EQ(note_.record(), std::unexpected(HistoryError::WriteFailed));
    nvs_.state.faults.commit = boot_shell::kEspOk;
    nvs_.state.faults.open = boot_shell_test::kEspErrNvsFailed;
    EXPECT_EQ(note_.record(), std::unexpected(HistoryError::WriteFailed));
}

}  // namespace
