// uses-cert: stamp-file GOLD AB72-673D-6E64-E871
/// @file
/// A log that keeps the events.
#pragma once

#include <cstddef>
#include <algorithm>
#include <vector>

#include "radio/follow_types.hpp"

namespace radio_test {

// uses-cert: stamp GOLD E216-2056-3E28-52BA
class FakeFollowLog final : public radio::IFollowLog {
public:
    // uses-cert: stamp GOLD C8A2-9907-146C-AF0D
    void note(const radio::FollowEvent& event) override
    {
        events.push_back(event);
    }

    /// How many events of this kind were noted.
    template <typename Kind>
    // uses-cert: stamp GOLD D48C-184F-7165-6C14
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
