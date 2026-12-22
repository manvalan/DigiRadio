// uses-cert: stamp-file GOLD 51B1-5279-572F-F992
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
// uses-cert: stamp GOLD 78C2-3E69-2163-4ABF
class FakeEspFlash final : public storage_shell::IEspFlashApi {
public:
    // uses-cert: stamp GOLD 305A-F618-4DE8-9A29
    [[nodiscard]] platform::PlatformStatus add(Hz clock) override
    {
        clocks.push_back(clock.value());
        calls.append("add ");
        return addResult;
    }

    // uses-cert: stamp GOLD 116A-0CF4-4604-66E4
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

    // uses-cert: stamp GOLD 66E3-B584-634E-A0F7
    [[nodiscard]] platform::PlatformResult<JedecId> readId() override
    {
        calls.append("id ");
        return id;
    }

    [[nodiscard]] platform::PlatformResult<storage::PartitionHandle>
    // uses-cert: stamp GOLD F9A6-FC56-0493-193B
    registerPartition(const core::FlashRegion& region,
                      const storage::PartitionLabel& label) override
    {
        calls.append("register ");
        registered.emplace_back(region, label.text());
        return handle;
    }

    // uses-cert: stamp GOLD 3347-F1FC-FA94-168B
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

// uses-cert: stamp GOLD BE19-1C77-9177-C0C3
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

// uses-cert: stamp GOLD 5B9D-9F8F-9B2F-BC1E
TEST(ExternalFlashAttach, HandsOverOnce)
{
    FakeEspFlash api;
    storage_shell::ExternalFlashAttach attach{api};
    EXPECT_TRUE(attach.attach(kProbed));
    EXPECT_TRUE(attach.attach(kProbed));
    EXPECT_EQ(api.calls, "add init id register ");
}

// uses-cert: stamp GOLD 1A69-1E67-6520-75F4
TEST(ExternalFlashAttach, SlowsTheClockUntilThePartInitialises)
{
    FakeEspFlash api;
    api.inits = {true, false, false};
    storage_shell::ExternalFlashAttach attach{api};
    EXPECT_TRUE(attach.attach(kProbed));
    EXPECT_EQ(api.clocks, storage_test::kClocksTried);
}

// uses-cert: stamp GOLD 377B-CFFD-0836-A522
TEST(ExternalFlashAttach, GivesUpWhenNoClockWorks)
{
    FakeEspFlash api;
    api.inits = {false, false, false};
    storage_shell::ExternalFlashAttach attach{api};
    EXPECT_EQ(attach.attach(kProbed).error(), PlatformError::Driver);
    EXPECT_EQ(api.calls,
              "add init remove add init remove add init remove ");
}

// uses-cert: stamp GOLD 4D7B-0E34-7ED8-78DE
TEST(ExternalFlashAttach, RegistersNothingForAnotherId)
{
    FakeEspFlash api;
    api.id = kOther;
    storage_shell::ExternalFlashAttach attach{api};
    EXPECT_EQ(attach.attach(kProbed).error(), PlatformError::WrongDevice);
    EXPECT_EQ(api.calls, "add init id remove ");
}

// uses-cert: stamp GOLD 28DD-011E-5D34-6C74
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

// uses-cert: stamp GOLD A9DE-377C-8D93-6F90
TEST(PartitionValues, RefuseWhatCannotBe)
{
    EXPECT_FALSE(storage::PartitionHandle::make(nullptr));
    EXPECT_FALSE(storage::PartitionLabel::make(""));
    EXPECT_FALSE(storage::PartitionLabel::make(storage_test::kLongLabel));
}

/// A U3 whose activity the test sets.
// uses-cert: stamp GOLD 5709-7FD5-6863-16AC
class FakeActivity final : public storage::IU3Activity {
public:
    // uses-cert: stamp GOLD D255-3ED7-4D05-ABC3
    [[nodiscard]] storage::U3Activity activity() const override
    {
        return now;
    }

    storage::U3Activity now{storage::U3Activity::Idle};
};

// uses-cert: stamp GOLD D573-A0DC-24D1-48A2
TEST(EspFlashIdentity, AsksTheDriverThatOwnsU3)
{
    FakeEspFlash api;
    const FakeActivity activity;
    storage_shell::EspFlashIdentity identity{api, activity};
    api.id = kOther;
    EXPECT_EQ(identity.readId(), kOther);
    EXPECT_EQ(api.calls, "id ");
}

// uses-cert: stamp GOLD D71B-F6A2-C496-6BAF
TEST(EspFlashIdentity, PassesOnTheFailureOfTheDriver)
{
    FakeEspFlash api;
    const FakeActivity activity;
    storage_shell::EspFlashIdentity identity{api, activity};
    api.id = std::unexpected{PlatformError::Driver};
    EXPECT_EQ(identity.readId().error(), PlatformError::Driver);
}

// uses-cert: stamp GOLD 6FEA-2CBA-DE8A-AB96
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
