// uses-cert: stamp-file GOLD D6E0-71F6-3B00-6CD7
/// @file
/// Host tests of the sleep members of the health and of the reason kept
/// through the restart (tasto-lungo-sonno.md, P8 and the conditions of
/// the Architetto on it).

#include <gtest/gtest.h>

#include <cstdint>
#include <optional>
#include <string>

#include "power/sleep_constants.hpp"
#include "power/sleep_health.hpp"

namespace {

using power::RetainedSleep;
using power::RetainedSleepRecord;
using power::SleepRefusal;
using power::SleepReturn;
using power::SleepShown;

/// A record that keeps what the test set.
// uses-cert: stamp GOLD 05F6-8355-1953-198E
class FakeRecord final : public power::ISleepRecord {
public:
    /// Ignored.
    // uses-cert: stamp GOLD E72D-DDBF-D066-991B
    void note(SleepReturn /*why*/) noexcept override {}

    /// What the test set.
    // uses-cert: stamp GOLD 28A7-69CD-BB77-0E04
    [[nodiscard]] std::optional<SleepReturn> lastReturn()
        const noexcept override
    {
        return kept;
    }

    /// The reason of the previous run.
    std::optional<SleepReturn> kept;
};

/// The members as the health writes them for that view and record.
// uses-cert: stamp GOLD 5BD8-C3AA-2319-FE9E
std::string textOf(const power::SleepView& view,
                   const std::optional<SleepReturn>& kept)
{
    power::SleepViewCell cell;
    cell.publish(view);
    FakeRecord record;
    record.kept = kept;
    boot::JsonObjectBuilder json;
    power::SleepHealth{cell, record}.write(json);
    return json.str();
}

/// The word written for a refusal.
// uses-cert: stamp GOLD A192-25C9-4E95-AF90
std::string refusedText(SleepRefusal refusal)
{
    return textOf({std::nullopt, refusal}, std::nullopt);
}

/// The word written for a kept reason.
// uses-cert: stamp GOLD E532-F71B-25B0-51A7
std::string returnText(SleepReturn why)
{
    return textOf({}, why);
}

/// A memory left by a previous run with that magic and number.
// uses-cert: stamp GOLD D8EC-1809-4C24-3E85
RetainedSleep keptAs(std::uint32_t magic, std::uint8_t value)
{
    return RetainedSleep{magic, value};
}

}  // namespace

// uses-cert: stamp GOLD DA25-0068-CFD7-1329
TEST(SleepHealth, AwakeWithNothingKeptIsAllNull)
{
    EXPECT_EQ(textOf({}, std::nullopt),
              R"({"sleep":null,"sleep_refused":null,"sleep_return":null})");
}

// uses-cert: stamp GOLD FE0B-FD28-40F9-B6EA
TEST(SleepHealth, NamesTheSleepUnderWay)
{
    EXPECT_EQ(textOf({SleepShown::Announced, std::nullopt}, std::nullopt),
              R"({"sleep":"announced","sleep_refused":null,)"
              R"("sleep_return":null})");
    EXPECT_EQ(textOf({SleepShown::Stopping, std::nullopt}, std::nullopt),
              R"({"sleep":"stopping","sleep_refused":null,)"
              R"("sleep_return":null})");
}

// uses-cert: stamp GOLD 45B7-E7E7-BFD6-3195
TEST(SleepHealth, NamesEveryRefusal)
{
    const auto refused = [](const char* word) {
        return std::string{R"({"sleep":null,"sleep_refused":")"} + word +
               R"(","sleep_return":null})";
    };
    EXPECT_EQ(refusedText(SleepRefusal::TrialImage), refused("trial_image"));
    EXPECT_EQ(refusedText(SleepRefusal::OtaInProgress),
              refused("ota_in_progress"));
    EXPECT_EQ(refusedText(SleepRefusal::StorageBusy),
              refused("storage_busy"));
    EXPECT_EQ(refusedText(SleepRefusal::BatteryCritical),
              refused("battery_critical"));
    EXPECT_EQ(refusedText(SleepRefusal::AlertStuck), refused("alert_stuck"));
    EXPECT_EQ(refusedText(SleepRefusal::AlarmSoon), refused("alarm_soon"));
    EXPECT_EQ(refusedText(SleepRefusal::StillStopping),
              refused("still_stopping"));
    EXPECT_EQ(refusedText(SleepRefusal::ShipModeOwned),
              refused("ship_mode"));
}

// uses-cert: stamp GOLD E0F4-EC91-5B35-3342
TEST(SleepHealth, NamesEveryReturn)
{
    const auto returned = [](const char* word) {
        return std::string{R"({"sleep":null,"sleep_refused":null,)"
                           R"("sleep_return":")"} +
               word + R"("})";
    };
    EXPECT_EQ(returnText(SleepReturn::Slept), returned("sleep"));
    EXPECT_EQ(returnText(SleepReturn::PrepareFailed),
              returned("sleep_prepare_failed"));
    EXPECT_EQ(returnText(SleepReturn::BatteryCritical),
              returned("sleep_battery_critical"));
}

/// Condition 1: copied at the boot, then cleared, and still readable.
// uses-cert: stamp GOLD 3AC4-CCB4-265A-6ED6
TEST(RetainedSleepRecord, TheNextBootReadsTheReasonAndKeepsShowingIt)
{
    RetainedSleep kept{};
    RetainedSleepRecord{kept}.note(SleepReturn::PrepareFailed);

    const RetainedSleepRecord nextBoot{kept};

    EXPECT_EQ(nextBoot.lastReturn(), SleepReturn::PrepareFailed);
    EXPECT_EQ(nextBoot.lastReturn(), SleepReturn::PrepareFailed);
    EXPECT_FALSE(RetainedSleepRecord{kept}.lastReturn());
}

// uses-cert: stamp GOLD 7E9E-8215-9579-DCB6
TEST(RetainedSleepRecord, ABootWithNothingNotedLeavesNothing)
{
    RetainedSleep kept{};
    {
        const RetainedSleepRecord firstBoot{kept};
        EXPECT_FALSE(firstBoot.lastReturn());
    }

    EXPECT_FALSE(RetainedSleepRecord{kept}.lastReturn());
}

// uses-cert: stamp GOLD ABB2-B0C6-DACF-DAA0
TEST(RetainedSleepRecord, AWrongMagicIsNoReason)
{
    RetainedSleep kept = keptAs(power::kSleepRetainedMagic + 1,
                                static_cast<std::uint8_t>(SleepReturn::Slept));

    EXPECT_FALSE(RetainedSleepRecord{kept}.lastReturn());
}

// uses-cert: stamp GOLD 0CAA-3424-BFCF-29F0
TEST(RetainedSleepRecord, AValueOutOfTheListIsNoReason)
{
    RetainedSleep kept = keptAs(
        power::kSleepRetainedMagic,
        static_cast<std::uint8_t>(
            static_cast<std::uint8_t>(power::kLastSleepReturn) + 1));

    EXPECT_FALSE(RetainedSleepRecord{kept}.lastReturn());
}

// uses-cert: stamp GOLD 7AB0-4C6B-8319-C6A1
TEST(RetainedSleepRecord, TheLastValueOfTheListIsAReason)
{
    RetainedSleep kept =
        keptAs(power::kSleepRetainedMagic,
               static_cast<std::uint8_t>(power::kLastSleepReturn));

    EXPECT_EQ(RetainedSleepRecord{kept}.lastReturn(),
              power::kLastSleepReturn);
}
