// uses-cert: stamp-file GOLD 0F92-44CD-36F0-00B1
/// @file
/// The mailbox of the sleep.

#include "svc/sleep_desk.hpp"

#include <utility>

namespace svc {

// uses-cert: stamp GOLD 2898-9A58-112D-363F
SleepDesk::SleepDesk(const IAnalogStatus& analog) noexcept : analog_(analog) {}

// uses-cert: stamp GOLD BD98-49FA-1AA6-9950
std::expected<void, SleepRequestError> SleepDesk::request(
    const SleepRequest& asked)
{
    if (std::holds_alternative<SleepStart>(asked) && !analog_.analogOn()) {
        return std::unexpected(SleepRequestError::AnalogOff);
    }
    const std::scoped_lock lock(mutex_);
    if (!std::holds_alternative<SleepWake>(asked) || !pending_) {
        pending_ = asked;
    }
    return {};
}

// uses-cert: stamp GOLD 9CFC-0B02-4841-890D
SleepStatus SleepDesk::status() const
{
    const std::scoped_lock lock(mutex_);
    return status_;
}

// uses-cert: stamp GOLD 008F-87D4-03D6-0114
std::optional<SleepRequest> SleepDesk::take()
{
    const std::scoped_lock lock(mutex_);
    return std::exchange(pending_, std::nullopt);
}

// uses-cert: stamp GOLD 2307-36B6-0C12-EC80
void SleepDesk::publish(const SleepStatus& status)
{
    const std::scoped_lock lock(mutex_);
    status_ = status;
}

}  // namespace svc
