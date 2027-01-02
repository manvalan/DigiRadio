// uses-cert: stamp-file GOLD 1941-DA81-AE80-4E13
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

#include "mixing_bench.hpp"
#include "dsp/compressor_setup.hpp"
#include "dsp/core_probe.hpp"
#include "dsp/dsp_service.hpp"
#include "dsp/feature_applier.hpp"
#include "dsp/gated_adau_bus.hpp"
#include "dsp/gated_dsp_pins.hpp"
#include "dsp/safeload.hpp"
#include "dsp/sound_restoring_setup.hpp"
#include "dsp_test_constants.hpp"
#include "fakes.hpp"
#include "faulty_load_bus.hpp"

namespace dsp::test {

using Buffer = std::vector<std::uint8_t>;
using State = dsp::DspState;

/// The bytes of a register value, high byte first.
// uses-cert: stamp GOLD FF31-03B4-3720-C994
inline Buffer registerBytes(std::uint16_t value)
{
    return {static_cast<std::uint8_t>(value >> dsp::kByteBits),
            static_cast<std::uint8_t>(value & dsp::kByteMask)};
}

/// The committed image of program v6.
// uses-cert: stamp GOLD A2A0-EA2F-53D6-E12D
inline Buffer committedImage()
{
    std::ifstream file{DSP_PROGRAM_V6_PATH, std::ios::binary};
    return {std::istreambuf_iterator<char>{file}, {}};
}

/// Delay that also notes the state of the service at each wait.
// uses-cert: stamp GOLD 6838-3D60-9EED-4880
class ProbeDelay : public dsp::fakes::FakeDelay {
public:
    using FakeDelay::FakeDelay;

    /// Looks at this service from now on.
    // uses-cert: stamp GOLD EC1E-9D9B-08AC-2756
    void watch(const dsp::DspService& service) { service_ = &service; }

    /// Records the wait and the state seen during it.
    // uses-cert: stamp GOLD E750-FC9C-1BF4-011A
    void waitMs(std::uint32_t milliseconds) override
    {
        FakeDelay::waitMs(milliseconds);
        if (service_ != nullptr) {
            seen_.push_back(service_->state());
        }
    }

    /// The states seen, in order.
    // uses-cert: stamp GOLD 54F0-BC59-4483-909F
    [[nodiscard]] const std::vector<State>& seen() const { return seen_; }

private:
    const dsp::DspService* service_ = nullptr;
    std::vector<State> seen_;
};

/// The fake hardware.
// uses-cert: stamp GOLD E671-09EF-77AB-1AA7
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
    FaultyLoadBus bus{log};
    /// Registers over the bus.
    dsp::AdauRegisters registers{bus};
    /// Time since boot.
    dsp::fakes::FakeDspClock clock;
};

/// What the service is built from, over the fake hardware.
// uses-cert: stamp GOLD 8E6E-5F8C-0F21-E6FE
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

/// The equalizer of the running program, the owner of the wanted sound and
/// the setup of a downloaded program.
// uses-cert: stamp GOLD 04CE-E00A-5705-BA3A
struct SoundBench {
    /// Over the bus and delay of the task.
    // uses-cert: stamp GOLD 937B-7238-4259-D96C
    SoundBench(dsp::IAdauBus& bus, dsp::IDspDelay& delay,
               const dsp::ICoreProbe& probe)
        : writers(bus, delay),
          banks({writers.safeload, bus, probe, delay, writers.inputs}),
          desk({writers.safeload, writers.inputs, banks, probe}),
          compressor(bus, delay),
          mixing({writers.safeload, bus, delay, desk, features, banks,
                  writers.inputs}) {}

    /// Safeload over the bus, and the writer of the input strips.
    // uses-cert: stamp GOLD 30E5-6F66-9486-898A
    struct Writers {
        /// Over the bus and delay of the task.
        // uses-cert: stamp GOLD 3E41-B846-D032-F0C4
        Writers(dsp::IAdauBus& bus, dsp::IDspDelay& delay)
            : safeload(bus, delay), inputs(safeload, delay) {}

        dsp::SafeloadWriter safeload;
        dsp::mixer::InputStripWriter inputs;
    };

    /// The writers.
    Writers writers;
    /// The two banks of the equalizer.
    dsp::mixer::EqBankSwitch banks;
    /// The wanted sound.
    dsp::FeatureApplier features{banks};
    /// The input heard, or the beep.
    dsp::ListeningDesk desk;
    /// The curve of a downloaded program.
    dsp::CompressorSetup compressor;
    /// Mixer, equalizer and outputs.
    MixingBench mixing;
    /// What completes the downloaded program.
    dsp::SoundRestoringSetup startup{compressor, features, mixing.scenes};
};

/// The setup the service runs after a download: the one of the sound bench
/// unless a test puts the whole start of the firmware in front of it.
// uses-cert: stamp GOLD 8F18-66AA-BF45-1CDF
struct ChosenSetup final : dsp::IProgramSetup {
    /// Runs the chosen setup.
    // uses-cert: stamp GOLD 0011-7F85-BB72-A286
    std::expected<void, dsp::DspError> apply() override
    {
        return chosen->apply();
    }

    /// The setup that runs, set before the first download.
    dsp::IProgramSetup* chosen{nullptr};
};

/// The origin of the program on the chip and the setup run after each
/// download, which outlive the service.
// uses-cert: stamp GOLD 89EA-69E7-82A8-630C
struct OriginBench {
    /// Told by each finished download, or by a test that plays the bridge.
    dsp::ProgramOriginTracker origin;
    /// What the service runs after a download.
    ChosenSetup start;
};

/// The service with the real boot and loader, over an image.
// uses-cert: stamp GOLD 9C21-7239-16C4-5595
struct Bench : OriginBench {
    /// A chip that answers as a healthy one.
    // uses-cert: stamp GOLD AB0F-952C-FAEA-FC62
    explicit Bench(Buffer source = committedImage())
        : bytes(std::move(source))
    {
        serve(dsp::test::kPllLockAddress, dsp::test::kPllLocked);
        serve(dsp::test::kCoreStatusAddress, dsp::test::kCoreRunning);
        serve(dsp::test::kSerialByte50Address,
              dsp::test::kExportSerialByte);
        board.delay.watch(service);
        start.chosen = &sound.startup;
    }

    /// One step of the service at the time of the clock.
    // uses-cert: stamp GOLD D454-6EA2-B262-574D
    void step() { service.step(board.clock.now()); }

    /// One step after this much time.
    // uses-cert: stamp GOLD C533-4A90-4D1C-6275
    void stepAfter(std::chrono::milliseconds wait)
    {
        board.clock.advance(wait);
        step();
    }

    /// Forces the value of a register of the chip.
    // uses-cert: stamp GOLD 4038-6A1F-48C0-8660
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
                            parts.probe, {origin, start}};
};

}  // namespace dsp::test
