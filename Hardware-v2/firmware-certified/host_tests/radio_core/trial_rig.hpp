// uses-cert: stamp-file GOLD BB82-21CB-C61E-6115
/// @file
/// A radio service with the writes of the trial image and a chip that keeps
/// the properties written to it, shared by the tests of the trial image.
#pragma once

#include <cstdint>
#include <optional>

#include "band_tune.hpp"
#include "fake_property_register.hpp"
#include "radio/trial_overrides.hpp"
#include "service_rig.hpp"
#include "trial_test_constants.hpp"

namespace trial_test {

/// The write of a word to a free address.
// uses-cert: stamp GOLD 86D5-967D-D77B-5029
inline radio::RadioCommand writeOf(std::uint16_t address, std::uint16_t word)
{
    return radio::command::ChipProperty{radio::command::WriteProperty{
        radio::PropertyAddress::writable(address).value(),
        radio::PropertyWord(word)}};
}

/// A radio service with the writes of the trial and a chip that keeps the
/// properties written to it.
// uses-cert: stamp GOLD 9422-0AFD-A521-C309
struct TrialRig {
    /// Builds the service and hands the register to its chip.
    // uses-cert: stamp GOLD 05E0-950B-2B44-2AD1
    TrialRig() { radio.chip.replies().air().properties = &chip; }

    /// Tunes the band after forgetting the values written so far.
    // uses-cert: stamp GOLD 12C8-0D04-EA5F-C21F
    void tune(radio::Band band) { radio_test::tuneAfresh(radio, chip, band); }

    /// Writes the free address with this word.
    // uses-cert: stamp GOLD 061D-DF08-076C-1EAA
    radio::CommandStatus write(std::uint16_t word)
    {
        return radio.service.handle(
            writeOf(trial_test::kFreeAddress, word));
    }

    /// The value of the free address written since the last tune.
    // uses-cert: stamp GOLD F067-1BC9-049A-7059
    [[nodiscard]] std::optional<std::uint16_t> written() const
    {
        return chip.valueOf(trial_test::kFreeAddress);
    }

    /// The writes the trial keeps.
    radio::TrialOverrides overrides;
    /// The service and its fake chip.
    radio_test::ServiceRig radio{radio_test::StoreSetup::Good,
                                 radio::SourcePriority::InternalFirst,
                                 &overrides};
    /// What the chip holds.
    radio_test::FakePropertyRegister chip;
};

}  // namespace trial_test
