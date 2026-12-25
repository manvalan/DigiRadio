// uses-cert: stamp-file GOLD 512E-CACF-A184-1C93
/// @file
/// Tests of the mark in the production Wi-Fi namespace.
#include <gtest/gtest.h>

#include "boot_shell/nvs_namespaces.hpp"
#include "boot_shell/nvs_production_newer_mark.hpp"
#include "fake_esp_nvs_api.hpp"
#include "shell_test_constants.hpp"

namespace {

using boot::ProductionNewer;

// uses-cert: stamp GOLD C5AB-313D-6C9C-6EBA
class NewerMarkTest : public ::testing::Test {
protected:
    boot_shell_test::FakeEspNvsApi nvs_;
    boot_shell::NvsBlobStore blobs_{nvs_, boot_shell::kWifiProdNamespace};
    boot_shell::NvsProductionNewerMark mark_{blobs_};
};

}  // namespace

// uses-cert: stamp GOLD 166B-DFA3-0FE2-64D9
TEST_F(NewerMarkTest, NothingStoredIsNo)
{
    EXPECT_EQ(mark_.read(), ProductionNewer::No);
}

// uses-cert: stamp GOLD F3EF-7342-37D0-A27C
TEST_F(NewerMarkTest, SetIsReadBackAndCommitted)
{
    ASSERT_TRUE(mark_.set().has_value());

    EXPECT_EQ(mark_.read(), ProductionNewer::Yes);
    EXPECT_EQ(nvs_.state.blobs.commits, 1);
}

// uses-cert: stamp GOLD 1872-9B41-CCFF-7B1A
TEST_F(NewerMarkTest, ClearWritesNo)
{
    ASSERT_TRUE(mark_.set().has_value());
    ASSERT_TRUE(mark_.clear().has_value());

    EXPECT_EQ(mark_.read(), ProductionNewer::No);
    EXPECT_EQ(nvs_.state.blobs.commits, 2);
}

// uses-cert: stamp GOLD D022-D430-813C-F980
TEST_F(NewerMarkTest, AnUnreadableMarkIsNo)
{
    ASSERT_TRUE(mark_.set().has_value());
    nvs_.state.faults.open = boot_shell_test::kEspErrNvsFailed;

    EXPECT_EQ(mark_.read(), ProductionNewer::No);
}

// uses-cert: stamp GOLD 26EF-2B39-E51C-4742
TEST_F(NewerMarkTest, AFailedWriteIsReported)
{
    nvs_.state.faults.setBlob = boot_shell_test::kEspErrNvsFailed;

    EXPECT_EQ(mark_.set().error(), boot::MarkError::WriteFailed);
}
