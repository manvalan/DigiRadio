// uses-cert: stamp-file GOLD 4D11-FA24-9664-DB2C
/// @file
/// Tuner port that records the calls and answers what the test scripted.
#pragma once

#include <cstddef>
#include <optional>
#include <vector>

#include "api/tuner_control.hpp"

namespace api_test {

/// What the tuner port was asked: how often, and with what.
// uses-cert: stamp GOLD 8B03-A5B8-5E7F-1014
struct TunerCalls {
    /// Number of calls of the queries.
    std::size_t reads = 0;
    /// Number of calls of the commands.
    std::size_t mutations = 0;
    /// Last tune request.
    std::optional<api::TuneRequest> tune;
    /// Last play request.
    std::optional<api::PlayRequest> play;
    /// Last seek direction.
    std::optional<api::SeekDirection> seek;
    /// Deadline of the last seek.
    core::Delay<core::ms> seekDeadline{0};

    /// Notes one query.
    // uses-cert: stamp GOLD 337C-2B11-C806-4E21
    void noteRead() { ++reads; }

    /// Notes a tune command.
    // uses-cert: stamp GOLD 0C1A-F5A1-6E6A-6E18
    void note(const api::TuneRequest &request)
    {
        ++mutations;
        tune = request;
    }

    /// Notes a play command.
    // uses-cert: stamp GOLD F449-C44A-D307-CD9D
    void note(const api::PlayRequest &request)
    {
        ++mutations;
        play = request;
    }

    /// Notes a seek command.
    // uses-cert: stamp GOLD AF60-069E-F06C-92A0
    void note(api::SeekDirection direction, core::Delay<core::ms> deadline)
    {
        ++mutations;
        seek = direction;
        seekDeadline = deadline;
    }
};

/// A tuner that counts reads and mutations; with a failure set, every call
/// answers it.
// uses-cert: stamp GOLD 446E-2808-276E-4DE0
class FakeTunerControl final : public api::ITunerControl {
public:
    /// Failure every call answers, when set.
    std::optional<api::PortFailure> failure;
    /// Failure play alone answers, when set.
    std::optional<api::PortFailure> playFailure;
    /// State answered by status and tune.
    api::TunerStatusView view;
    /// Frequency answered by seek.
    core::Frequency<core::kHz> sought{0};
    /// Programmes answered by services.
    std::vector<api::DabServiceView> list;
    /// The calls made so far; queries are noted too.
    mutable TunerCalls calls;

    /// The scripted state.
    [[nodiscard]] std::expected<api::TunerStatusView, api::PortFailure>
    // uses-cert: stamp GOLD EE05-F7D6-429A-0C11
    status() const override
    {
        calls.noteRead();
        return answer(view);
    }

    /// Records the request.
    // uses-cert: stamp GOLD 56DA-E261-47AC-18A0
    [[nodiscard]] std::expected<api::TunerStatusView, api::PortFailure> tune(
        const api::TuneRequest &request) override
    {
        calls.note(request);
        return answer(view);
    }

    /// Records the request.
    // uses-cert: stamp GOLD 5314-23AB-CD22-CB1D
    [[nodiscard]] std::expected<void, api::PortFailure> play(
        const api::PlayRequest &request) override
    {
        calls.note(request);
        if (const auto refused = playFailure ? playFailure : failure) {
            return std::unexpected(*refused);
        }
        return {};
    }

    /// Records the direction.
    [[nodiscard]] std::expected<core::Frequency<core::kHz>, api::PortFailure>
    // uses-cert: stamp GOLD 0E0A-B8F3-DD2A-CB61
    seek(api::SeekDirection direction,
         core::Delay<core::ms> deadline) override
    {
        calls.note(direction, deadline);
        return answer(sought);
    }

    /// The scripted programmes.
    [[nodiscard]] std::expected<std::vector<api::DabServiceView>,
                                api::PortFailure>
    // uses-cert: stamp GOLD 1D66-F449-E64F-502F
    services() const override
    {
        calls.noteRead();
        return answer(list);
    }

private:
    /// The value, unless a failure is scripted.
    template <typename Value>
    // uses-cert: stamp GOLD B945-76FB-3E7C-DCB7
    std::expected<Value, api::PortFailure> answer(const Value &value) const
    {
        if (failure) {
            return std::unexpected(*failure);
        }
        return value;
    }
};

}  // namespace api_test
