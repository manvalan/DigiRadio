// uses-cert: stamp-file GOLD 1EEC-4C91-6024-5FD7
/// @file
/// A job of the programme data that notes what it is asked.
#pragma once

#include <optional>
#include <vector>

#include "radio/following_work.hpp"

namespace radio_test {

/// Counts the runs and keeps what it was told to follow.
// uses-cert: stamp GOLD BFBC-13C1-3DF3-28A7
class FakeFollowingWork final : public radio::IFollowingWork {
public:
    // uses-cert: stamp GOLD C0B1-A520-03C1-8911
    radio::RadioStatus run(radio::RadioHardware&) override
    {
        ++runs;
        return {};
    }

    // uses-cert: stamp GOLD C56E-DAFA-393C-E66A
    void follow(const radio::Listening& now) override
    {
        followed.push_back(now);
    }

    // uses-cert: stamp GOLD 4BAE-CA16-6A82-5104
    [[nodiscard]] core::Delay<core::ms> period(
        core::Delay<core::ms> usual) const override
    {
        return hurry.value_or(usual);
    }

    // uses-cert: stamp GOLD AB0A-C86F-B45D-4AFF
    void prepareFor(const radio::RadioCommand&) override { ++prepared; }

    // uses-cert: stamp GOLD 6A53-3C6E-E604-E46F
    [[nodiscard]] bool isBusy() const override { return busy; }

    std::optional<core::Delay<core::ms>> hurry{};
    bool busy = false;
    int prepared{0};
    int runs{0};
    std::vector<radio::Listening> followed;
};

}  // namespace radio_test
