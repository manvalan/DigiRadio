// uses-cert: stamp-file GOLD 7EEC-0AEA-C469-6C04
/// @file
/// A job of the programme data that notes what it is asked.
#pragma once

#include <vector>

#include "radio/following_work.hpp"

namespace radio_test {

/// Counts the runs and keeps what it was told to follow.
// uses-cert: stamp GOLD 6F42-2BCE-AD1E-EFE2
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

    int runs{0};
    std::vector<radio::Listening> followed;
};

}  // namespace radio_test
