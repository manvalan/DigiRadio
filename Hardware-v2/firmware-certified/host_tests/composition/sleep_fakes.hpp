// uses-cert: stamp-file GOLD 7E5C-D0C8-18EA-D432
/// @file
/// The facts and the light sleep of the coordinator tests, as the test sets
/// them.
#pragma once

#include <deque>
#include <string>
#include <vector>

#include "platform/sleep_port.hpp"
#include "power/i_sleep_facts.hpp"
#include "power/sleep_record.hpp"

namespace sleep_test {

/// Facts the test writes.
// uses-cert: stamp GOLD 17C5-CDD4-60CE-A844
class FakeSleepFacts final : public power::ISleepFacts {
public:
    /// What the test wrote.
    // uses-cert: stamp GOLD 9AA3-2C7B-AE84-5B04
    [[nodiscard]] power::SleepFacts read(
        core::Instant<core::ms> /*now*/) const override
    {
        return facts;
    }

    /// The facts; by default the radio may sleep, on an adapter.
    power::SleepFacts facts{.image = boot::ImageTrust::Confirmed,
                            .ota = storage::OtaActivity::Idle,
                            .storage = power::StorageActivity::Quiet,
                            .battery = power::BatteryState::Normal,
                            .alert = power::AlertState::Idle,
                            .alarmIn = std::nullopt,
                            .supply = power::ExternalPower::Present};
};

/// A record that notes every reason, in order.
// uses-cert: stamp GOLD 1896-2393-2AD3-171F
class FakeSleepRecord final : public power::ISleepRecord {
public:
    /// Notes.
    // uses-cert: stamp GOLD 8BBE-DFC1-32A0-7194
    void note(power::SleepReturn why) noexcept override
    {
        notes.push_back(why);
    }

    /// None: the tests look at the notes.
    // uses-cert: stamp GOLD F83A-9091-9473-9DBE
    [[nodiscard]] std::optional<power::SleepReturn> lastReturn()
        const noexcept override
    {
        return std::nullopt;
    }

    /// The reasons noted, in order.
    std::vector<power::SleepReturn> notes;
};

/// A sleep that notes its calls and wakes as the test queued.
// uses-cert: stamp GOLD 517E-F6C1-298F-9ADF
class FakeSleepPort final : public platform::ISleepPort {
public:
    /// Notes; fails when told to.
    // uses-cert: stamp GOLD 701A-7966-9990-F199
    [[nodiscard]] platform::PlatformStatus prepare() override
    {
        return noted("prepare", prepareFails);
    }

    /// Notes the timer and wakes by the next queued cause, the button when
    /// none is left.
    // uses-cert: stamp GOLD 4FA7-E81F-200A-B1E6
    [[nodiscard]] platform::WakeCause sleep(
        const platform::SleepRequest& request) override
    {
        log.emplace_back("sleep");
        timers.push_back(request.timer);
        if (wakes.empty()) {
            return platform::WakeCause::Button;
        }
        const platform::WakeCause cause = wakes.front();
        wakes.pop_front();
        return cause;
    }

    /// Notes; fails when told to.
    // uses-cert: stamp GOLD 0421-8128-49F6-91E4
    [[nodiscard]] platform::PlatformStatus resume() override
    {
        return noted("resume", resumeFails);
    }

    /// Notes.
    // uses-cert: stamp GOLD 183B-DE04-1E85-4A92
    void restart() override { log.emplace_back("restart"); }

    /// The calls, in order.
    std::vector<std::string> log;
    /// The timer of each sleep.
    std::vector<std::optional<core::Delay<core::s>>> timers;
    /// How the next sleeps end.
    std::deque<platform::WakeCause> wakes;
    /// Whether prepare fails.
    platform::PlatformStatus prepareFails{};
    /// Whether resume fails.
    platform::PlatformStatus resumeFails{};

private:
    /// Notes the call and answers so.
    // uses-cert: stamp GOLD 74A3-7A09-E473-C0E2
    platform::PlatformStatus noted(const char* call,
                                   const platform::PlatformStatus& answer)
    {
        log.emplace_back(call);
        return answer;
    }
};

}  // namespace sleep_test
