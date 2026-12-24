// uses-cert: stamp-file GOLD 2756-1B55-A01D-0AF7
/// @file
/// Tuner port that records the calls and answers what the test scripted.
#pragma once

#include <cstddef>
#include <optional>
#include <vector>

#include "api/tuner_control.hpp"

namespace api_test {

/// What the tuner port was asked: how often, and with what.
// uses-cert: stamp GOLD 8E35-00DE-24C7-2C8F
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

    /// Notes one query.
    // uses-cert: stamp GOLD B8AE-9398-8085-B351
    void noteRead() { ++reads; }

    /// Notes a tune command.
    // uses-cert: stamp GOLD DB7C-DB09-1212-A384
    void note(const api::TuneRequest &request)
    {
        ++mutations;
        tune = request;
    }

    /// Notes a play command.
    // uses-cert: stamp GOLD 1D52-413A-4CB1-656F
    void note(const api::PlayRequest &request)
    {
        ++mutations;
        play = request;
    }

    /// Notes a seek command.
    // uses-cert: stamp GOLD 9E7D-E22D-EA4F-0A87
    void note(api::SeekDirection direction)
    {
        ++mutations;
        seek = direction;
    }
};

/// A tuner that counts reads and mutations; with a failure set, every call
/// answers it.
// uses-cert: stamp GOLD 4454-B4D3-0416-6A09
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
    /// Deadline of every seek run.
    std::vector<core::Delay<core::ms>> seekDeadlines;
    /// Programmes answered by services.
    std::vector<api::DabServiceView> list;
    /// The calls made so far; queries are noted too.
    mutable TunerCalls calls;

    /// The scripted state.
    [[nodiscard]] std::expected<api::TunerStatusView, api::PortFailure>
    // uses-cert: stamp GOLD 0BD8-2DC7-8602-3600
    status() const override
    {
        calls.noteRead();
        return answer(view);
    }

    /// Records the request.
    // uses-cert: stamp GOLD C1B0-01FF-2716-CEBB
    [[nodiscard]] std::expected<api::TunerStatusView, api::PortFailure> tune(
        const api::TuneRequest &request) override
    {
        calls.note(request);
        return answer(view);
    }

    /// Records the request.
    // uses-cert: stamp GOLD 41EE-B9C6-F62F-0915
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
    // uses-cert: stamp GOLD 401D-6DCD-9823-A43E
    seek(api::SeekDirection direction,
         core::Delay<core::ms> within) override
    {
        calls.note(direction);
        seekDeadlines.push_back(within);
        return answer(sought);
    }

    /// The scripted programmes.
    [[nodiscard]] std::expected<std::vector<api::DabServiceView>,
                                api::PortFailure>
    // uses-cert: stamp GOLD 4BF9-A927-5213-33C4
    services() const override
    {
        calls.noteRead();
        return answer(list);
    }

private:
    /// The value, unless a failure is scripted.
    template <typename Value>
    // uses-cert: stamp GOLD 7A9E-A820-CAF0-0D6F
    std::expected<Value, api::PortFailure> answer(const Value &value) const
    {
        if (failure) {
            return std::unexpected(*failure);
        }
        return value;
    }
};

}  // namespace api_test
