// uses-cert: stamp-file GOLD 0A18-E354-73DF-9752
/// @file
/// A PostBootConfigurator over the scripted SPI device.
#pragma once

#include <algorithm>
#include <span>
#include <vector>

#include "fake_radio_spi.hpp"
#include "fake_radio_time.hpp"
#include "radio/cts_waiter.hpp"
#include "radio/post_boot_configurator.hpp"
#include "radio/si_transport.hpp"
#include "radio_test_constants.hpp"

namespace radio_test {

/// Configurator with its transport, deadline and recording chip.
// uses-cert: stamp GOLD EB12-FF9C-84C9-30DF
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
    radio::PostBootConfigurator setup{transport};

    /// Configures the application of the band.
    // uses-cert: stamp GOLD E5AF-2ED9-E9A7-23C9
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
    // uses-cert: stamp GOLD 7156-FB8D-0728-89E5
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
