// uses-cert: stamp-file GOLD ED68-D1A4-F467-3661
/// @file
/// A PostBootConfigurator over the scripted SPI device.
#pragma once

#include <algorithm>
#include <span>
#include <vector>

#include "factory_setup.hpp"
#include "fake_radio_spi.hpp"
#include "fake_radio_time.hpp"
#include "radio/cts_waiter.hpp"
#include "radio/post_boot_configurator.hpp"
#include "radio/si_transport.hpp"
#include "radio_test_constants.hpp"

namespace radio_test {

/// Configurator with its transport, deadline and recording chip.
// uses-cert: stamp GOLD 0F48-F328-59DD-21BD
struct ConfiguratorRig {
    /// Fake clock.
    FakeRadioTime time;
    /// Fake chip.
    FakeRadioSpi spi{time};
    /// CTS wait.
    radio::CtsWaiter waiter{spi, time, time, nullptr};
    /// Commands.
    radio::SiTransport transport{spi, waiter};
    /// The unit under test.
    radio_test::FactorySetup setup{transport};

    /// Configures the application of the band.
    // uses-cert: stamp GOLD 7E3B-D9DE-8A64-38A7
    [[nodiscard]] radio::RadioStatus apply(radio::Band band)
    {
        const auto image = band == radio::Band::Fm
                               ? radio::SysImage::FmApplication
                               : radio::SysImage::DabApplication;
        const radio::BootDeadline deadline(time);
        return setup.apply(*radio::RunningApplication::from(image, band),
                           deadline);
    }

    /// The writes the chip received, in order.
    // uses-cert: stamp GOLD A083-550D-6E69-C5BB
    [[nodiscard]] std::vector<Bytes> writes() const
    {
        std::vector<Bytes> found;
        for (const Transfer& each : spi.transfers()) {
            if (each.wanted == 0) {
                found.push_back(each.out);
            }
        }
        return found;
    }
};

}  // namespace radio_test
