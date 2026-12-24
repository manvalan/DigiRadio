// uses-cert: stamp-file GOLD 76DE-35E2-BDD6-AC84
/// @file
/// Host tests of the hand-over of U3 to esp_flash over a fake of its calls.

#include <cstdint>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "external_flash_test_constants.hpp"
#include "storage_shell/esp_flash_identity.hpp"
#include "storage_shell/external_flash_attach.hpp"

namespace {

using platform::PlatformError;
using storage::JedecId;

using storage_test::kOther;
using storage_test::kProbed;
using Hz = core::Frequency<core::Hz>;

/// Records the calls and fails the ones it is told to.
// uses-cert: stamp GOLD 0E97-4835-F356-BC12
class FakeEspFlash final : public storage_shell::IEspFlashApi {
public:
    // uses-cert: stamp GOLD 05CA-41AE-8083-6473
    [[nodiscard]] platform::PlatformStatus add(Hz clock) override
    {
        clocks.push_back(clock.value());
        calls.append("add ");
        return addResult;
    }

    // uses-cert: stamp GOLD 71AA-22F9-D698-92A1
    [[nodiscard]] platform::PlatformStatus init() override
    {
        calls.append("init ");
        const bool fails = !inits.empty() && !inits.back();
        if (!inits.empty()) {
            inits.pop_back();
        }
        if (fails) {
            return std::unexpected{PlatformError::Driver};
        }
        return {};
    }

    // uses-cert: stamp GOLD 280B-6E59-36A4-F9D8
    [[nodiscard]] platform::PlatformResult<JedecId> readId() override
    {
        calls.append("id ");
        return id;
    }

    [[nodiscard]] platform::PlatformResult<storage::PartitionHandle>
    // uses-cert: stamp GOLD DFA8-272D-87F4-A472
    registerPartition(const core::FlashRegion& region,
                      const storage::PartitionLabel& label) override
    {
        calls.append("register ");
        registered.emplace_back(region, label.text());
        return handle;
    }

    // uses-cert: stamp GOLD 3948-36F5-CF53-EC50
    void remove() override { calls.append("remove "); }

