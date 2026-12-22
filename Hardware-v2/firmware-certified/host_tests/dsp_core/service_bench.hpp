// uses-cert: stamp-file GOLD 1D89-91C9-53CE-76A6
/// @file
/// The DSP service on fake hardware, shared by the host tests of the
/// service and of its task tick.
#pragma once

#include <cstdint>
#include <fstream>
#include <iterator>
#include <utility>
#include <vector>

#include "dsp/dsp_service.hpp"
#include "dsp_test_constants.hpp"
#include "fakes.hpp"

namespace dsp::test {

using Buffer = std::vector<std::uint8_t>;
using State = dsp::DspState;

/// The bytes of a register value, high byte first.
// uses-cert: stamp GOLD CAAF-E989-8ACA-133A
inline Buffer registerBytes(std::uint16_t value)
{
    return {static_cast<std::uint8_t>(value >> dsp::kByteBits),
            static_cast<std::uint8_t>(value & dsp::kByteMask)};
}

/// The committed image of program v5.
// uses-cert: stamp GOLD 6965-2D95-A05E-3D02
inline Buffer committedImage()
{
    std::ifstream file{DSP_PROGRAM_V5_PATH, std::ios::binary};
    return {std::istreambuf_iterator<char>{file}, {}};
}

/// Delay that also notes the state of the service at each wait.
// uses-cert: stamp GOLD 7BE0-E244-C53A-9272
class ProbeDelay : public dsp::fakes::FakeDelay {
public:
    using FakeDelay::FakeDelay;

    /// Looks at this service from now on.
    // uses-cert: stamp GOLD 4B09-D96A-CF88-D255
    void watch(const dsp::DspService& service) { service_ = &service; }

    /// Records the wait and the state seen during it.
    // uses-cert: stamp GOLD 0064-4ABE-7C6E-D68F
    void waitMs(std::uint32_t milliseconds) override
    {
        FakeDelay::waitMs(milliseconds);
        if (service_ != nullptr) {
            seen_.push_back(service_->state());
        }
    }

    /// The states seen, in order.
    // uses-cert: stamp GOLD 3A9E-F146-97D2-0A57
    [[nodiscard]] const std::vector<State>& seen() const { return seen_; }

private:
    const dsp::DspService* service_ = nullptr;
    std::vector<State> seen_;
};

/// The fake hardware.
// uses-cert: stamp GOLD 2619-A7A7-DBC4-E95A
struct Board {
    /// Calls on the fakes.
    dsp::fakes::CallLog log;
    /// Start pins.
    dsp::fakes::FakeDspPins pins{log};
    /// Delay that watches the service.
    ProbeDelay delay{log};
    /// Analog supply.
    dsp::fakes::FakeAnalogPower power;
    /// Slave port of the chip.
    dsp::fakes::FakeAdauBus bus{log};
    /// Registers over the bus.
    dsp::AdauRegisters registers{bus};
};

/// The service with the real boot and loader, over an image.
// uses-cert: stamp GOLD 6252-4D3C-D90A-8079
struct Bench {
    /// A chip that answers as a healthy one.
    // uses-cert: stamp GOLD 7136-2068-852D-810C
    explicit Bench(Buffer source = committedImage())
        : bytes(std::move(source))
    {
        serve(dsp::test::kPllLockAddress, dsp::test::kPllLocked);
        serve(dsp::test::kCoreStatusAddress, dsp::test::kCoreRunning);
        serve(dsp::test::kSerialByte50Address,
              dsp::test::kExportSerialByte);
        board.delay.watch(service);
    }

    /// Forces the value of a register of the chip.
    // uses-cert: stamp GOLD 8799-0F18-E5CD-F280
    void serve(std::uint16_t address, std::uint16_t value)
    {
        board.bus.serve(address, registerBytes(value));
    }

    /// The fake hardware.
    Board board;
    /// Stored options of the board.
    dsp::fakes::FakeBoardOptions options;
    /// Bytes of the program image.
    Buffer bytes;
    /// The parsed program.
    dsp::ProgramImage image{*dsp::ProgramImage::parse(bytes)};
    /// SPI-mode start.
    dsp::AdauBoot boot{board.registers,
                       {board.pins, board.delay, board.power}};
    /// Program download.
    dsp::ProgramLoader loader{board.bus, board.delay};
    /// The service under test.
    dsp::DspService service{{board.power, boot, loader, image, options,
                             board.registers, board.pins}};
};

}  // namespace dsp::test
