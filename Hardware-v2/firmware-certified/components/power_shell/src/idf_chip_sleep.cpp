// uses-cert: stamp-file GOLD 0EA1-9FC9-33F4-C82B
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

// uses-cert: stamp GOLD 30D6-5B5C-8DE2-C187
platform::PlatformStatus IdfChipSleep::quiet()
{
    watched_ = esp_task_wdt_status(nullptr) == ESP_OK ? Watched::Yes
                                                      : Watched::No;
    const platform::PlatformStatus unwatched =
        watched_ == Watched::Yes ? checked(esp_task_wdt_delete(nullptr))
                                 : platform::PlatformStatus{};
    return unwatched.and_then(holdAnalogLow).and_then(armWakes);
}

// uses-cert: stamp GOLD BA3E-1FEA-9F85-9276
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

// uses-cert: stamp GOLD 1769-FDA5-F327-8E14
platform::PlatformStatus IdfChipSleep::wake()
{
    // Every step is tried even after a failure: a hold left on would keep
    // ENABLE_ANALOG low through the restart.
    const platform::PlatformStatus disarmed = disarmWakes();
    const platform::PlatformStatus released = releaseAnalogLow();
    const platform::PlatformStatus watched = rewatch();
    return disarmed.and_then([&released] { return released; })
        .and_then([&watched] { return watched; });
}

// uses-cert: stamp GOLD 57D4-5C0A-E9C0-7BA2
void IdfChipSleep::restart()
{
    esp_restart();
}

// uses-cert: stamp GOLD 40F3-E7B3-F167-67F2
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

// uses-cert: stamp GOLD F78D-2CB2-3641-CC70
platform::PlatformStatus IdfChipSleep::disarmWakes() noexcept
{
    static_cast<void>(esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_GPIO));
    return checked(gpio_wakeup_disable(pinOf(platform::kPinBootButton)))
        .and_then([] {
            return checked(
                gpio_wakeup_disable(pinOf(platform::kPinPowerAlert)));
        });
}

// uses-cert: stamp GOLD 67EA-6850-7742-55CE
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
