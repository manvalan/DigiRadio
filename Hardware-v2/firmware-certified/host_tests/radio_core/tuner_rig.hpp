// uses-cert: stamp-file GOLD 0DB5-C13C-06A6-D367
/// @file
/// What a tuner stands on in the host tests, and what it wrote.
#pragma once

#include <vector>

#include "fake_boot_status.hpp"
#include "fake_radio_spi.hpp"
#include "radio/stc_waiter.hpp"

namespace radio_test {

/// Fake chip, transport, STC wait and a boot state.
// uses-cert: stamp GOLD CB02-E773-DA52-6DA3
struct TunerRig {
    /// A rig whose chip runs this boot state.
    // uses-cert: stamp GOLD 2E00-56E0-011D-1599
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
    // uses-cert: stamp GOLD 470B-3812-EAF6-E720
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
// uses-cert: stamp GOLD 17CD-93FF-FF52-C50F
[[nodiscard]] Bytes bytesOf(const Array& array)
{
    return Bytes(array.begin(), array.end());
}

}  // namespace radio_test
