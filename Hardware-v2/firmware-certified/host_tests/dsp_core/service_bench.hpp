// uses-cert: stamp-file GOLD 661B-4C79-0A36-9296
/// @file
/// The DSP service on fake hardware, shared by the host tests of the
/// service and of its task tick.
#pragma once

#include <chrono>
#include <cstdint>
#include <fstream>
#include <iterator>
#include <utility>
#include <vector>

#include "dsp/compressor_setup.hpp"
#include "dsp/core_probe.hpp"
#include "dsp/dsp_service.hpp"
#include "dsp/enhancement_applier.hpp"
#include "dsp/feature_applier.hpp"
#include "dsp/gated_adau_bus.hpp"
#include "dsp/gated_dsp_pins.hpp"
#include "dsp/safeload.hpp"
#include "dsp/sound_restoring_setup.hpp"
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
// uses-cert: stamp GOLD F741-2E6C-6358-228F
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
    /// Time since boot.
    dsp::fakes::FakeDspClock clock;
};

/// What the service is built from, over the fake hardware.
// uses-cert: stamp GOLD 63CE-2AF6-C384-202A
struct Parts {
    /// The fake hardware.
    Board& board;
    /// Bus that transfers only with the supply on.
    dsp::GatedAdauBus bus{board.bus, board.power};
    /// Pins driven only with the supply on.
    dsp::GatedDspPins pins{board.pins, board.power};
    /// Registers over the gated bus.
    dsp::AdauRegisters registers{bus};
    /// SPI-mode start.
    dsp::AdauBoot boot{registers, {pins, board.delay, board.power}};
    /// Program download.
    dsp::ProgramLoader loader{bus, board.delay};
    /// Core probe of the service and the controls.
    dsp::CoreProbe probe{registers};
};

/// The equalizer of the running program, over its safeload and stages.
// uses-cert: stamp GOLD 5BA0-0C76-887C-1016
struct EqWriting {
    /// Over the bus and delay of the task.
    // uses-cert: stamp GOLD 7AEA-5ED3-6CF0-F10F
    EqWriting(dsp::IAdauBus& bus, dsp::IDspDelay& delay,
              const dsp::ICoreProbe& probe)
        : safeload(bus, delay), stages(safeload, bus, probe) {}

    /// Safeload over the bus.
    dsp::SafeloadWriter safeload;
    /// Loads the stages.
    dsp::VerifiedStageWriter stages;
    /// EQ of the program.
    dsp::EqWriter eq{stages};
};

/// The owners of the wanted sound and the setup of a downloaded program.
// uses-cert: stamp GOLD 1104-EBAD-62AB-8AF3
struct SoundBench : EqWriting {
    /// Over the bus and delay of the task.
    // uses-cert: stamp GOLD 5399-7843-5F1C-4C05
    SoundBench(dsp::IAdauBus& bus, dsp::IDspDelay& delay,
               const dsp::ICoreProbe& probe)
        : EqWriting(bus, delay, probe),
          compressor(bus, delay),
          controls({bus, delay, probe}),
          enhancements(bus, delay, controls) {}

    /// The wanted sound.
    dsp::FeatureApplier features{eq};
    /// The curve of a downloaded program.
    dsp::CompressorSetup compressor;
    /// Controls of the running program.
    dsp::AudioControls controls;
    /// The wanted stereo and bass levels.
    dsp::EnhancementApplier enhancements;
    /// What completes the downloaded program.
    dsp::SoundRestoringSetup startup{compressor, features, enhancements};
};

/// The origin of the program on the chip, which outlives the service.
// uses-cert: stamp GOLD 063C-BD03-E444-9707
struct OriginBench {
    /// Told by each finished download, or by a test that plays the bridge.
    dsp::ProgramOriginTracker origin;
};

/// The service with the real boot and loader, over an image.
// uses-cert: stamp GOLD D2F6-9E69-E4B6-7A62
struct Bench : OriginBench {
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

    /// One step of the service at the time of the clock.
    // uses-cert: stamp GOLD 1334-5BF7-89C4-5010
    void step() { service.step(board.clock.now()); }

    /// One step after this much time.
    // uses-cert: stamp GOLD DF61-AEA8-52F5-B132
    void stepAfter(std::chrono::milliseconds wait)
    {
        board.clock.advance(wait);
        step();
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
    /// Start, download and probe.
    Parts parts{board};
    /// Equalizer, wanted sound and the setup of the program.
    SoundBench sound{parts.bus, board.delay, parts.probe};
    /// The service under test.
    dsp::DspService service{{board.power, parts.boot, parts.loader, image,
                             options, parts.registers, parts.pins},
                            parts.probe, {origin, sound.startup}};
};

}  // namespace dsp::test
