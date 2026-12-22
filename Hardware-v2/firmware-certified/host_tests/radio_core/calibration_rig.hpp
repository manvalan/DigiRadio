// uses-cert: stamp-file GOLD E66B-AB25-D64C-195E
/// @file
/// The commands of the calibration on a ServiceRig.
#pragma once

#include <optional>
#include <variant>

#include <gtest/gtest.h>

#include "fm_test_values.hpp"
#include "calibration_test_constants.hpp"
#include "service_rig.hpp"
#include "xtal_record_values.hpp"

namespace radio_test {

/// The channel of a test frequency.
// uses-cert: stamp GOLD BF26-E0A5-CB4F-ACB9
inline radio::FmFrequency station(std::uint32_t khz)
{
    return *radio_test::fmAt(khz);
}

/// A measure on the first station, and on the second when given.
// uses-cert: stamp GOLD 03ED-C97E-110A-1629
inline radio::RadioCommand measure(
    radio::ListeningPolicy policy,
    std::optional<radio::FmFrequency> second = std::nullopt)
{
    return radio::command::Calibration{radio::command::MeasureCrystal{
        station(kFirstStationKhz), second, policy}};
}

/// An application of these values.
// uses-cert: stamp GOLD 0E23-9B9B-BAC0-EAA6
inline radio::RadioCommand apply(const radio::command::ApplyCrystal& values)
{
    return radio::command::Calibration{values};
}

/// The application of the bias of the tests only.
// uses-cert: stamp GOLD 959C-3300-0C1F-22B5
inline radio::RadioCommand applyBias()
{
    return apply({radio::CrystalBias::fixed(kAppliedBias), std::nullopt,
                  std::nullopt});
}

/// The proposal of a measure that worked.
// uses-cert: stamp GOLD 5233-0BB8-B6E6-879F
inline radio::CrystalProposal proposalOf(const radio::CommandStatus& status)
{
    return std::get<radio::CrystalProposal>(**status.calibration);
}

/// The report of an application that worked.
// uses-cert: stamp GOLD 36BC-DCB8-1782-F782
inline radio::ApplyReport reportOf(const radio::CommandStatus& status)
{
    return std::get<radio::ApplyReport>(**status.calibration);
}

/// Why a calibration failed.
// uses-cert: stamp GOLD 042B-B363-5F6A-D953
inline radio::XtalError errorOf(const radio::CommandStatus& status)
{
    EXPECT_TRUE(status.calibration.has_value());
    EXPECT_FALSE(status.calibration->has_value());
    return status.calibration->error();
}

/// A rig whose first station is kSteps off.
// uses-cert: stamp GOLD 6D3A-F0F6-4D84-2757
struct CalibrationRig : ServiceRig {
    // uses-cert: stamp GOLD A125-39FF-1038-3268
    CalibrationRig()
    {
        chip.replies().hearStation(kFirstStationUnits, kSteps);
    }

    /// Carries out the command.
    // uses-cert: stamp GOLD B292-05A5-951B-2FF9
    radio::CommandStatus run(const radio::RadioCommand& command)
    {
        return service.handle(command);
    }
};

}  // namespace radio_test
