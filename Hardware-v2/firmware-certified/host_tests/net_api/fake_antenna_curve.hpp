// uses-cert: stamp-file GOLD EE67-2372-4E38-2578
/// @file
/// Fake of the port of the antenna curve.
#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

#include "api/antenna_curve.hpp"
#include "curve_endpoint_test_constants.hpp"

namespace api_test {

/// The calls of the curve port besides the reads.
enum class CurveCall : std::uint8_t { Start, Cancel, Apply, Factory };

/// A curve port that records what it was asked and answers the failure set
/// by the test.
// uses-cert: stamp GOLD AB86-FA3A-7C2D-FB7F
class FakeAntennaCurve final : public api::IAntennaCurve {
public:
    /// Failure every call answers, when set.
    std::optional<api::JobFailure> failure;
    /// The curve answered.
    api::CurveJobView view{};
    /// The line answered by apply.
    api::VaractorInUseView saved{kSavedLine, api::VaractorOriginView::Nvs};
    /// The line answered by factory.
    api::VaractorInUseView erased{kFactoryLine,
                                  api::VaractorOriginView::Factory};
    /// The channels of every start.
    std::vector<api::CurveChannels> started;

    /// The chosen curve.
    [[nodiscard]] std::expected<api::CurveJobView, api::JobFailure>
    // uses-cert: stamp GOLD F7BB-C0C3-804B-C346
    snapshot() const override
    {
        return answer(view);
    }

    /// Records the channels.
    // uses-cert: stamp GOLD 9CEC-A98A-9A6E-6F77
    [[nodiscard]] std::expected<void, api::JobFailure> start(
        const api::CurveChannels& channels) override
    {
        started.push_back(channels);
        note(CurveCall::Start);
        return answer(true).transform([](bool) {});
    }

    /// Records the cancel.
    // uses-cert: stamp GOLD 679E-EC7A-2535-3662
    [[nodiscard]] std::expected<void, api::JobFailure> cancel() override
    {
        note(CurveCall::Cancel);
        return answer(false).transform([](bool) {});
    }

    /// Records the apply.
    [[nodiscard]] std::expected<api::VaractorInUseView, api::JobFailure>
    // uses-cert: stamp GOLD 9ACF-5483-D7F1-2FF1
    apply() override
    {
        note(CurveCall::Apply);
        return answer(saved);
    }

    /// Records the erase.
    [[nodiscard]] std::expected<api::VaractorInUseView, api::JobFailure>
    // uses-cert: stamp GOLD 58AC-808C-8B2E-7D15
    factory() override
    {
        note(CurveCall::Factory);
        return answer(erased);
    }

    /// How many times the call reached the port.
    // uses-cert: stamp GOLD 0AA8-8E10-8704-9CDD
    [[nodiscard]] std::size_t count(CurveCall call) const
    {
        return static_cast<std::size_t>(std::ranges::count(calls_, call));
    }

    /// Whether any call besides a read reached the port.
    // uses-cert: stamp GOLD 95B1-8A82-4156-7F99
    [[nodiscard]] bool written() const noexcept { return !calls_.empty(); }

private:
    template <typename Value>
    // uses-cert: stamp GOLD E80E-3E98-8F76-1A87
    [[nodiscard]] std::expected<Value, api::JobFailure> answer(
        const Value& value) const
    {
        if (failure) {
            return std::unexpected(*failure);
        }
        return value;
    }

    // uses-cert: stamp GOLD 8276-E0BA-F6DC-9CD7
    void note(CurveCall call) const { calls_.push_back(call); }

    mutable std::vector<CurveCall> calls_;
};

}  // namespace api_test
