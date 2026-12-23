// uses-cert: stamp-file GOLD AA16-22B5-890E-58DB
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
// uses-cert: stamp GOLD E4E2-B6B2-720B-F27D
class RejectNoteTest : public ::testing::Test {
public:
    /// NVS seam, which records the namespaces opened.
    boot_shell_test::FakeEspNvsApi nvs_;

    /// App seam, whose digest a test changes to stand for another image.
    boot_shell_test::FakeEspAppApi app_;

    /// Note under test.
    boot_shell::NvsRejectRestartNote note_{nvs_, app_};
};

// uses-cert: stamp GOLD 6E39-F360-2C8B-2819
TEST_F(RejectNoteTest, NothingStoredIsNo)
{
    EXPECT_EQ(note_.read(), RejectRestartMade::No);
    nvs_.state.faults.open = boot_shell::kEspErrNvsNotFound;
    EXPECT_EQ(note_.read(), RejectRestartMade::No);
}

// uses-cert: stamp GOLD A89C-2A05-487D-A171
TEST_F(RejectNoteTest, ANoteOfAnotherLengthIsNo)
{
    nvs_.state.faults.get = boot_shell::kEspErrNvsInvalidLength;
    EXPECT_EQ(note_.read(), RejectRestartMade::No);
}

// uses-cert: stamp GOLD 50F2-5FB7-D546-D5D6
TEST_F(RejectNoteTest, ARecordIsReadBackAndCommitted)
{
    ASSERT_TRUE(note_.record().has_value());
    EXPECT_EQ(note_.read(), RejectRestartMade::Yes);
    EXPECT_EQ(nvs_.state.blobs.commits, 1);
}

// uses-cert: stamp GOLD DEEF-989D-A716-5609
TEST_F(RejectNoteTest, TheNoteOfAnotherImageIsNo)
{
    ASSERT_TRUE(note_.record().has_value());
    const std::array<std::uint8_t, core::Sha256Tag::kLength> other{};
    app_.setImageDigest(core::Sha256Digest{other});
    EXPECT_EQ(note_.read(), RejectRestartMade::No);
}

// uses-cert: stamp GOLD DAAE-3101-84AA-49E2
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

// uses-cert: stamp GOLD 6F2A-04E6-492C-49C6
TEST_F(RejectNoteTest, AFailedOpenOrReadIsReadFailed)
{
    ASSERT_TRUE(note_.record().has_value());
    nvs_.state.faults.get = boot_shell_test::kEspErrNvsFailed;
    EXPECT_EQ(note_.read(), std::unexpected(HistoryError::ReadFailed));
    nvs_.state.faults.open = boot_shell_test::kEspErrNvsFailed;
    EXPECT_EQ(note_.read(), std::unexpected(HistoryError::ReadFailed));
}

// uses-cert: stamp GOLD 10EF-966B-4229-5A0E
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
