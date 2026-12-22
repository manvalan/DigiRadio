// uses-cert: stamp-file GOLD F673-74ED-5EDB-91A7
/// @file
/// Tests of NvsServicesStore, over the fake NVS seam of the boot shell.

#include <cstddef>
#include <cstdint>
#include <string>
#include <type_traits>
#include <vector>

#include <gtest/gtest.h>

#include "boot_shell/esp_constants.hpp"
#include "fake_esp_nvs_api.hpp"
#include "services_shell_test_constants.hpp"
#include "shell_test_constants.hpp"
#include "svc_shell/nvs_services_store.hpp"
#include "svc_shell/services_shell_constants.hpp"

namespace {

using boot_shell::BlobError;
using svc::StoreError;
using namespace services_shell_test;

/// The key the tests read and write.
constexpr svc::StoreKey kKey = svc::StoreKey::Stations;

/// Longest value the store accepts, as a count of bytes.
constexpr auto kLongestValueBytes = static_cast<std::size_t>(
    svc_shell::kServicesBlobMaxBytes.value());

/// Bytes of the test value.
const std::vector<std::uint8_t> kValue(kValueBytes, kValueByte);

}  // namespace

// uses-cert: stamp GOLD 2904-418F-BE08-1795
TEST(ReadErrorOf, ABlobLongerThanTheBufferIsTooLarge)
{
    EXPECT_EQ(svc_shell::readErrorOf(BlobError::TooLarge),
              StoreError::TooLarge);
}

// uses-cert: stamp GOLD 8C60-ADB3-5E5B-2D62
TEST(ReadErrorOf, EveryOtherFailureIsAFailedRead)
{
    for (const auto error :
         {BlobError::NamespaceNotWritable, BlobError::OpenFailed,
          BlobError::ReadFailed, BlobError::WriteFailed,
          BlobError::CommitFailed}) {
        EXPECT_EQ(svc_shell::readErrorOf(error), StoreError::ReadFailed);
    }
}

/// Fixture: the services store over the fake NVS.
// uses-cert: stamp GOLD 595E-D44A-BFC1-90A4
class NvsServicesStoreFixture : public ::testing::Test {
protected:
    boot_shell_test::FakeEspNvsApi nvs_;
    svc_shell::NvsServicesStore store_{nvs_};
};

// uses-cert: stamp GOLD 22B2-3745-5019-3499
TEST(NvsKeyOf, NamesEveryKeyAsStored)
{
    EXPECT_STREQ(svc_shell::nvsKeyOf(svc::StoreKey::Stations), "stations");
    EXPECT_STREQ(svc_shell::nvsKeyOf(svc::StoreKey::Playback), "playback");
    EXPECT_STREQ(svc_shell::nvsKeyOf(svc::StoreKey::Alarms), "alarms");
    EXPECT_STREQ(svc_shell::nvsKeyOf(svc::StoreKey::AudioProfiles),
                 "profiles");
}

// uses-cert: stamp GOLD B281-6470-F6B4-1401
TEST_F(NvsServicesStoreFixture, ReadsOnlyInTheServicesNamespace)
{
    ASSERT_TRUE(store_.read(kKey).has_value());

    EXPECT_EQ(nvs_.state.openedNamespaces,
              std::vector<std::string>{"dr_svc"});
    EXPECT_TRUE(nvs_.state.openSessions.empty());
}

// uses-cert: stamp GOLD 6311-A05C-C328-74FC
TEST_F(NvsServicesStoreFixture, AMissingKeyReadsAsNothing)
{
    const auto value = store_.read(kKey);

    ASSERT_TRUE(value.has_value());
    EXPECT_FALSE(value->has_value());
}

// uses-cert: stamp GOLD 98D1-A178-B832-920A
TEST_F(NvsServicesStoreFixture, ReadReturnsExactlyTheStoredBytes)
{
    nvs_.state.blobs.values[kStoredKey] = kValue;

    const auto value = store_.read(kKey);

    ASSERT_TRUE(value.has_value());
    ASSERT_TRUE(value->has_value());
    EXPECT_EQ(**value, kValue);
}

// uses-cert: stamp GOLD 49E1-FB0A-D35D-8615
TEST_F(NvsServicesStoreFixture, AReadFaultIsAFailedRead)
{
    nvs_.state.faults.get = boot_shell_test::kEspErrNvsFailed;

    const auto value = store_.read(kKey);

    ASSERT_FALSE(value.has_value());
    EXPECT_EQ(value.error(), StoreError::ReadFailed);
}

// uses-cert: stamp GOLD ACAC-98CF-23EC-AE7A
TEST_F(NvsServicesStoreFixture, AStoredValueOverTheMaximumIsTooLarge)
{
    nvs_.state.blobs.values[kStoredKey].assign(
        kLongestValueBytes + 1, kValueByte);

    const auto value = store_.read(kKey);

    ASSERT_FALSE(value.has_value());
    EXPECT_EQ(value.error(), StoreError::TooLarge);
}

// uses-cert: stamp GOLD 8A27-6E5D-CFB2-B7E8
TEST_F(NvsServicesStoreFixture, AWrittenValueIsCommittedInDrSvcAndReadBack)
{
    ASSERT_TRUE(store_.write(kKey, kValue).has_value());

    const auto value = store_.read(kKey);

    EXPECT_EQ(nvs_.state.openedNamespaces,
              (std::vector<std::string>{"dr_svc", "dr_svc"}));
    EXPECT_EQ(nvs_.state.blobs.commits, 1);
    ASSERT_TRUE(value.has_value());
    ASSERT_TRUE(value->has_value());
    EXPECT_EQ(**value, kValue);
}

// uses-cert: stamp GOLD 982A-201E-4FCC-3EEB
TEST_F(NvsServicesStoreFixture, AValueOfTheMaximumLengthIsStored)
{
    const std::vector<std::uint8_t> longest(kLongestValueBytes,
                                            kValueByte);

    EXPECT_TRUE(store_.write(kKey, longest).has_value());
}

// uses-cert: stamp GOLD AF86-1915-3276-74D4
TEST_F(NvsServicesStoreFixture, AValueOverTheMaximumIsRefusedUntouched)
{
    const std::vector<std::uint8_t> tooLong(
        kLongestValueBytes + 1, kValueByte);

    const auto written = store_.write(kKey, tooLong);

    ASSERT_FALSE(written.has_value());
    EXPECT_EQ(written.error(), StoreError::TooLarge);
    EXPECT_EQ(nvs_.state.counts.writes, 0);
    EXPECT_TRUE(nvs_.state.openedNamespaces.empty());
}

// uses-cert: stamp GOLD 9A37-FECC-6B64-C790
TEST_F(NvsServicesStoreFixture, AFailedStoreIsAFailedWrite)
{
    nvs_.state.faults.set = boot_shell_test::kEspErrNvsFailed;

    const auto written = store_.write(kKey, kValue);

    ASSERT_FALSE(written.has_value());
    EXPECT_EQ(written.error(), StoreError::WriteFailed);
}

// uses-cert: stamp GOLD 1A0E-A6A8-A690-87D7
TEST_F(NvsServicesStoreFixture, AFailedCommitIsAFailedWrite)
{
    nvs_.state.faults.commit = boot_shell_test::kEspErrNvsFailed;

    const auto written = store_.write(kKey, kValue);

    ASSERT_FALSE(written.has_value());
    EXPECT_EQ(written.error(), StoreError::WriteFailed);
}
