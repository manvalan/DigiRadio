// uses-cert: stamp-file GOLD 7851-759B-B3CA-53E1
/// @file
/// The radio task with a full DAB ensemble on the air.
#pragma once

#include <cstddef>
#include <optional>

#include <gtest/gtest.h>

#include "dab_task_test_constants.hpp"
#include "fake_dab_band.hpp"
#include "radio_task_rig.hpp"
#include "scan_test_constants.hpp"

namespace radio_shell_test {

/// A full DAB scan.
constexpr radio::ScanRequest kFullDabScan{
    .kind = radio::ScanKind::Full,
    .band = radio::Band::Dab,
    .budget = radio_test::kAmpleBudget};

/// One ensemble of kFullServices services on radio_test::kFirstChannel.
// uses-cert: stamp GOLD BD04-0880-352F-5D42
struct DabTaskRig : Rig {
    /// Puts the ensemble on the air of the chip.
    // uses-cert: stamp GOLD BA92-69B6-0D0E-3AD8
    DabTaskRig()
    {
        radio.chip.replies().air().dab = &dab;
        dab.air(radio_test::kFirstChannel,
                {.services = radio_test::kFullServices});
    }

    /// Whether a scan runs.
    // uses-cert: stamp GOLD 6668-ED22-6FE2-B1A8
    [[nodiscard]] bool scanning() const
    {
        return radio.service.scanActivity() == radio::ScanActivity::Running;
    }

    /// Ensembles on the air.
    radio_test::FakeDabBand dab;
};

/// Checks that the list holds the services of the ensemble, in order.
// uses-cert: stamp GOLD 36A1-1B89-7BCA-BCA9
inline void expectEnsemble(const std::optional<radio::ServiceList>& list)
{
    ASSERT_TRUE(list.has_value());
    const auto services = list->services();
    ASSERT_EQ(services.size(), radio_test::kFullServices);
    EXPECT_EQ(services.front().serviceId.value(), kFirstEnsembleFirstId);
    EXPECT_EQ(services.back().serviceId.value(), kFirstEnsembleLastId);
    EXPECT_EQ(services.front().name(), kFirstEnsembleLabel);
    EXPECT_EQ(services.back().componentCount, 1U);
}

}  // namespace radio_shell_test
