// uses-cert: stamp-file GOLD 6826-75B8-D627-BB21
/// @file
/// The start, the stop, the analog domain and the update as the toggle of
/// the button sees them, noting every call.
#pragma once

#include <expected>
#include <optional>
#include <string>
#include <vector>

#include "button/power_toggle.hpp"

namespace button_test {

/// The start of a listening command.
// uses-cert: stamp GOLD 0C3D-4038-5F9A-FBE5
class FakeStart final : public api::IListenStart {
public:
    /// Notes the calls here.
    // uses-cert: stamp GOLD EB3E-4C3F-3A34-572C
    explicit FakeStart(std::vector<std::string>& log) noexcept : log_{log} {}

    /// Notes the call and answers as told.
    [[nodiscard]] std::expected<api::ListenStart, platform::PlatformError>
    // uses-cert: stamp GOLD 354D-2AB6-D35E-206D
    start(const std::optional<svc::TuneTarget>& target,
          commands::Channel channel, core::Instant<core::ms> now) override
    {
        note(target ? "start a station" : "start", channel, now);
        return answer;
    }

    /// Notes a listened, which the button never says.
    // uses-cert: stamp GOLD 4294-D074-F8A9-D2C8
    void listened(commands::Channel) override
    {
        log_.emplace_back("listened");
    }

    /// What start() says.
    std::expected<api::ListenStart, platform::PlatformError> answer{
        api::ListenStart::Starting};
    /// Channel of the last call.
    commands::Channel asked{commands::Channel::Http};
    /// Time of the last call.
    core::Instant<core::ms> at{core::Delay<core::ms>{0}};

private:
    /// Keeps the call.
    // uses-cert: stamp GOLD 282D-FB50-971F-85C7
    void note(const char* what, commands::Channel channel,
              core::Instant<core::ms> now)
    {
        log_.emplace_back(what);
        asked = channel;
        at = now;
    }

    std::vector<std::string>& log_;
};

/// The stop of a person.
// uses-cert: stamp GOLD 963B-A860-5588-0F42
class FakeStop final : public api::IListenStop {
public:
    /// Notes the calls here.
    // uses-cert: stamp GOLD FFAF-2A12-5A12-8A5C
    explicit FakeStop(std::vector<std::string>& log) noexcept : log_{log} {}

    /// Notes the call and answers as told.
    [[nodiscard]] std::expected<api::ListenStopped, platform::PlatformError>
    // uses-cert: stamp GOLD B070-56E6-2704-9E04
    stop(commands::Channel channel, core::Instant<core::ms> now) override
    {
        note(channel, now);
        return answer;
    }

    /// What stop() says.
    std::expected<api::ListenStopped, platform::PlatformError> answer{
        api::ListenStopped::Stopping};
    /// Channel of the last call.
    commands::Channel asked{commands::Channel::Http};
    /// Time of the last call.
    core::Instant<core::ms> at{core::Delay<core::ms>{0}};

private:
    /// Keeps the call.
    // uses-cert: stamp GOLD 49EB-5545-030A-1B3A
    void note(commands::Channel channel, core::Instant<core::ms> now)
    {
        log_.emplace_back("stop");
        asked = channel;
        at = now;
    }

    std::vector<std::string>& log_;
};

/// The analog domain where the test puts it; it is only asked.
// uses-cert: stamp GOLD 7A78-4B96-449D-1C0B
class FakeDomain final : public power::IAnalogControl {
public:
    /// The toggle never switches the domain itself.
    // uses-cert: stamp GOLD E089-47A4-05DA-2E9B
    [[nodiscard]] platform::PlatformStatus turnOn(
        const platform::ExplicitCommand&, core::Instant<core::ms>) override
    {
        ++switches;
        return {};
    }

    /// The toggle never switches the domain itself.
    // uses-cert: stamp GOLD E6E1-04DA-580F-0601
    [[nodiscard]] platform::PlatformStatus turnOff(
        const platform::ExplicitCommand&) override
    {
        ++switches;
        return {};
    }

    /// The state set by the test.
    // uses-cert: stamp GOLD 4E2E-2978-EDA2-7877
    [[nodiscard]] power::AnalogStatus state(
        core::Instant<core::ms>) const override
    {
        return {now, power::Refusal::None, power::PowerOrigin::None,
                power::AutoPreference::Off};
    }

    /// Where the domain stands.
    power::AnalogState now{power::AnalogState::Off};
    /// Direct switches asked, which must stay zero.
    int switches{0};
};

/// Whether an update is being received.
// uses-cert: stamp GOLD E240-865D-153D-0909
class FakeUpdate final : public boot::IOtaState {
public:
    /// What the test set.
    // uses-cert: stamp GOLD A55F-5CB4-F38E-439E
    [[nodiscard]] bool inProgress() const override { return receiving; }

    /// An update is being received.
    bool receiving{false};
};

/// Where the listening stands and whether the app holds the standby, as
/// the test sets them.
// uses-cert: stamp GOLD C4E6-4E48-A59F-0EE0
class FakeListening final : public power::IListeningView,
                            public button::IStandbyWake {
public:
    /// Notes the wakes into the log of the rig.
    // uses-cert: stamp GOLD 6109-68BD-3F78-C8DA
    explicit FakeListening(std::vector<std::string>& log) noexcept
        : log_{log}
    {
    }

    /// What the test set.
    // uses-cert: stamp GOLD 2318-8BEA-A5DD-A208
    [[nodiscard]] power::ListeningView view(
        core::Instant<core::ms>) const override
    {
        return {stands, std::nullopt, power::OffCause::None};
    }

    /// What the test set.
    // uses-cert: stamp GOLD 198C-181B-D990-A45E
    [[nodiscard]] bool held() const override { return holding; }

    /// Notes the wake and gives what the test set.
    // uses-cert: stamp GOLD 70A7-F13F-73C8-8084
    [[nodiscard]] std::expected<void, button::WakeRefusal> wake() override
    {
        log_.emplace_back("wake");
        return answer;
    }

    /// Where it stands.
    power::ListeningState stands{power::ListeningState::Off};
    /// Whether the app holds the radio in standby.
    bool holding{false};
    /// What wake() says.
    std::expected<void, button::WakeRefusal> answer{};

private:
    std::vector<std::string>& log_;
};

/// The toggle over the fakes.
// uses-cert: stamp GOLD 087D-E909-6426-6729
struct ToggleRig {
    /// The calls, in order.
    std::vector<std::string> log{};
    /// The start.
    FakeStart start{log};
    /// The stop.
    FakeStop stop{log};
    /// The analog domain.
    FakeDomain domain{};
    /// The update.
    FakeUpdate update{};
    /// The listening.
    FakeListening listening{log};
    /// The toggle under test.
    button::PowerToggle toggle{
        {start, stop, domain, update, listening, listening}};
};

}  // namespace button_test
