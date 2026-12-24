// uses-cert: stamp-file GOLD A978-8544-5558-4885
/// @file
/// The installation as the health card names it.

#include <gtest/gtest.h>

#include "recovery_shell/health_install_report.hpp"
#include "recovery_shell/install_report_constants.hpp"

// uses-cert: stamp GOLD 5437-C623-06FC-A7B9
TEST(HealthInstallReport, NamesTheStageTheRefusalAndTheSlot)
{
    boot::InstallStatusCell cell;
    recovery_shell::HealthInstallReport report{cell};

    report.onInstall({recovery::InstallStage::Failed,
                      recovery::InstallRefusal::Flash,
                      boot::SlotContent::Empty});

    const boot::InstallStatus status = cell.get();
    EXPECT_EQ(status.stage, "failed");
    EXPECT_EQ(status.last, "flash");
    EXPECT_EQ(status.slot, "empty");
}

// uses-cert: stamp GOLD 162F-7B0E-B34E-7CA9
TEST(HealthInstallReport, LeavesOutWhatIsNotKnown)
{
    boot::InstallStatusCell cell;
    recovery_shell::HealthInstallReport report{cell};

    report.onInstall({recovery::InstallStage::Done, std::nullopt,
                      std::nullopt});

    const boot::InstallStatus status = cell.get();
    EXPECT_EQ(status.stage, "done");
    EXPECT_FALSE(status.last.has_value());
    EXPECT_EQ(status.slot, "unknown");
}
