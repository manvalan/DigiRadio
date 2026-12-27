// uses-cert: stamp-file GOLD 7FF7-8C67-8F89-807D
/// @file
/// A RadioService over the fakes.
#pragma once

#include <vector>

#include "boot_fakes.hpp"
#include "crystal_values.hpp"
#include "fake_identity.hpp"
#include "fake_flash_reader.hpp"
#include "fake_u3_store.hpp"
#include "fake_xtal_stores.hpp"
#include "image_test_constants.hpp"
#include "radio/chosen_images.hpp"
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

/// The published scan data, and the RDS the job tests program.
// uses-cert: stamp GOLD 463F-78BE-B452-C6BE
struct ScanSeams {
    /// Published data.
    radio::ScanBox box;
    /// Silent unless a test programs it; a service asks its FM receiver.
    FakeIdentity identity{};
};

/// Flash, analog side and watchdog.
// uses-cert: stamp GOLD 0C74-A672-073A-399D
struct ServiceSeams {
    /// Prepares the store.
    // uses-cert: stamp GOLD BEDE-4B5A-6261-542D
    explicit ServiceSeams(StoreSetup setup,
                          const core::IMonotonicClock& clock)
        : scans{radio::ScanBox{clock}}
    {
        if (setup == StoreSetup::Erased) {
            flash.erase();
        }
        damage(setup);
    }

    /// Spoils the one image the setup names.
    // uses-cert: stamp GOLD 682F-90AA-B207-2BAE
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
    /// Image file on U3, not mounted.
    FakeU3Store u3;
    /// Analog section.
    FakeAnalog analog;
    /// Watchdog.
    FakeAlive alive;
    /// Crystal values of the boot.
    radio::CrystalSettings crystal{kBootResolved};
    /// Record of a calibration.
    FakeXtalStore store;
    /// Published scan data and RDS.
    ScanSeams scans;
};

/// The analog window and the gates of the chip.
// uses-cert: stamp GOLD 7DEB-3E31-44CC-A4E0
struct ServiceGates {
    /// Gates over the line and the chip.
    // uses-cert: stamp GOLD 3F85-5A70-6F7B-1A90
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
// uses-cert: stamp GOLD 9513-52E9-F72A-6401
struct ServiceWires {
    /// Wires the chip of a bench.
    // uses-cert: stamp GOLD CACD-C348-4D2A-EF15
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

/// The images of the rig: the synthetic ones of the boot and the choice
/// between the copies of the store.
// uses-cert: stamp GOLD C6A5-0F00-CAFB-5ABE
struct ServiceImages {
    /// Chooses over the store as the seams prepared it, in this order.
    // uses-cert: stamp GOLD 6B2E-ED78-6DB6-7BCE
    ServiceImages(const ServiceSeams& seams, radio::SourcePriority priority)
        : chosen{{seams.flash, seams.u3}, priority}
    {
    }

    /// Synthetic images of the boot.
    Images synthetic;
    /// The copies of the store.
    radio::ChosenImages chosen;
};

/// The service and everything around it.
// uses-cert: stamp GOLD 9127-C720-101E-D191
struct ServiceRig {
    /// A rig with this store, whose copies are tried in this order.
    // uses-cert: stamp GOLD 5377-4DB5-1473-B481
    explicit ServiceRig(
        StoreSetup setup = StoreSetup::Good,
        radio::SourcePriority priority = radio::SourcePriority::InternalFirst,
        radio::IPropertyWrites* writes = nullptr)
        : seams(setup, bench.time), images(seams, priority),
          service{{loader, wires.transport, wires.stc, images.chosen,
                   wires.gates.window, seams.alive,
                   {{seams.crystal, seams.store, wires.delay},
                    {seams.scans.box, bench.time},
                    writes}}}
    {
        wires.setup.addAfterPlan(writes);
    }

    /// Clock, journal and boot chip.
    Bench bench;
    /// Chip the service talks to.
    ServiceChip chip{bench.chip};
    /// Store, analog side and watchdog.
    ServiceSeams seams;
    /// Lines and transport.
    ServiceWires wires{bench, chip, seams.analog};
    /// Images of the boot and of the store.
    ServiceImages images;
    /// Boot of the chip.
    radio::BootLoader loader{
        {wires.transport, wires.gates.rstb, wires.delay, bench.time,
         wires.setup},
        {images.synthetic.patch, images.synthetic.fm,
         images.synthetic.dab},
        seams.crystal};
    /// The unit under test.
    radio::RadioService service;

    /// The opcodes written to the chip, oldest first.
    // uses-cert: stamp GOLD FE32-9B84-FE8B-D2F1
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
