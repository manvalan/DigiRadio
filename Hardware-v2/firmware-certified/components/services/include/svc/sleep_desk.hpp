// uses-cert: stamp-file GOLD F5E0-9CE0-E642-3BFB
/// @file
/// Passes requests and status of the sleep between tasks.
#pragma once

#include <mutex>

#include "svc/sleep_ports.hpp"
#include "svc/source_ports.hpp"

namespace svc {

/// One request waits at most: the latest one replaces what is waiting. No
/// call does I/O under the lock.
// uses-cert: stamp GOLD C9C2-74DE-332B-9E78
class SleepDesk final : public ISleepControl, public ISleepInbox {
public:
    /// The status of the supply must outlive this.
    explicit SleepDesk(const IAnalogStatus& analog) noexcept;

    /// Leaves a request.
    [[nodiscard]] std::expected<void, SleepRequestError> request(
        const SleepRequest& asked) override;

    /// The last published status.
    [[nodiscard]] SleepStatus status() const override;

    /// Removes and returns the waiting request.
    [[nodiscard]] std::optional<SleepRequest> take() override;

    /// Keeps the status.
    void publish(const SleepStatus& status) override;

private:
    const IAnalogStatus& analog_;
    mutable std::mutex mutex_;
    std::optional<SleepRequest> pending_;
    SleepStatus status_;
};

}  // namespace svc
