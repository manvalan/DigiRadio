// uses-cert: stamp-file GOLD AA0F-041D-5E5A-633C
/// @file
/// Tests of the member "clock" of the health card.
#include <gtest/gtest.h>

#include <algorithm>
#include <string>

#include "fake_sntp.hpp"
#include "svc_shell/clock_health_part.hpp"

namespace {

using namespace svc_shell_test;
using svc::ClockState;
using svc::TimeSource;

/// A view that answers the status the test chose.
// uses-cert: stamp GOLD 494F-54B5-8B56-C575
class FixedView final : public svc::IClockView {
public:
    /// Sets the status answered from now on.
    // uses-cert: stamp GOLD BD6F-693C-D3D8-C0CA
    void set(const svc::ClockStatus& status) { status_ = status; }

    // uses-cert: stamp GOLD 15BA-3BE9-7B24-0459
    std::expected<svc::LocalTime, svc::ClockError> now(
        core::Instant<core::ms>) const override
    {
        return std::unexpected(svc::ClockError::NotSynced);
    }

    // uses-cert: stamp GOLD 05E9-538D-EC65-F0A6
    std::expected<svc::UtcTime, svc::ClockError> utc(
        core::Instant<core::ms>) const override
    {
        return std::unexpected(svc::ClockError::NotSynced);
    }

    // uses-cert: stamp GOLD 5C0E-97C7-DD04-3189
    svc::ClockStatus status(core::Instant<core::ms>) const override
    {
        return status_;
    }

private:
    svc::ClockStatus status_{ClockState::NotSynced, {}, {}};
};

/// The part over the doubles.
// uses-cert: stamp GOLD BE9C-614F-4543-BF72
struct Rig {
    FixedView view;
    FakeSntpApi api;
    StillClock clock;
    svc_shell::SntpTimeSource sntp{api, clock};
    svc_shell::ClockHealthPart part{view, sntp, clock};

    /// The value of the member.
    // uses-cert: stamp GOLD EDA4-779B-BA9F-0F1B
    [[nodiscard]] std::string value() const
    {
        return part.renderValue().value_or("");
    }
};

/// A synchronized status of that source and age.
// uses-cert: stamp GOLD D75A-4526-F836-82F0
svc::ClockStatus synced(TimeSource source, std::int64_t age)
{
    return {ClockState::Synced, source, core::Delay<core::s>{age}};
}

/// A source and the word the card writes for it.
// uses-cert: stamp GOLD 67B9-955A-4C02-D356
struct SourceWord {
    TimeSource source;
    const char* word;
};

constexpr SourceWord kSourceWords[] = {{TimeSource::Network, "net"},
                                       {TimeSource::Dab, "dab"},
                                       {TimeSource::App, "app"},
                                       {TimeSource::Retained, "ret"}};

// uses-cert: stamp GOLD 2BFC-D0B8-66E2-036C
TEST(ClockHealthPart, IsTheMemberClock)
{
    const Rig rig;
    EXPECT_EQ(rig.part.name(), "clock");
}

// uses-cert: stamp GOLD FFA5-8A30-CB33-065C
TEST(ClockHealthPart, SaysThereIsNoTime)
{
    const Rig rig;
    EXPECT_EQ(rig.value(),
              R"({"st":"none","src":null,"age":null,"ntp":"off","bad":0})");
}

// uses-cert: stamp GOLD 1779-D932-7BC6-B36B
TEST(ClockHealthPart, ShowsStateSourceAgeAndClient)
{
    Rig rig;
    rig.view.set(synced(TimeSource::Network, kShownAgeSeconds));
    ASSERT_TRUE(rig.sntp.start().has_value());
    EXPECT_EQ(rig.value(),
              R"({"st":"sync","src":"net","age":12,"ntp":"on","bad":0})");
}

// uses-cert: stamp GOLD 8C4C-2379-E153-D2C0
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

// uses-cert: stamp GOLD 7B68-3C45-56CC-E6F4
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
