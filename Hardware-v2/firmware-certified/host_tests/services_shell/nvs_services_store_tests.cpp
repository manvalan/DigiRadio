// uses-cert: stamp-file GOLD 9D21-A37B-2F63-1769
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
#include "sound_key_names.hpp"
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

// uses-cert: stamp GOLD 22DE-21B0-7617-A88A
TEST(ReadErrorOf, ABlobLongerThanTheBufferIsTooLarge)
{
    EXPECT_EQ(svc_shell::readErrorOf(BlobError::TooLarge),
              StoreError::TooLarge);
}

// uses-cert: stamp GOLD 5A95-0CE9-126B-34CC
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
// uses-cert: stamp GOLD AEB5-D4AA-EF1C-9CE2
class NvsServicesStoreFixture : public ::testing::Test {
protected:
    boot_shell_test::FakeEspNvsApi nvs_;
    svc_shell::NvsServicesStore store_{nvs_};
};

// uses-cert: stamp GOLD 1372-3875-0C4F-E1ED
TEST(NvsKeyOf, NamesEveryKeyAsStored)
{
    EXPECT_STREQ(svc_shell::nvsKeyOf(svc::StoreKey::Stations), "stations");
    EXPECT_STREQ(svc_shell::nvsKeyOf(svc::StoreKey::Playback), "playback");
    EXPECT_STREQ(svc_shell::nvsKeyOf(svc::StoreKey::Alarms), "alarms");
    EXPECT_STREQ(svc_shell::nvsKeyOf(svc::StoreKey::AudioProfiles),
                 "profiles");
    EXPECT_STREQ(svc_shell::nvsKeyOf(svc::StoreKey::AlarmJournal),
                 "alarm_journal");
}

// uses-cert: stamp GOLD 2AA3-CF5D-686E-3484
TEST(NvsKeyOf, NamesTheKeysOfTheSoundByTheirSlot)
{
    for (const auto& [key, name] : kSoundKeyNames) {
        EXPECT_EQ(svc_shell::nvsKeyOf(key), name);
    }
}

// uses-cert: stamp GOLD BC14-CABB-9459-B15B
TEST_F(NvsServicesStoreFixture, ReadsOnlyInTheServicesNamespace)
{
    ASSERT_TRUE(store_.read(kKey).has_value());

    EXPECT_EQ(nvs_.state.openedNamespaces,
              std::vector<std::string>{"dr_svc"});
    EXPECT_TRUE(nvs_.state.openSessions.empty());
}

// uses-cert: stamp GOLD 6768-80C1-700B-B975
TEST_F(NvsServicesStoreFixture, AMissingKeyReadsAsNothing)
{
    const auto value = store_.read(kKey);

    ASSERT_TRUE(value.has_value());
    EXPECT_FALSE(value->has_value());
}

// uses-cert: stamp GOLD 54F1-E8ED-6ABC-AA34
TEST_F(NvsServicesStoreFixture, ReadReturnsExactlyTheStoredBytes)
{
    nvs_.state.blobs.values[kStoredKey] = kValue;

    const auto value = store_.read(kKey);

    ASSERT_TRUE(value.has_value());
    ASSERT_TRUE(value->has_value());
    EXPECT_EQ(**value, kValue);
}

// uses-cert: stamp GOLD 43EF-A07F-1685-679E
TEST_F(NvsServicesStoreFixture, AReadFaultIsAFailedRead)
{
    nvs_.state.faults.get = boot_shell_test::kEspErrNvsFailed;

    const auto value = store_.read(kKey);

    ASSERT_FALSE(value.has_value());
    EXPECT_EQ(value.error(), StoreError::ReadFailed);
}

// uses-cert: stamp GOLD 56E9-5B44-B9C2-CD3F
TEST_F(NvsServicesStoreFixture, AStoredValueOverTheMaximumIsTooLarge)
{
    nvs_.state.blobs.values[kStoredKey].assign(
        kLongestValueBytes + 1, kValueByte);

    const auto value = store_.read(kKey);

    ASSERT_FALSE(value.has_value());
    EXPECT_EQ(value.error(), StoreError::TooLarge);
}

// uses-cert: stamp GOLD 4564-336D-56D9-797A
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

// uses-cert: stamp GOLD 47C8-D231-7C02-0654
TEST_F(NvsServicesStoreFixture, AValueOfTheMaximumLengthIsStored)
{
    const std::vector<std::uint8_t> longest(kLongestValueBytes,
                                            kValueByte);

    EXPECT_TRUE(store_.write(kKey, longest).has_value());
}

// uses-cert: stamp GOLD 1AF5-D3E7-FAD9-1610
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

// uses-cert: stamp GOLD EDCC-547B-A8F1-3B54
TEST_F(NvsServicesStoreFixture, AFailedStoreIsAFailedWrite)
{
    nvs_.state.faults.set = boot_shell_test::kEspErrNvsFailed;

    const auto written = store_.write(kKey, kValue);

    ASSERT_FALSE(written.has_value());
    EXPECT_EQ(written.error(), StoreError::WriteFailed);
}

// uses-cert: stamp GOLD 8B61-5843-B3B2-A9C8
TEST_F(NvsServicesStoreFixture, AFailedCommitIsAFailedWrite)
{
    nvs_.state.faults.commit = boot_shell_test::kEspErrNvsFailed;

    const auto written = store_.write(kKey, kValue);

    ASSERT_FALSE(written.has_value());
    EXPECT_EQ(written.error(), StoreError::WriteFailed);
}
