// uses-cert: stamp-file GOLD 42A9-FB4F-33C4-CDBB
/// @file
/// What a tuner stands on in the host tests, and what it wrote.
#pragma once

#include <vector>

#include "fake_boot_status.hpp"
#include "fake_radio_spi.hpp"
#include "radio/stc_waiter.hpp"

namespace radio_test {

/// Fake chip, transport, STC wait and a boot state.
// uses-cert: stamp GOLD 5AEF-2CDA-F9BC-EAF9
struct TunerRig {
    /// A rig whose chip runs this boot state.
    // uses-cert: stamp GOLD 9227-3857-D61A-3FBD
    explicit TunerRig(const radio::BootState& state) noexcept : boot(state) {}

    /// Fake clock.
    FakeRadioTime time;
    /// Scripted chip.
    FakeRadioSpi spi{time};
    /// CTS wait.
    radio::CtsWaiter cts{spi, time, time, nullptr};
    /// Commands.
    radio::SiTransport transport{spi, cts};
    /// STC wait.
    radio::StcWaiter stc{transport, time, time};
    /// Boot state the tuner asks.
    FakeBootStatus boot;

    /// The commands written, oldest first, without the reads.
    // uses-cert: stamp GOLD F3F0-298C-27E3-DCDD
    [[nodiscard]] std::vector<Bytes> writes() const
    {
        std::vector<Bytes> written;
        for (const Transfer& each : spi.transfers()) {
            if (each.wanted == 0) {
                written.push_back(each.out);
            }
        }
        return written;
    }
};

/// The bytes of an array as the vector the rig records.
template <typename Array>
// uses-cert: stamp GOLD 55CA-8D50-6821-B20B
[[nodiscard]] Bytes bytesOf(const Array& array)
{
    return Bytes(array.begin(), array.end());
}

}  // namespace radio_test
