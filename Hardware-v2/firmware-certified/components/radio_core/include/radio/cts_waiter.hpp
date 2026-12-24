// uses-cert: stamp-file GOLD 2C42-333C-31A7-6A2B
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
// uses-cert: stamp GOLD AE1A-05A4-4AEC-7414
class CtsWaiter {
public:
    /// The references must outlive the waiter. intb may be null: the line
    /// is optional and only shortens the wait.
    CtsWaiter(platform::ISpiDevice& bus,
              const core::IMonotonicClock& clock,
              IDelay& delay,
              const platform::IGpioPin* intb) noexcept;

    /// Returns ok once CTS is set. Fails with Timeout when it is not set
    /// within timeout; no poll starts after that limit. Also fails with
    /// ChipMute after kMuteReadsLimit reads of all ones in a row, with
    /// CommandRejected on ERR_CMD and with Bus on a failed transfer.
    [[nodiscard]] RadioStatus wait(core::Delay<core::ms> timeout);

private:
    /// Reads the status once: ok, NotReady or the error it shows.
    [[nodiscard]] RadioStatus pollOnce();

    /// Waits one poll period, cut at the deadline, or not at all when INTB
    /// is low. Never skips twice in a row, so a stuck line cannot spin the
    /// loop. Timeout when there is no time left for another poll.
    [[nodiscard]] RadioStatus pauseBeforePoll(core::Instant<core::ms> deadline);

    /// True when the INTB line is wired and reads low. A line that cannot
    /// be read counts as high: it is only a hint.
    [[nodiscard]] bool isIntbAsserted() const;

    platform::ISpiDevice& bus_;
    const core::IMonotonicClock& clock_;
    IDelay& delay_;
    const platform::IGpioPin* intb_;
    bool shortcutTaken_ = false;
};

}  // namespace radio
