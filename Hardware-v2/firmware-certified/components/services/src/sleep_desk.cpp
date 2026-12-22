// uses-cert: stamp-file GOLD 55D1-77A5-A321-3981
/// @file
/// The mailbox of the sleep.

#include "svc/sleep_desk.hpp"

#include <utility>

namespace svc {

// uses-cert: stamp GOLD 6174-A9E1-CCC3-B9D9
SleepDesk::SleepDesk(const IAnalogStatus& analog) noexcept : analog_(analog) {}

// uses-cert: stamp GOLD 49E9-FBB1-EF68-8A9C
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

// uses-cert: stamp GOLD 53C4-43FE-B9F6-10A0
SleepStatus SleepDesk::status() const
{
    const std::scoped_lock lock(mutex_);
    return status_;
}

// uses-cert: stamp GOLD 5951-0705-DF19-8706
std::optional<SleepRequest> SleepDesk::take()
{
    const std::scoped_lock lock(mutex_);
    return std::exchange(pending_, std::nullopt);
}

// uses-cert: stamp GOLD E16E-8364-205C-3555
void SleepDesk::publish(const SleepStatus& status)
{
    const std::scoped_lock lock(mutex_);
    status_ = status;
}

}  // namespace svc
