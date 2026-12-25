// uses-cert: stamp-file GOLD A4BE-2453-E102-463E
/// @file
/// Tests of the memory of the rolled back image, in the boot guard's NVS
/// namespace.
#include <gtest/gtest.h>

#include <array>
#include <cstdint>

#include "../sample_digest.hpp"
#include "boot_shell/esp_constants.hpp"
#include "boot_shell/nvs_rollback_seen.hpp"
#include "fake_esp_nvs_api.hpp"
#include "shell_test_constants.hpp"

namespace {

using test_digest::image;
using boot::RollbackNoted;

// uses-cert: stamp GOLD 3AC0-1A83-AE4A-5D3B
class RollbackSeenTest : public ::testing::Test {
protected:
    boot_shell_test::FakeEspNvsApi nvs_;
    boot_shell::NvsRollbackSeen seen_{nvs_};
};

}  // namespace

// uses-cert: stamp GOLD D48E-FFC7-EE1B-FB59
TEST_F(RollbackSeenTest, NothingStoredIsNo)
{
    EXPECT_EQ(seen_.read(image(1)), RollbackNoted::No);
}

// uses-cert: stamp GOLD A6CD-7E8B-6B7B-927A
TEST_F(RollbackSeenTest, TheRecordedImageAloneIsYes)
{
    ASSERT_TRUE(seen_.record(image(1)).has_value());

    EXPECT_EQ(seen_.read(image(1)), RollbackNoted::Yes);
    EXPECT_EQ(seen_.read(image(2)), RollbackNoted::No);
    EXPECT_EQ(nvs_.state.blobs.commits, 1);
}

// uses-cert: stamp GOLD BA3D-B9C0-7BD1-166C
TEST_F(RollbackSeenTest, AStorageThatCannotBeReadIsToldSo)
{
    nvs_.state.faults.open = boot_shell_test::kEspErrNvsFailed;

    EXPECT_EQ(seen_.read(image(1)).error(), boot::HistoryError::ReadFailed);
}

// uses-cert: stamp GOLD AA51-9D1F-3C61-FAE1
TEST_F(RollbackSeenTest, AFailedWriteIsReported)
{
    nvs_.state.faults.commit = boot_shell_test::kEspErrNvsFailed;

    EXPECT_EQ(seen_.record(image(1)).error(),
              boot::HistoryError::WriteFailed);
}
