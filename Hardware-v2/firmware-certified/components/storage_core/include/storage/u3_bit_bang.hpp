// uses-cert: stamp-file GOLD 8A2F-A674-66E3-A254
/// @file
/// Seam to the pads of U3 driven by hand.
#pragma once

#include <cstdint>

#include "core/pin_level.hpp"
#include "core/quantity.hpp"
#include "platform/platform_error.hpp"

namespace storage {

/// The pull the chip puts on DO.
enum class MisoPull : std::uint8_t {
    /// None.
    None,
    /// To ground.
    Down,
    /// To the supply.
    Up,
};

/// DO of U3 while CS is high, read with each pull. A released line reads
/// Low and then High.
// uses-cert: stamp GOLD 77B7-8BB3-AFAE-BB87
struct DoSample {
    /// Level with the pull-down.
    core::PinLevel pulledDown;
    /// Level with the pull-up.
    core::PinLevel pulledUp;
};

/// CS, SCLK, MOSI and MISO of U3, one step at a time.
// uses-cert: stamp GOLD 2369-F1AF-D69D-3C96
class IU3BitBang {
public:
    /// Lets the concrete object release its resources.
    virtual ~IU3BitBang() = default;

    /// Takes the pads: CS high, SCLK and MOSI low, MISO a floating input.
    [[nodiscard]] virtual platform::PlatformStatus claim() = 0;

    /// Drives chip select.
    virtual void setCs(core::PinLevel level) = 0;

    /// Turns MISO into an output at this level.
    virtual void driveMiso(core::PinLevel level) = 0;

    /// Turns MISO back into an input.
    virtual void releaseMiso() = 0;

    /// Clocks one byte out on MOSI, most significant bit first, mode 0.
    virtual void clockOut(std::uint8_t byte) = 0;

    /// Sets the pull of MISO.
    virtual void pullMiso(MisoPull pull) = 0;

    /// The level of MISO.
    [[nodiscard]] virtual core::PinLevel readMiso() = 0;

    /// Spins for this long.
    virtual void delay(core::Delay<core::us> time) = 0;

protected:
    /// Only concrete objects are built.
    IU3BitBang() = default;
    IU3BitBang(const IU3BitBang&) = delete;
    IU3BitBang& operator=(const IU3BitBang&) = delete;
};

/// The pads of U3 when its answers are read too.
// uses-cert: stamp GOLD DFFF-AB30-49CB-337C
class IU3ReadPins : public IU3BitBang {
public:
    /// Clocks one byte in from MISO with MOSI low, mode 0.
    [[nodiscard]] virtual std::uint8_t clockIn() = 0;

    /// Lets the four pads go: none driven and none pulled.
    virtual void park() = 0;
};

}  // namespace storage
