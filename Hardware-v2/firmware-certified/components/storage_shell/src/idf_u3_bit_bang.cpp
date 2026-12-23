// uses-cert: stamp-file GOLD F8B4-6C61-8F97-428E
/// @file
/// GPIO calls in the order of the safe firmware.
#include "storage_shell/idf_u3_bit_bang.hpp"

#include <cstdint>

#include "driver/gpio.h"
#include "esp_rom_sys.h"

#include "platform/board_constants.hpp"
#include "storage/u3_recovery_constants.hpp"
#include "storage_shell/idf_status.hpp"

namespace storage_shell {
namespace {

/// The pad as the driver names it.
// uses-cert: stamp GOLD A219-0A92-75AB-10D9
gpio_num_t padOf(core::GpioNumber pin) noexcept
{
    return static_cast<gpio_num_t>(pin.value());
}

/// The level as the driver takes it.
// uses-cert: stamp GOLD EE2C-FDB2-5E3E-096F
std::uint32_t bitOf(core::PinLevel level) noexcept
{
    return level == core::PinLevel::High ? 1 : 0;
}

/// A reset pad that drives this level from its first moment.
// uses-cert: stamp GOLD 70BB-59C0-6CF2-3F1C
platform::PlatformStatus output(core::GpioNumber pin, core::PinLevel level)
{
    const gpio_num_t pad = padOf(pin);
    return idfStatus(gpio_reset_pin(pad))
        .and_then([&] {
            return idfStatus(gpio_set_level(pad, bitOf(level)));
        })
        .and_then([&] {
            return idfStatus(gpio_set_direction(pad, GPIO_MODE_OUTPUT));
        });
}

/// A reset pad that only listens, with no pull.
// uses-cert: stamp GOLD EAA3-3959-91F2-B6C1
platform::PlatformStatus input(core::GpioNumber pin)
{
    const gpio_num_t pad = padOf(pin);
    return idfStatus(gpio_reset_pin(pad))
        .and_then([&] {
            return idfStatus(gpio_set_direction(pad, GPIO_MODE_INPUT));
        })
        .and_then([&] {
            return idfStatus(gpio_set_pull_mode(pad, GPIO_FLOATING));
        });
}

}  // namespace

// uses-cert: stamp GOLD B01A-3621-F451-5CB3
platform::PlatformStatus IdfU3BitBang::claim()
{
    return output(platform::kPinExtFlashCs, core::PinLevel::High)
        .and_then([] {
            return output(platform::kPinExtFlashSclk, core::PinLevel::Low);
        })
        .and_then([] {
            return output(platform::kPinExtFlashMosi, core::PinLevel::Low);
        })
        .and_then([] { return input(platform::kPinExtFlashMiso); });
}

// uses-cert: stamp GOLD E4E2-C099-E447-D4F5
void IdfU3BitBang::setCs(core::PinLevel level)
{
    static_cast<void>(
        gpio_set_level(padOf(platform::kPinExtFlashCs), bitOf(level)));
}

// uses-cert: stamp GOLD 80B4-8282-FE0F-420B
void IdfU3BitBang::driveMiso(core::PinLevel level)
{
    const gpio_num_t pad = padOf(platform::kPinExtFlashMiso);
    static_cast<void>(gpio_set_direction(pad, GPIO_MODE_OUTPUT));
    static_cast<void>(gpio_set_level(pad, bitOf(level)));
}

// uses-cert: stamp GOLD F70C-C9B8-75BE-8FD1
void IdfU3BitBang::releaseMiso()
{
    static_cast<void>(gpio_set_direction(
        padOf(platform::kPinExtFlashMiso), GPIO_MODE_INPUT));
}

// uses-cert: stamp GOLD E0FA-2EE3-4527-1F27
void IdfU3BitBang::clockOut(std::uint8_t byte)
{
    const gpio_num_t clock = padOf(platform::kPinExtFlashSclk);
    for (std::uint8_t mask = storage::kFirstBitMask; mask != 0;
         mask = static_cast<std::uint8_t>(mask >> 1)) {
        const std::uint32_t bit = (byte & mask) != 0 ? 1 : 0;
        static_cast<void>(
            gpio_set_level(padOf(platform::kPinExtFlashMosi), bit));
        delay(storage::kBitBangHalfPeriod);
        static_cast<void>(gpio_set_level(clock, 1));
        delay(storage::kBitBangHalfPeriod);
        static_cast<void>(gpio_set_level(clock, 0));
    }
}

// uses-cert: stamp GOLD F6FC-D53A-2B71-40C0
void IdfU3BitBang::pullMiso(storage::MisoPull pull)
{
    gpio_pull_mode_t mode = GPIO_FLOATING;
    if (pull == storage::MisoPull::Down) {
        mode = GPIO_PULLDOWN_ONLY;
    } else if (pull == storage::MisoPull::Up) {
        mode = GPIO_PULLUP_ONLY;
    }
    static_cast<void>(
        gpio_set_pull_mode(padOf(platform::kPinExtFlashMiso), mode));
}

// uses-cert: stamp GOLD 464C-7238-3F1C-C271
core::PinLevel IdfU3BitBang::readMiso()
{
    return gpio_get_level(padOf(platform::kPinExtFlashMiso)) != 0
               ? core::PinLevel::High
               : core::PinLevel::Low;
}

// uses-cert: stamp GOLD 9736-6293-CE31-6AB3
void IdfU3BitBang::delay(core::Delay<core::us> time)
{
    esp_rom_delay_us(static_cast<std::uint32_t>(time.value()));
}

}  // namespace storage_shell
