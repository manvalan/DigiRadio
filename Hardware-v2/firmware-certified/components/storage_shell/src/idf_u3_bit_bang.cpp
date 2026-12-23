// uses-cert: stamp-file GOLD 04BE-BD8E-454D-2887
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

/// A reset pad that neither drives nor pulls.
// uses-cert: stamp GOLD 18F4-4CD8-9BE4-0AD7
void floating(core::GpioNumber pin) noexcept
{
    const gpio_num_t pad = padOf(pin);
    static_cast<void>(gpio_reset_pin(pad));
    static_cast<void>(gpio_set_direction(pad, GPIO_MODE_DISABLE));
    static_cast<void>(gpio_set_pull_mode(pad, GPIO_FLOATING));
}

}  // namespace

// uses-cert: stamp GOLD 46FD-FBF3-E7D7-95B5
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

// uses-cert: stamp GOLD 700C-E316-1F76-9EB9
void IdfU3BitBang::setCs(core::PinLevel level)
{
    static_cast<void>(
        gpio_set_level(padOf(platform::kPinExtFlashCs), bitOf(level)));
}

// uses-cert: stamp GOLD A5BD-6922-4C51-4233
void IdfU3BitBang::driveMiso(core::PinLevel level)
{
    const gpio_num_t pad = padOf(platform::kPinExtFlashMiso);
    static_cast<void>(gpio_set_direction(pad, GPIO_MODE_OUTPUT));
    static_cast<void>(gpio_set_level(pad, bitOf(level)));
}

// uses-cert: stamp GOLD 03AA-A75F-6848-93AA
void IdfU3BitBang::releaseMiso()
{
    static_cast<void>(gpio_set_direction(
        padOf(platform::kPinExtFlashMiso), GPIO_MODE_INPUT));
}

// uses-cert: stamp GOLD 0B92-E9FC-084C-6830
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

// uses-cert: stamp GOLD 8AE5-EFFF-90FE-981B
std::uint8_t IdfU3BitBang::clockIn()
{
    const gpio_num_t clock = padOf(platform::kPinExtFlashSclk);
    std::uint8_t in = 0;
    for (std::uint8_t mask = storage::kFirstBitMask; mask != 0;
         mask = static_cast<std::uint8_t>(mask >> 1)) {
        static_cast<void>(
            gpio_set_level(padOf(platform::kPinExtFlashMosi), 0));
        delay(storage::kBitBangHalfPeriod);
        static_cast<void>(gpio_set_level(clock, 1));
        if (readMiso() == core::PinLevel::High) {
            in = static_cast<std::uint8_t>(in | mask);
        }
        delay(storage::kBitBangHalfPeriod);
        static_cast<void>(gpio_set_level(clock, 0));
    }
    return in;
}

// CS goes last: its pull-up on the board keeps U3 deselected.
// uses-cert: stamp GOLD C31D-C413-E418-F28D
void IdfU3BitBang::park()
{
    floating(platform::kPinExtFlashSclk);
    floating(platform::kPinExtFlashMosi);
    floating(platform::kPinExtFlashMiso);
    floating(platform::kPinExtFlashCs);
}

// uses-cert: stamp GOLD 5847-276E-1240-4198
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

// uses-cert: stamp GOLD 683D-9FBE-356A-535D
core::PinLevel IdfU3BitBang::readMiso()
{
    return gpio_get_level(padOf(platform::kPinExtFlashMiso)) != 0
               ? core::PinLevel::High
               : core::PinLevel::Low;
}

// uses-cert: stamp GOLD A433-AAB1-DC50-0553
void IdfU3BitBang::delay(core::Delay<core::us> time)
{
    esp_rom_delay_us(static_cast<std::uint32_t>(time.value()));
}

}  // namespace storage_shell
