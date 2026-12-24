// uses-cert: stamp-file GOLD B061-F30B-56CC-E7E7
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
// uses-cert: stamp GOLD D723-44C7-8A3B-8AC1
gpio_num_t padOf(core::GpioNumber pin) noexcept
{
    return static_cast<gpio_num_t>(pin.value());
}

/// The level as the driver takes it.
// uses-cert: stamp GOLD E5BC-1C8D-A5EA-A50D
std::uint32_t bitOf(core::PinLevel level) noexcept
{
    return level == core::PinLevel::High ? 1 : 0;
}

/// A reset pad that drives this level from its first moment.
// uses-cert: stamp GOLD A44E-08C3-8B10-B0C2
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
// uses-cert: stamp GOLD 4E5B-9DB2-826D-3C27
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
// uses-cert: stamp GOLD 974E-ED05-589E-BC5A
void floating(core::GpioNumber pin) noexcept
{
    const gpio_num_t pad = padOf(pin);
    static_cast<void>(gpio_reset_pin(pad));
    static_cast<void>(gpio_set_direction(pad, GPIO_MODE_DISABLE));
    static_cast<void>(gpio_set_pull_mode(pad, GPIO_FLOATING));
}

}  // namespace

// uses-cert: stamp GOLD AD88-AB25-0AAE-7041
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

// uses-cert: stamp GOLD E9EF-2789-0F3C-2F5A
void IdfU3BitBang::setCs(core::PinLevel level)
{
    static_cast<void>(
        gpio_set_level(padOf(platform::kPinExtFlashCs), bitOf(level)));
}

// uses-cert: stamp GOLD 479F-8511-7FC6-60C7
void IdfU3BitBang::driveMiso(core::PinLevel level)
{
    const gpio_num_t pad = padOf(platform::kPinExtFlashMiso);
    static_cast<void>(gpio_set_direction(pad, GPIO_MODE_OUTPUT));
    static_cast<void>(gpio_set_level(pad, bitOf(level)));
}

// uses-cert: stamp GOLD 5D4F-234F-8F1A-9173
void IdfU3BitBang::releaseMiso()
{
    static_cast<void>(gpio_set_direction(
        padOf(platform::kPinExtFlashMiso), GPIO_MODE_INPUT));
}

// uses-cert: stamp GOLD 975B-3C54-2225-FC0D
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

// uses-cert: stamp GOLD A07D-3C43-5C12-AC35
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
// uses-cert: stamp GOLD 971F-911A-4C03-07D3
void IdfU3BitBang::park()
{
    floating(platform::kPinExtFlashSclk);
    floating(platform::kPinExtFlashMosi);
    floating(platform::kPinExtFlashMiso);
    floating(platform::kPinExtFlashCs);
}

// uses-cert: stamp GOLD 45E6-25E3-435F-9A6C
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

// uses-cert: stamp GOLD 624D-4D62-CFEB-7BFE
core::PinLevel IdfU3BitBang::readMiso()
{
    return gpio_get_level(padOf(platform::kPinExtFlashMiso)) != 0
               ? core::PinLevel::High
               : core::PinLevel::Low;
}

// uses-cert: stamp GOLD F6EC-1ED5-CC54-00E9
void IdfU3BitBang::delay(core::Delay<core::us> time)
{
    esp_rom_delay_us(static_cast<std::uint32_t>(time.value()));
}

}  // namespace storage_shell
