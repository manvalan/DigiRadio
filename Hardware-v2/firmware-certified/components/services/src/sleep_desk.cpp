// uses-cert: stamp-file GOLD 729E-5A1A-5A92-31FE
/// @file
/// The mailbox of the sleep.

#include "svc/sleep_desk.hpp"

#include <utility>

namespace svc {

// uses-cert: stamp GOLD 2898-9A58-112D-363F
SleepDesk::SleepDesk(const IAnalogStatus& analog) noexcept : analog_(analog) {}

// uses-cert: stamp GOLD 2479-3F63-3A8C-C75D
std::expected<void, SleepRequestError> SleepDesk::request(
    const SleepRequest& asked)
{
    if (std::holds_alternative<SleepStart>(asked) && !analog_.analogOn()) {
        return std::unexpected(SleepRequestError::AnalogOff);
    }
    const std::scoped_lock lock(mutex_);
    pending_ = asked;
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
