// uses-cert: stamp-file GOLD 3284-5C49-D24E-45FA
/// @file
/// A following port that records the changes and answers what the test
/// scripted.
#pragma once

#include <cstddef>
#include <optional>

#include "api/af_follow.hpp"

namespace api_test {

/// With a failure set, every call answers it.
// uses-cert: stamp GOLD 0932-D08F-05C1-4E1C
class FakeAfFollow final : public api::IAfFollow {
public:
    // uses-cert: stamp GOLD 9E7A-E67E-65D9-AA2F
    [[nodiscard]] std::expected<api::AfFollowView, api::PortFailure> view()
        const override
    {
        if (failure) {
            return std::unexpected(*failure);
        }
        return current;
    }

    // uses-cert: stamp GOLD F3FE-6BB3-95C8-1A01
    [[nodiscard]] std::expected<void, api::PortFailure> apply(
        const radio::AfChange& change) override
    {
        ++mutations;
        applied = change;
        if (failure) {
            return std::unexpected(*failure);
        }
        return {};
    }

    std::optional<api::PortFailure> failure{};
    api::AfFollowView current{};
    std::optional<radio::AfChange> applied{};
    std::size_t mutations = 0;
};

}  // namespace api_test
