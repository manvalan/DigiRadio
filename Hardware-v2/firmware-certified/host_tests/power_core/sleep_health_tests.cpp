// uses-cert: stamp-file GOLD C90B-CCD0-FBBD-774F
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

/// A store in RAM, as the retained words of two boots in a row.
// uses-cert: stamp GOLD 68AE-54E8-C8EC-BAA7
class RamStore final : public power::IRetainedSleepStore {
public:
    /// What is kept.
    // uses-cert: stamp GOLD B55D-EFD4-B0E1-4064
    [[nodiscard]] std::optional<RetainedSleep> load() override
    {
        return kept;
    }

    /// Keeps.
    // uses-cert: stamp GOLD F453-AC2E-1EAA-C6A1
    [[nodiscard]] platform::PlatformStatus save(
        const RetainedSleep& words) override
    {
        kept = words;
        return {};
    }

    /// Forgets.
    // uses-cert: stamp GOLD 047A-30D6-0ECD-F270
    [[nodiscard]] platform::PlatformStatus clear() override
    {
        kept.reset();
        return {};
    }

    /// The words between two boots.
    std::optional<RetainedSleep> kept;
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

/// A store left by a previous run with that magic and number.
// uses-cert: stamp GOLD FF0A-636E-9A6A-F566
RamStore keptAs(std::uint32_t magic, std::uint8_t value)
{
    RamStore store;
    store.kept = RetainedSleep{magic, value};
    return store;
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
// uses-cert: stamp GOLD 3ED2-0E6E-66D3-2FD0
TEST(RetainedSleepRecord, TheNextBootReadsTheReasonAndKeepsShowingIt)
{
    RamStore kept;
    RetainedSleepRecord{kept}.note(SleepReturn::PrepareFailed);

    const RetainedSleepRecord nextBoot{kept};

    EXPECT_EQ(nextBoot.lastReturn(), SleepReturn::PrepareFailed);
    EXPECT_EQ(nextBoot.lastReturn(), SleepReturn::PrepareFailed);
    EXPECT_FALSE(RetainedSleepRecord{kept}.lastReturn());
}

// uses-cert: stamp GOLD E7CE-0A05-7660-C991
TEST(RetainedSleepRecord, ABootWithNothingNotedLeavesNothing)
{
    RamStore kept;
    {
        const RetainedSleepRecord firstBoot{kept};
        EXPECT_FALSE(firstBoot.lastReturn());
    }

    EXPECT_FALSE(RetainedSleepRecord{kept}.lastReturn());
}

// uses-cert: stamp GOLD 6A14-F039-57E6-97A6
TEST(RetainedSleepRecord, AWrongMagicIsNoReason)
{
    RamStore kept = keptAs(power::kSleepRetainedMagic + 1,
                                static_cast<std::uint8_t>(SleepReturn::Slept));

    EXPECT_FALSE(RetainedSleepRecord{kept}.lastReturn());
}

// uses-cert: stamp GOLD 6142-6BE4-DC0C-B19A
TEST(RetainedSleepRecord, AValueOutOfTheListIsNoReason)
{
    RamStore kept = keptAs(
        power::kSleepRetainedMagic,
        static_cast<std::uint8_t>(
            static_cast<std::uint8_t>(power::kLastSleepReturn) + 1));

    EXPECT_FALSE(RetainedSleepRecord{kept}.lastReturn());
}

// uses-cert: stamp GOLD 3F7E-7894-8922-8D6F
TEST(RetainedSleepRecord, TheLastValueOfTheListIsAReason)
{
    RamStore kept =
        keptAs(power::kSleepRetainedMagic,
               static_cast<std::uint8_t>(power::kLastSleepReturn));

    EXPECT_EQ(RetainedSleepRecord{kept}.lastReturn(),
              power::kLastSleepReturn);
}
