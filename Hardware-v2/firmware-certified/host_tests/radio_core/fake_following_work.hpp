// uses-cert: stamp-file GOLD 27AB-2943-6567-DC92
/// @file
/// A job of the programme data that notes what it is asked.
#pragma once

#include <optional>
#include <vector>

#include "radio/following_work.hpp"

namespace radio_test {

/// Counts the runs and keeps what it was told to follow.
// uses-cert: stamp GOLD 660B-EE4A-3A5D-B4BC
class FakeFollowingWork final : public radio::IFollowingWork {
public:
    // uses-cert: stamp GOLD AE67-5AAB-BA88-0597
    radio::RadioStatus run(radio::RadioHardware&) override
    {
        ++runs;
        return {};
    }

    // uses-cert: stamp GOLD 588C-40B2-75F8-AC49
    void follow(const radio::Listening& now) override
    {
        followed.push_back(now);
    }

    // uses-cert: stamp GOLD 6A44-89B7-1E34-4B7E
    [[nodiscard]] core::Delay<core::ms> period(
        core::Delay<core::ms> usual) const override
    {
        return hurry.value_or(usual);
    }

    // uses-cert: stamp GOLD 4F77-2F89-481E-80F8
    void prepareFor(const radio::RadioCommand&) override { ++prepared; }

    // uses-cert: stamp GOLD 958C-B2F4-7E10-3DAF
    [[nodiscard]] bool isBusy() const override { return busy; }

    std::optional<core::Delay<core::ms>> hurry{};
    bool busy = false;
    int prepared{0};
    int runs{0};
    std::vector<radio::Listening> followed;
};

}  // namespace radio_test
