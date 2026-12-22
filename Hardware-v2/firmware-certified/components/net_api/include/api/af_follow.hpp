// uses-cert: stamp-file GOLD 9158-AECE-3C81-8379
/// @file
/// Port through which the HTTP layer reaches service following.
#pragma once

#include <expected>

#include "api/port_failure.hpp"
#include "radio/af_settings.hpp"

namespace api {

/// What is read of service following.
// uses-cert: stamp GOLD D88F-2810-55E3-D8DA
struct AfFollowView {
    /// Settings in force.
    radio::AfSettingsNow settings{};
    /// Counters since boot.
    radio::AfStats stats{};
};

/// Service following. No call uses the radio; the const call changes
/// nothing.
// uses-cert: stamp GOLD 8F10-F43E-9A98-088F
class IAfFollow {
public:
    /// Lets the concrete port release its resources.
    virtual ~IAfFollow() = default;

    /// Settings and counters now.
    [[nodiscard]] virtual std::expected<AfFollowView, PortFailure> view()
        const = 0;

    /// Stores a change and puts it in force.
    [[nodiscard]] virtual std::expected<void, PortFailure> apply(
        const radio::AfChange& change) = 0;
};

}  // namespace api
