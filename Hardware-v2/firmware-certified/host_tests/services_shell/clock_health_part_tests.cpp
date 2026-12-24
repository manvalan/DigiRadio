// uses-cert: stamp-file GOLD C292-07ED-2653-8DB9
/// @file
/// Tests of the member "clock" of the health card.
#include <gtest/gtest.h>

#include <algorithm>
#include <string>

#include "../section_text.hpp"
#include "fake_sntp.hpp"
#include "svc_shell/clock_health_part.hpp"

namespace {

using namespace svc_shell_test;
using svc::ClockState;
using svc::TimeSource;

/// A view that answers the status the test chose.
// uses-cert: stamp GOLD 6E69-F64E-2291-8CAB
class FixedView final : public svc::IClockView {
public:
    /// Sets the status answered from now on.
    // uses-cert: stamp GOLD E1BD-F44F-637C-F9B6
    void set(const svc::ClockStatus& status) { status_ = status; }

    // uses-cert: stamp GOLD 33DB-F625-73F9-EB5C
    std::expected<svc::LocalTime, svc::ClockError> now(
        core::Instant<core::ms>) const override
    {
        return std::unexpected(svc::ClockError::NotSynced);
    }

    // uses-cert: stamp GOLD 1262-90F4-CDCC-94EE
    std::expected<svc::UtcTime, svc::ClockError> utc(
        core::Instant<core::ms>) const override
    {
        return std::unexpected(svc::ClockError::NotSynced);
    }

    // uses-cert: stamp GOLD 1914-F084-EB8E-FF5C
    svc::ClockStatus status(core::Instant<core::ms>) const override
    {
        return status_;
    }

private:
    svc::ClockStatus status_{ClockState::NotSynced, {}, {}};
};

/// The part over the doubles.
// uses-cert: stamp GOLD 8E6C-2EA2-11A8-1CDC
struct Rig {
    FixedView view;
    FakeSntpApi api;
    StillClock clock;
    svc_shell::SntpTimeSource sntp{api, clock};
    svc_shell::ClockHealthPart part{view, sntp, clock};

    /// The value of the member.
    // uses-cert: stamp GOLD 9D04-274C-8694-F1EF
    [[nodiscard]] std::string value() const
    {
        return boot_test::textOf(part.renderValue()).value_or("");
    }
};

/// A synchronized status of that source and age.
// uses-cert: stamp GOLD AA50-6395-196D-4A79
svc::ClockStatus synced(TimeSource source, std::int64_t age)
{
    return {ClockState::Synced, source, core::Delay<core::s>{age}};
}

/// A source and the word the card writes for it.
// uses-cert: stamp GOLD 1A70-3AEE-40FB-972E
struct SourceWord {
    TimeSource source;
    const char* word;
};

constexpr SourceWord kSourceWords[] = {{TimeSource::Network, "net"},
                                       {TimeSource::Dab, "dab"},
                                       {TimeSource::App, "app"},
                                       {TimeSource::Retained, "ret"}};

// uses-cert: stamp GOLD FD1A-B17F-7048-E489
TEST(ClockHealthPart, IsTheMemberClock)
{
    const Rig rig;
    EXPECT_EQ(rig.part.name().text(), "clock");
}

// uses-cert: stamp GOLD 26B2-7A45-6821-2722
TEST(ClockHealthPart, SaysThereIsNoTime)
{
    const Rig rig;
    EXPECT_EQ(rig.value(),
              R"({"st":"none","src":null,"age":null,"ntp":"off","bad":0})");
}

// uses-cert: stamp GOLD 4404-AC0C-DA3F-07C3
TEST(ClockHealthPart, ShowsStateSourceAgeAndClient)
{
    Rig rig;
    rig.view.set(synced(TimeSource::Network, kShownAgeSeconds));
    ASSERT_TRUE(rig.sntp.start().has_value());
    EXPECT_EQ(rig.value(),
              R"({"st":"sync","src":"net","age":12,"ntp":"on","bad":0})");
}

// uses-cert: stamp GOLD 15EE-E653-6D11-A7FA
TEST(ClockHealthPart, NamesEverySource)
{
    Rig rig;
    for (const SourceWord& row : kSourceWords) {
        rig.view.set(synced(row.source, kShownAgeSeconds));
        const std::string member =
            std::string{"\"src\":\""} + row.word + "\"";
        EXPECT_NE(rig.value().find(member), std::string::npos) << row.word;
    }
}

// uses-cert: stamp GOLD 2A80-DC70-7CE6-1AE9
TEST(ClockHealthPart, StaysInItsShareWithEveryValueAtItsLongest)
{
    Rig rig;
    rig.api.refuse();
    EXPECT_FALSE(rig.sntp.start().has_value());
    for (int count = 0; count < kManyInvalidTimes; ++count) {
        rig.sntp.onInvalidTime();
    }
    rig.view.set({ClockState::Holdover, TimeSource::Retained,
                  core::Delay<core::s>{kHugeAgeSeconds}});
    EXPECT_EQ(rig.value(),
              R"({"st":"hold","src":"ret","age":9999999,)"
              R"("ntp":"fail","bad":999})");
    EXPECT_LE(rig.value().size(), kClockPartValueBytes);
}

}  // namespace
