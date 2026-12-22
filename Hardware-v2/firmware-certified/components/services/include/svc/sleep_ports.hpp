// uses-cert: stamp-file GOLD 28C8-DEA7-0630-9402
/// @file
/// The two sides of the mailbox of the sleep.
#pragma once

#include <expected>
#include <optional>

#include "svc/sleep_messages.hpp"

namespace svc {

/// The side of who asks: the API, the alarms and the health card.
// uses-cert: stamp GOLD 094F-093C-386A-498B
class ISleepControl {
public:
    /// Lets the concrete control release its resources.
    virtual ~ISleepControl() = default;

    /// Leaves a request for the sleep; refuses a start with the analog
    /// supply off.
    [[nodiscard]] virtual std::expected<void, SleepRequestError> request(
        const SleepRequest& asked) = 0;

    /// What the sleep last said.
    [[nodiscard]] virtual SleepStatus status() const = 0;
};

/// The side of the task that runs the sleep.
// uses-cert: stamp GOLD 7C51-BFA3-A02F-14BE
class ISleepInbox {
public:
    /// Lets the concrete inbox release its resources.
    virtual ~ISleepInbox() = default;

    /// Removes and returns the request that is waiting.
    [[nodiscard]] virtual std::optional<SleepRequest> take() = 0;

    /// Says what the sleep is doing now.
    virtual void publish(const SleepStatus& status) = 0;
};

}  // namespace svc
