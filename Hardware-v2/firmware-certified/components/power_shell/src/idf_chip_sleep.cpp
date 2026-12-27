// uses-cert: stamp-file GOLD 78EC-12D9-1A1F-2923
/// @file
/// ESP-IDF calls of the light sleep.

#include "power_shell/idf_chip_sleep.hpp"

#include <driver/gpio.h>
#include <esp_sleep.h>
#include <esp_system.h>
#include <esp_task_wdt.h>

#include <expected>

#include "platform/board_constants.hpp"

namespace power_shell {

namespace {

/// The ESP-IDF pin of a board pin.
// uses-cert: stamp GOLD 8459-9FEF-9B0C-3FF3
gpio_num_t pinOf(core::GpioNumber pin) noexcept
{
    return static_cast<gpio_num_t>(pin.value());
}

/// Driver unless the call succeeded.
// uses-cert: stamp GOLD E1FE-6928-A2A3-2066
platform::PlatformStatus checked(esp_err_t code) noexcept
{
    if (code != ESP_OK) {
        return std::unexpected(platform::PlatformError::Driver);
    }
    return {};
}

/// ENABLE_ANALOG written low, then held there through the sleep.
// uses-cert: stamp GOLD 3EDF-374C-E91B-ABBC
platform::PlatformStatus holdAnalogLow() noexcept
{
    const gpio_num_t pin = pinOf(platform::kPinEnableAnalog);
    return checked(gpio_set_level(pin, 0)).and_then([pin] {
        return checked(gpio_hold_en(pin));
    });
}

/// The hold released with the pin written low first, so that it never
/// goes high before the restart (condition 4 of the Architetto).
// uses-cert: stamp GOLD 75E7-81B7-7E4C-154D
platform::PlatformStatus releaseAnalogLow() noexcept
{
    const gpio_num_t pin = pinOf(platform::kPinEnableAnalog);
    return checked(gpio_set_level(pin, 0)).and_then([pin] {
        return checked(gpio_hold_dis(pin));
    });
}

/// Whether that wake source is in the mask of the causes.
// uses-cert: stamp GOLD AA91-0ED6-3A3E-2A80
bool woke(std::uint32_t causes, esp_sleep_source_t source) noexcept
{
    return (causes & (1U << static_cast<std::uint32_t>(source))) != 0;
}

/// What the causes of the last wake say: a GPIO wake is the button while
/// it still reads low, PWR_ALERT otherwise.
// uses-cert: stamp GOLD 62CB-FADF-8005-1259
platform::WakeCause causeOf(std::uint32_t causes) noexcept
{
    if (woke(causes, ESP_SLEEP_WAKEUP_TIMER)) {
        return platform::WakeCause::Timer;
    }
    if (!woke(causes, ESP_SLEEP_WAKEUP_GPIO)) {
        return platform::WakeCause::Other;
    }
    return gpio_get_level(pinOf(platform::kPinBootButton)) == 0
               ? platform::WakeCause::Button
               : platform::WakeCause::PowerAlert;
}

}  // namespace

// uses-cert: stamp GOLD B770-BF6C-05C3-B844
platform::PlatformStatus IdfChipSleep::quiet()
{
    return holdAnalogLow().and_then(armWakes).and_then([this] {
        return unwatch();
    });
}

// uses-cert: stamp GOLD CA45-BB63-6A61-1A29
platform::WakeCause IdfChipSleep::sleep(const platform::SleepRequest& request)
{
    // Disabling a timer that was never enabled only says so: ignored.
    static_cast<void>(esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_TIMER));
    if (request.timer && esp_sleep_enable_timer_wakeup(
                             core::convertTo<core::us>(*request.timer)
                                 .value()) != ESP_OK) {
        return platform::WakeCause::Other;
    }
    if (esp_light_sleep_start() != ESP_OK) {
        return platform::WakeCause::Other;
    }
    return causeOf(esp_sleep_get_wakeup_causes());
}

// uses-cert: stamp GOLD 14B8-0453-B43D-73F4
platform::PlatformStatus IdfChipSleep::wake()
{
    // Every step is tried even after a failure: a hold left on would keep
    // ENABLE_ANALOG low through the restart.
    const platform::PlatformStatus watched = rewatch();
    const platform::PlatformStatus disarmed = disarmWakes();
    const platform::PlatformStatus released = releaseAnalogLow();
    return watched.and_then([&disarmed] { return disarmed; })
        .and_then([&released] { return released; });
}

// uses-cert: stamp GOLD D612-2CE6-1DDA-99AB
void IdfChipSleep::restart()
{
    esp_restart();
}

// uses-cert: stamp GOLD BB6B-D587-3042-F085
platform::PlatformStatus IdfChipSleep::armWakes() noexcept
{
    return checked(gpio_wakeup_enable(pinOf(platform::kPinBootButton),
                                      GPIO_INTR_LOW_LEVEL))
        .and_then([] {
            return checked(gpio_wakeup_enable(
                pinOf(platform::kPinPowerAlert), GPIO_INTR_LOW_LEVEL));
        })
        .and_then([] { return checked(esp_sleep_enable_gpio_wakeup()); });
}

// uses-cert: stamp GOLD B9AD-71A4-BA72-7232
platform::PlatformStatus IdfChipSleep::disarmWakes() noexcept
{
    static_cast<void>(esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_GPIO));
    return checked(gpio_wakeup_disable(pinOf(platform::kPinBootButton)))
        .and_then([] {
            return checked(
                gpio_wakeup_disable(pinOf(platform::kPinPowerAlert)));
        });
}

// uses-cert: stamp GOLD F2DF-9FFA-B6CE-B640
platform::PlatformStatus IdfChipSleep::unwatch() noexcept
{
    // A task that is not subscribed answers NOT_FOUND: nothing to undo.
    if (esp_task_wdt_status(nullptr) != ESP_OK) {
        watched_ = Watched::No;
        return {};
    }
    watched_ = Watched::Yes;
    return checked(esp_task_wdt_delete(nullptr));
}

// uses-cert: stamp GOLD 6BA9-9A48-C339-ED5C
platform::PlatformStatus IdfChipSleep::rewatch() noexcept
{
    const Watched was = watched_;
    watched_ = Watched::No;
    if (was == Watched::No) {
        return {};
    }
    return checked(esp_task_wdt_add(nullptr));
}

}  // namespace power_shell
