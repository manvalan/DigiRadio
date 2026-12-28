// uses-cert: stamp-file GOLD 095C-924F-EE39-9D6C
/// @file
/// Fake of the port of the crystal job.
#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

#include "api/crystal_job.hpp"
#include "fake_radio_calibration.hpp"

namespace api_test {

/// The values in use of a board whose record is in the EEPROM.
// uses-cert: stamp GOLD B9EA-1482-B61A-4B6A
inline api::CrystalInUseView eepromInUse()
{
    return {proposedChange(), api::CrystalOriginView::Eeprom};
}

/// The calls of the crystal job port besides the reads.
enum class CrystalCall : std::uint8_t { Start, Cancel, Factory };

/// A crystal job port that records what it was asked and answers the
/// failure set by the test.
// uses-cert: stamp GOLD 691B-73E4-15B2-2BD4
class FakeCrystalJob final : public api::ICrystalJob {
public:
    /// Failure every call answers, when set.
    std::optional<api::JobFailure> failure;
    /// The job answered.
    api::CrystalJobView view{.inUse = eepromInUse()};
    /// The requests of every start.
    std::vector<api::CrystalJobRequest> started;

    /// The chosen job.
    [[nodiscard]] std::expected<api::CrystalJobView, api::JobFailure>
    // uses-cert: stamp GOLD A731-D443-D5DA-BB72
    snapshot() const override
    {
        return orFailure(view);
    }

    /// Records the request.
    // uses-cert: stamp GOLD 151C-B388-E691-BECF
    [[nodiscard]] std::expected<void, api::JobFailure> start(
        const api::CrystalJobRequest& request) override
    {
        started.push_back(request);
        note(CrystalCall::Start);
        return orFailure(true).transform([](bool) {});
    }

    /// Records the cancel.
    // uses-cert: stamp GOLD 2477-4831-95D1-0D95
    [[nodiscard]] std::expected<void, api::JobFailure> cancel() override
    {
        note(CrystalCall::Cancel);
        return orFailure(false).transform([](bool) {});
    }

    /// Records the erase.
    [[nodiscard]] std::expected<api::CrystalInUseView, api::JobFailure>
    // uses-cert: stamp GOLD C15B-B1F5-2A63-379E
    factory() override
    {
        note(CrystalCall::Factory);
        return orFailure(view.inUse);
    }

    /// Whether any call besides a read reached the port.
    // uses-cert: stamp GOLD D016-1B53-A024-D315
    [[nodiscard]] bool written() const noexcept { return !calls_.empty(); }

    /// How many times the call reached the port.
    // uses-cert: stamp GOLD A4E7-6C09-20BD-D5F8
    [[nodiscard]] std::size_t count(CrystalCall call) const
    {
        return static_cast<std::size_t>(std::ranges::count(calls_, call));
    }

private:
    template <typename Value>
    // uses-cert: stamp GOLD 0363-C4B2-8830-894D
    [[nodiscard]] std::expected<Value, api::JobFailure> orFailure(
        Value value) const
    {
        using Answer = std::expected<Value, api::JobFailure>;
        return failure ? Answer{std::unexpected(*failure)} : Answer{value};
    }

    // uses-cert: stamp GOLD 0F77-C396-B2C1-F570
    void note(CrystalCall call) const { calls_.push_back(call); }

    mutable std::vector<CrystalCall> calls_;
};

}  // namespace api_test
