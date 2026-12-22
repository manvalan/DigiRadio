// uses-cert: stamp-file GOLD 3BEF-5FBD-4DBC-AA41
/// @file
/// A log that keeps the events.
#pragma once

#include <cstddef>
#include <algorithm>
#include <vector>

#include "radio/follow_types.hpp"

namespace radio_test {

// uses-cert: stamp GOLD 90D3-2865-8D99-18E8
class FakeFollowLog final : public radio::IFollowLog {
public:
    // uses-cert: stamp GOLD 2592-3C9B-30A0-F3B7
    void note(const radio::FollowEvent& event) override
    {
        events.push_back(event);
    }

    /// How many events of this kind were noted.
    template <typename Kind>
    // uses-cert: stamp GOLD BC23-3647-B3D2-F593
    [[nodiscard]] std::size_t count() const
    {
        return static_cast<std::size_t>(std::ranges::count_if(
            events, [](const radio::FollowEvent& each) {
                return std::holds_alternative<Kind>(each);
            }));
    }

    std::vector<radio::FollowEvent> events;
};

}  // namespace radio_test
