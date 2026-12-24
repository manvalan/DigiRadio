// uses-cert: stamp-file GOLD 0D9A-34C8-F041-A03F
/// @file
/// Tests of the saved speaker in NVS.
#include <gtest/gtest.h>

#include <string>

#include "boot_shell/esp_constants.hpp"
#include "boot_shell/nvs_namespaces.hpp"
#include "bt1058/bt_speaker_lines.hpp"
#include "bt_api/bt_api_constants.hpp"
#include "bt_api/bt_speaker_nvs_store.hpp"
#include "fake_esp_nvs_api.hpp"

namespace {

constexpr char kWhere[] = "dr_bt/speaker";

// uses-cert: stamp GOLD FB36-26B2-7812-5B60
class BtSpeakerNvsStoreTest : public ::testing::Test {
protected:
    boot_shell_test::FakeEspNvsApi nvs_;
    bt_api::BtSpeakerNvsStore store_{nvs_, boot_shell::kBluetoothNamespace};
    bt1058::BtSavedSpeaker speaker_{
        *bt1058::parseBtMac("000C8A000001"), "Bose Solo 2"};
};

// uses-cert: stamp GOLD 3C66-DF55-9AB4-7BC9
TEST_F(BtSpeakerNvsStoreTest, TheNamespaceMayBeWritten)
{
    EXPECT_TRUE(boot_shell::isProductionNamespace("dr_bt"));
}

// uses-cert: stamp GOLD 97AF-94EB-2F4D-DCD9
TEST_F(BtSpeakerNvsStoreTest, WhatIsWrittenComesBack)
{
    ASSERT_TRUE(store_.write(speaker_).has_value());
    const auto saved = store_.saved();
    ASSERT_TRUE(saved && saved->has_value());
    EXPECT_EQ((*saved)->mac, speaker_.mac);
    EXPECT_EQ((*saved)->name, speaker_.name);
    EXPECT_EQ(store_.address(), speaker_.mac);
}

// uses-cert: stamp GOLD B527-3B43-B544-EFD4
TEST_F(BtSpeakerNvsStoreTest, ALongNameIsCutAndAnEmptyOneKept)
{
    speaker_.name.assign(bt_api::kSpeakerNameMax + 1, 'x');
    ASSERT_TRUE(store_.write(speaker_).has_value());
    EXPECT_EQ((*store_.saved())->name.size(), bt_api::kSpeakerNameMax);
    speaker_.name.clear();
    ASSERT_TRUE(store_.write(speaker_).has_value());
    EXPECT_TRUE((*store_.saved())->name.empty());
}

// uses-cert: stamp GOLD A8F0-EF60-AB24-5125
TEST_F(BtSpeakerNvsStoreTest, ErasingForgetsAndIsNeverAnErrorTwice)
{
    ASSERT_TRUE(store_.write(speaker_).has_value());
    EXPECT_TRUE(store_.erase().has_value());
    EXPECT_TRUE(store_.erase().has_value());
    EXPECT_FALSE(store_.address().has_value());
}

// uses-cert: stamp GOLD BAA3-8B3F-EAD4-0E7A
TEST_F(BtSpeakerNvsStoreTest, ABrokenBlobIsNoSpeaker)
{
    ASSERT_TRUE(store_.write(speaker_).has_value());
    auto& blob = nvs_.state.blobs.values[kWhere];
    blob.pop_back();
    EXPECT_FALSE(store_.saved()->has_value());
    blob.assign(1, bt_api::kSpeakerBlobVersion);
    EXPECT_FALSE(store_.saved()->has_value());
    ASSERT_TRUE(store_.write(speaker_).has_value());
    nvs_.state.blobs.values[kWhere].front() += 1;
    EXPECT_FALSE(store_.saved()->has_value());
    nvs_.state.blobs.values[kWhere].assign(bt_api::kSpeakerBlobMax + 1, 0);
    EXPECT_FALSE(store_.saved()->has_value());
}

// uses-cert: stamp GOLD 1C87-8927-058C-5D87
TEST_F(BtSpeakerNvsStoreTest, AFailedWriteIsSaid)
{
    nvs_.state.faults.commit = boot_shell::kEspFail;
    EXPECT_FALSE(store_.write(speaker_).has_value());
}

}  // namespace
