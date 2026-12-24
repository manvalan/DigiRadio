// uses-cert: stamp-file GOLD AFEC-26ED-7C32-57C2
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
// uses-cert: stamp GOLD 22EF-8556-FC4E-2174
struct CheckTag {
    /// Longest name.
    static constexpr std::size_t kMaxChars = kCheckNameMaxChars;
};

/// The name of a check of the confirmation.
using CheckName = PrintableName<CheckTag>;

/// The trial of the running image at one instant.
// uses-cert: stamp GOLD A0E4-73B7-F5CC-384D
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
// uses-cert: stamp GOLD 3BDB-319D-8102-7409
class ITrialProgress {
public:
    /// Lets the concrete port release its resources.
    virtual ~ITrialProgress() = default;

    /// How far the trial has gone.
    [[nodiscard]] virtual std::expected<TrialProgressView, PortFailure>
    progress() const = 0;
};

}  // namespace api
