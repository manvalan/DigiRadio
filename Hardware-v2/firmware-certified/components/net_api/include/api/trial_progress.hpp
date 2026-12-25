// uses-cert: stamp-file GOLD 2F4D-74FA-363B-6033
/// @file
/// Port to how far the trial of the running image has gone.
#pragma once

#include <expected>
#include <vector>

#include "api/port_failure.hpp"
#include "api/release_types.hpp"
#include "boot/trial_snapshot.hpp"
#include "core/quantity.hpp"

namespace api {

/// Family of the names of the checks a trial waits for.
// uses-cert: stamp GOLD 3E5F-3FA3-6C1D-59D3
struct CheckTag {
    /// Longest name.
    static constexpr std::size_t kMaxChars = kCheckNameMaxChars;
};

/// The name of a check of the confirmation.
using CheckName = PrintableName<CheckTag>;

/// The trial of the running image at one instant.
// uses-cert: stamp GOLD C1B7-5EB1-847F-8BE3
struct TrialProgressView {
    /// Time matured with the analog domain on in this boot.
    core::Delay<core::s> audio;
    /// Time it needs: the hour, or the short window of a released image.
    core::Delay<core::s> required;
    /// Checks not yet passed.
    std::vector<CheckName> pending;
    /// What is missing first.
    boot::TrialWaiting waiting;
};

/// The confirmation gate, as the version route reads it. A read changes
/// nothing.
// uses-cert: stamp GOLD 1D64-5DF6-86A9-432E
class ITrialProgress {
public:
    /// Lets the concrete port release its resources.
    virtual ~ITrialProgress() = default;

    /// How far the trial has gone.
    [[nodiscard]] virtual std::expected<TrialProgressView, PortFailure>
    progress() const = 0;
};

}  // namespace api
