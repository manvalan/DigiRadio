// uses-cert: stamp-file GOLD CF8F-CB25-67DC-ED29
/// @file
/// The installation as the health card names it.

#include <gtest/gtest.h>

#include "recovery_shell/health_install_report.hpp"
#include "recovery_shell/install_report_constants.hpp"

// uses-cert: stamp GOLD 37EF-DB52-6165-6268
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

// uses-cert: stamp GOLD EFFF-EFD0-B86C-B9A2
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

// uses-cert: stamp GOLD E5AE-35D2-066B-C5CE
TEST(HealthInstallReport, NamesTheWaitAndTheCopyThatFailed)
{
    boot::InstallStatusCell cell;
    recovery_shell::HealthInstallReport report{cell};

    report.onInstall({recovery::InstallStage::Retrying,
                      recovery::InstallRefusal::Backup, std::nullopt});

    EXPECT_EQ(cell.get().stage, "retrying");
    EXPECT_EQ(cell.get().last, "backup");
}
