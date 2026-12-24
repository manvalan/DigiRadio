// uses-cert: stamp-file GOLD 70F9-F632-3E90-7F61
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
// uses-cert: stamp GOLD 2AF9-4D71-2568-0988
struct ScanSeams {
    /// Published data.
    radio::ScanBox box;
    /// Silent unless a test programs it; a service asks its FM receiver.
    FakeIdentity identity{};
};

/// Flash, analog side and watchdog.
// uses-cert: stamp GOLD 71E4-5F4B-EBD7-6BCA
struct ServiceSeams {
    /// Prepares the store.
    // uses-cert: stamp GOLD 2B61-133F-5D56-A776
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

/// The images of the rig: the synthetic ones of the boot and the choice
/// between the copies of the store, internal first.
// uses-cert: stamp GOLD 69E3-D5D9-D496-07A8
struct ServiceImages {
    /// Chooses over the store as the seams prepared it.
    // uses-cert: stamp GOLD E719-70F5-708C-6287
    explicit ServiceImages(const ServiceSeams& seams)
        : chosen{{seams.flash, seams.u3},
                 radio::SourcePriority::InternalFirst}
    {
    }

    /// Synthetic images of the boot.
    Images synthetic;
    /// The copies of the store.
    radio::ChosenImages chosen;
};

/// The service and everything around it.
// uses-cert: stamp GOLD 7701-C88A-7308-E057
struct ServiceRig {
    /// A rig with this store.
    // uses-cert: stamp GOLD BA92-C994-90E7-21C9
    explicit ServiceRig(StoreSetup setup = StoreSetup::Good)
        : seams(setup, bench.time)
    {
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
    ServiceImages images{seams};
    /// Boot of the chip.
    radio::BootLoader loader{
        {wires.transport, wires.gates.rstb, wires.delay, bench.time,
         wires.setup},
        {images.synthetic.patch, images.synthetic.fm,
         images.synthetic.dab},
        seams.crystal};
    /// The unit under test.
    radio::RadioService service{{loader, wires.transport, wires.stc,
                                 images.chosen, wires.gates.window,
                                 seams.alive,
                                 {{seams.crystal, seams.store,
                                   wires.delay},
                                  {seams.scans.box, bench.time}}}};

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
