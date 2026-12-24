// uses-cert: stamp-file GOLD 111E-6D06-3F59-4512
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
// uses-cert: stamp GOLD B8CB-BD69-FEF4-3BEC
inline radio::FmFrequency station(std::uint32_t khz)
{
    return *radio_test::fmAt(khz);
}

/// A measure on the first station, and on the second when given.
// uses-cert: stamp GOLD F69A-2A2E-DB75-F3BE
inline radio::RadioCommand measure(
    radio::ListeningPolicy policy,
    std::optional<radio::FmFrequency> second = std::nullopt)
{
    return radio::command::Calibration{radio::command::MeasureCrystal{
        station(kFirstStationKhz), second, policy}};
}

/// An application of these values.
// uses-cert: stamp GOLD 1DF8-8F0B-B4E1-CD92
inline radio::RadioCommand apply(const radio::command::ApplyCrystal& values)
{
    return radio::command::Calibration{values};
}

/// The application of the bias of the tests only.
// uses-cert: stamp GOLD BA5C-FE66-B55C-5B84
inline radio::RadioCommand applyBias()
{
    return apply({radio::CrystalBias::fixed(kAppliedBias), std::nullopt,
                  std::nullopt});
}

/// The proposal of a measure that worked.
// uses-cert: stamp GOLD 24B4-36C9-168A-0A8F
inline radio::CrystalProposal proposalOf(const radio::CommandStatus& status)
{
    return std::get<radio::CrystalProposal>(**status.calibration);
}

/// The report of an application that worked.
// uses-cert: stamp GOLD B211-C0A2-988D-68CF
inline radio::ApplyReport reportOf(const radio::CommandStatus& status)
{
    return std::get<radio::ApplyReport>(**status.calibration);
}

/// Why a calibration failed.
// uses-cert: stamp GOLD D4FE-08EC-692A-DC2A
inline radio::XtalError errorOf(const radio::CommandStatus& status)
{
    EXPECT_TRUE(status.calibration.has_value());
    EXPECT_FALSE(status.calibration->has_value());
    return status.calibration->error();
}

/// A rig whose first station is kSteps off.
// uses-cert: stamp GOLD 1593-0D50-722A-AE23
struct CalibrationRig : ServiceRig {
    // uses-cert: stamp GOLD 574C-5D2E-3148-8E4B
    CalibrationRig()
    {
        chip.replies().hearStation(kFirstStationUnits, kSteps);
    }

    /// Carries out the command.
    // uses-cert: stamp GOLD 1CF9-6B21-0E67-905F
    radio::CommandStatus run(const radio::RadioCommand& command)
    {
        return service.handle(command);
    }
};

}  // namespace radio_test
