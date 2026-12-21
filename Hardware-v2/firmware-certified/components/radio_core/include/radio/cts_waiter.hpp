// uses-cert: stamp-file GOLD E9C9-44F8-BDC9-660A
/// @file
/// Wait for the clear-to-send flag of the Si4684.
#pragma once

#include <cstdint>

#include "platform/gpio_pin.hpp"
#include "platform/spi_device.hpp"
#include "radio/radio_error.hpp"
#include "radio/time_seams.hpp"
#include "radio/transport_constants.hpp"

namespace radio {

/// Polls the status of the chip until it is ready for the next command.
// uses-cert: stamp GOLD 574B-8953-65B5-1F6F
class CtsWaiter {
public:
    /// The references must outlive the waiter. intb may be null: the line
    /// is optional and only shortens the wait.
    CtsWaiter(platform::ISpiDevice& bus,
              const IClockMs& clock,
              IDelay& delay,
              const platform::IGpioPin* intb) noexcept;

    /// Returns ok once CTS is set, at the latest timeoutMs from now.
    [[nodiscard]] RadioStatus wait(std::uint64_t timeoutMs);

private:
    /// Reads the status once: ok, NotReady or the error it shows.
    [[nodiscard]] RadioStatus pollOnce();

    platform::ISpiDevice& bus_;
    const IClockMs& clock_;
    IDelay& delay_;
    const platform::IGpioPin* intb_;
};

}  // namespace radio
