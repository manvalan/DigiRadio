// uses-cert: stamp-file GOLD 3EC2-1F1B-A35D-14F1
/// @file
/// The light sleep over the chip and the pauses of the two radio stacks
/// (tasto-lungo-sonno.md, P7b and conditions 1, 3 and 4 of the Architetto).
#pragma once

#include "boot/boot_state_query.hpp"
#include "boot/delay.hpp"
#include "core/quantity.hpp"
#include "core/units.hpp"
#include "platform/chip_sleep.hpp"
#include "platform/radio_pause.hpp"
#include "platform/sleep_port.hpp"

namespace composition {

/// What the sleep acts through. All of it outlives the port.
// uses-cert: stamp GOLD 1A7F-2445-C2B2-55F6
struct PausingSleepParts {
    /// The chip side: watchdog, ENABLE_ANALOG, wake sources, restart.
    platform::IChipSleep& chip;
    /// The pause of BLE.
    platform::IRadioPause& ble;
    /// The pause of Wi-Fi and of the setup access point.
    platform::IRadioPause& network;
    /// Waits between two looks at a pause.
    boot::IDelay& delay;
    /// The state of the running image.
    const boot::IBootStateQuery& image;
};

/// Quiets the chip, then waits for BLE and for the network to pause, each
/// within its own time. Comes back by a restart, and only on a confirmed
/// image read at that moment; on any other image it restarts nothing and
/// resumes both stacks.
// uses-cert: stamp GOLD 5B66-879A-E46D-C7B8
class PausingSleepPort final : public platform::ISleepPort {
public:
    /// Takes the parts; touches nothing.
    explicit PausingSleepPort(const PausingSleepParts& parts) noexcept;

    /// The chip first, so that the waits never starve the watchdog; then
    /// BLE, then the network. A pause that does not come is a Timeout.
    [[nodiscard]] platform::PlatformStatus prepare() override;

    /// The sleep of the chip.
    [[nodiscard]] platform::WakeCause sleep(
        const platform::SleepRequest& request) override;

    /// Wakes the chip and comes back.
    [[nodiscard]] platform::PlatformStatus resume() override;

    /// Wakes the chip and comes back, whatever the wake says.
    void restart() override;

private:
    /// Asks the pause and waits for it up to that long.
    [[nodiscard]] platform::PlatformStatus pause(
        platform::IRadioPause& stack, core::Delay<core::ms> wait);

    /// The restart on a confirmed image, the stacks back on any other.
    void comeBack();

    PausingSleepParts parts_;
};

}  // namespace composition