    std::string calls;
    std::vector<std::int32_t> clocks;
    std::vector<std::pair<core::FlashRegion, std::string>> registered;
    platform::PlatformStatus addResult{};
    /// Outcomes of the next inits, last first; true once empty.
    std::vector<bool> inits;
    platform::PlatformResult<JedecId> id = kProbed;
    platform::PlatformResult<storage::PartitionHandle> handle =
        storage::PartitionHandle::make(&kProbed).value();
};

// uses-cert: stamp GOLD AAF8-42C3-473F-5987
TEST(ExternalFlashAttach, RegistersTheWholeU3RegionAsStorage)
{
    FakeEspFlash api;
    storage_shell::ExternalFlashAttach attach{api};
    EXPECT_TRUE(attach.attach(kProbed));
    EXPECT_EQ(api.calls, "add init id register ");
    ASSERT_EQ(api.registered.size(), 1U);
    EXPECT_EQ(api.registered.front().first, storage::kU3FsRegion);
    EXPECT_EQ(api.registered.front().second, "storage");
}

// uses-cert: stamp GOLD EE39-8684-AF27-F3A2
TEST(ExternalFlashAttach, HandsOverOnce)
{
    FakeEspFlash api;
    storage_shell::ExternalFlashAttach attach{api};
    EXPECT_TRUE(attach.attach(kProbed));
    EXPECT_TRUE(attach.attach(kProbed));
    EXPECT_EQ(api.calls, "add init id register ");
}

// uses-cert: stamp GOLD 606E-D4AF-043C-CC6A
TEST(ExternalFlashAttach, SlowsTheClockUntilThePartInitialises)
{
    FakeEspFlash api;
    api.inits = {true, false, false};
    storage_shell::ExternalFlashAttach attach{api};
    EXPECT_TRUE(attach.attach(kProbed));
    EXPECT_EQ(api.clocks, storage_test::kClocksTried);
}

// uses-cert: stamp GOLD 7F34-2625-D6C3-F8FA
TEST(ExternalFlashAttach, GivesUpWhenNoClockWorks)
{
    FakeEspFlash api;
    api.inits = {false, false, false};
    storage_shell::ExternalFlashAttach attach{api};
    EXPECT_EQ(attach.attach(kProbed).error(), PlatformError::Driver);
    EXPECT_EQ(api.calls,
              "add init remove add init remove add init remove ");
}

// uses-cert: stamp GOLD C331-5C1D-7456-3270
TEST(ExternalFlashAttach, RegistersNothingForAnotherId)
{
    FakeEspFlash api;
    api.id = kOther;
    storage_shell::ExternalFlashAttach attach{api};
    EXPECT_EQ(attach.attach(kProbed).error(), PlatformError::WrongDevice);
    EXPECT_EQ(api.calls, "add init id remove ");
}

// uses-cert: stamp GOLD F10B-6815-872E-CC0E
TEST(ExternalFlashAttach, ReleasesTheDeviceAfterEveryFailure)
{
    FakeEspFlash api;
    api.handle = std::unexpected{PlatformError::Driver};
    storage_shell::ExternalFlashAttach attach{api};
    EXPECT_EQ(attach.attach(kProbed).error(), PlatformError::Driver);
    EXPECT_EQ(api.calls, "add init id register remove ");
    api.calls.clear();
    api.id = std::unexpected{PlatformError::Timeout};
    EXPECT_EQ(attach.attach(kProbed).error(), PlatformError::Timeout);
    EXPECT_EQ(api.calls, "add init id remove ");
}

// uses-cert: stamp GOLD 9B48-2DBE-BEA6-7ADE
TEST(PartitionValues, RefuseWhatCannotBe)
{
    EXPECT_FALSE(storage::PartitionHandle::make(nullptr));
    EXPECT_FALSE(storage::PartitionLabel::make(""));
    EXPECT_FALSE(storage::PartitionLabel::make(storage_test::kLongLabel));
}

/// A U3 whose activity the test sets.
// uses-cert: stamp GOLD 5650-5996-D2F7-4F6E
class FakeActivity final : public storage::IU3Activity {
public:
    // uses-cert: stamp GOLD B31D-19F7-4C71-F75A
    [[nodiscard]] storage::U3Activity activity() const override
    {
        return now;
    }

    storage::U3Activity now{storage::U3Activity::Idle};
};

// uses-cert: stamp GOLD 1145-D8AC-57CD-4104
TEST(EspFlashIdentity, AsksTheDriverThatOwnsU3)
{
    FakeEspFlash api;
    const FakeActivity activity;
    storage_shell::EspFlashIdentity identity{api, activity};
    api.id = kOther;
    EXPECT_EQ(identity.readId(), kOther);
    EXPECT_EQ(api.calls, "id ");
}

// uses-cert: stamp GOLD 823C-90E9-73E1-0FF7
TEST(EspFlashIdentity, PassesOnTheFailureOfTheDriver)
{
    FakeEspFlash api;
    const FakeActivity activity;
    storage_shell::EspFlashIdentity identity{api, activity};
    api.id = std::unexpected{PlatformError::Driver};
    EXPECT_EQ(identity.readId().error(), PlatformError::Driver);
}

// uses-cert: stamp GOLD DE9B-900E-235F-6FCB
TEST(EspFlashIdentity, IsBusyWithoutCallingTheDriverWhileU3Erases)
{
    FakeEspFlash api;
    FakeActivity activity;
    activity.now = storage::U3Activity::Erasing;
    storage_shell::EspFlashIdentity identity{api, activity};
    EXPECT_EQ(identity.readId().error(), PlatformError::Busy);
    EXPECT_EQ(api.calls, "");
}

}  // namespace
