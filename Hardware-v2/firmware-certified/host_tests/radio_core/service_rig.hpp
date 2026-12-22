// uses-cert: stamp-file GOLD 8005-6CB4-4999-1F50
/// @file
/// A RadioService over the fakes.
#pragma once

#include <vector>

#include "boot_fakes.hpp"
#include "crystal_values.hpp"
#include "fake_flash_reader.hpp"
#include "fake_xtal_stores.hpp"
#include "image_test_constants.hpp"
#include "radio/crystal_settings.hpp"
#include "radio/gated_reset_pin.hpp"
#include "radio/gated_spi_device.hpp"
#include "radio/post_boot_configurator.hpp"
#include "radio/radio_service.hpp"
#include "service_fakes.hpp"

namespace radio_test {

/// What the image store of a rig holds.
enum class StoreSetup : std::uint8_t {
    Good,
    Erased,
    BadPatch,
    BadDab,
    BadFm,
    UnalignedFm
};

/// Flash, analog side and watchdog.
// uses-cert: stamp GOLD 0CD7-4DC2-5AA8-0B20
struct ServiceSeams {
    /// Prepares the store.
    // uses-cert: stamp GOLD 5EAD-08AB-FD4F-AFCB
    explicit ServiceSeams(StoreSetup setup)
    {
        if (setup == StoreSetup::Erased) {
            flash.erase();
        }
        damage(setup);
    }

    /// Spoils the one image the setup names.
    // uses-cert: stamp GOLD 91C1-0941-AC46-7458
    void damage(StoreSetup setup)
    {
        if (setup == StoreSetup::BadPatch) {
            flash.flip(kImageOffsets[0]);
        }
        if (setup == StoreSetup::BadDab) {
            flash.flip(kMidSecondImage);
        }
        if (setup == StoreSetup::BadFm) {
            flash.flip(kImageOffsets[2]);
        }
        if (setup == StoreSetup::UnalignedFm) {
            flash.setHeader(kUnalignedSizeHeader);
        }
    }

    /// Image store.
    FakeFlashReader flash;
    /// Analog section.
    FakeAnalog analog;
    /// Watchdog.
    FakeAlive alive;
    /// Crystal values of the boot.
    radio::CrystalSettings crystal{kBootResolved};
    /// Record of a calibration.
    FakeXtalStore store;
};

/// The analog window and the gates of the chip.
// uses-cert: stamp GOLD DD40-0C1A-3E93-A2CD
struct ServiceGates {
    /// Gates over the line and the chip.
    // uses-cert: stamp GOLD 177E-1DDB-5E6E-FD34
    ServiceGates(const radio::IAnalogState& analog,
                 platform::IGpioPin& line,
                 platform::ISpiDevice& chip)
        : window(analog), rstb(line, window), bus(chip, window)
    {
    }

    /// Power-on in use.
    radio::AnalogWindow window;
    /// Gated RSTB.
    radio::GatedResetPin rstb;
    /// Gated SPI.
    radio::GatedSpiDevice bus;
};

/// The lines of the chip, the transport and the STC wait.
// uses-cert: stamp GOLD 4A9B-9DAA-8AFB-0B60
struct ServiceWires {
    /// Wires the chip of a bench.
    // uses-cert: stamp GOLD E2D3-97C4-41DF-1A4A
    ServiceWires(Bench& bench,
                 ServiceChip& chip,
                 const radio::IAnalogState& analog)
        : pin(bench.journal),
          gates(analog, pin, chip),
          delay(bench.time, bench.journal),
          waiter(gates.bus, bench.time, bench.time, nullptr),
          transport(gates.bus, waiter),
          stc(transport, bench.time, bench.time),
          setup(transport)
    {
    }

    /// RSTB.
    JournalPin pin;
    /// Window and gates.
    ServiceGates gates;
    /// Delay of the boot.
    JournalDelay delay;
    /// CTS wait.
    radio::CtsWaiter waiter;
    /// Commands.
    radio::SiTransport transport;
    /// STC wait.
    radio::StcWaiter stc;
    /// Configuration after BOOT.
    radio::PostBootConfigurator setup;
};

/// The service and everything around it.
// uses-cert: stamp GOLD 3A2D-0887-B26C-3CF0
struct ServiceRig {
    /// A rig with this store.
    // uses-cert: stamp GOLD 7122-38AB-E928-187D
    explicit ServiceRig(StoreSetup setup = StoreSetup::Good) : seams(setup) {}

    /// Clock, journal and boot chip.
    Bench bench;
    /// Chip the service talks to.
    ServiceChip chip{bench.chip};
    /// Store, analog side and watchdog.
    ServiceSeams seams;
    /// Lines and transport.
    ServiceWires wires{bench, chip, seams.analog};
    /// Synthetic images of the boot.
    Images images;
    /// Boot of the chip.
    radio::BootLoader loader{
        {wires.transport, wires.gates.rstb, wires.delay, bench.time,
         wires.setup},
        {images.patch, images.fm, images.dab},
        seams.crystal};
    /// The unit under test.
    radio::RadioService service{{loader, wires.transport, wires.stc,
                                 seams.flash, wires.gates.window,
                                 seams.alive,
                                 {seams.crystal, seams.store,
                                  wires.delay}}};

    /// The opcodes written to the chip, oldest first.
    // uses-cert: stamp GOLD D0C2-3DF8-61DD-8BD7
    [[nodiscard]] std::vector<std::uint32_t> opcodes() const
    {
        std::vector<std::uint32_t> sent;
        for (const Event& each : bench.journal) {
            if (each.step == Step::Command) {
                sent.push_back(each.value);
            }
        }
        return sent;
    }
};

}  // namespace radio_test
