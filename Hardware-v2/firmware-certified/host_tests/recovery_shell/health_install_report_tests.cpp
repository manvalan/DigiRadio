// uses-cert: stamp-file GOLD A6B3-A96C-5418-FF5A
/// @file
/// The installation as the health card names it.

#include <gtest/gtest.h>

#include "recovery_shell/health_install_report.hpp"
#include "recovery_shell/install_report_constants.hpp"

// uses-cert: stamp GOLD 8837-6C06-8425-75B0
TEST(HealthInstallReport, NamesTheStageTheRefusalAndTheSlot)
{
    boot::InstallStatusCell cell;
    recovery_shell::HealthInstallReport report{cell};

    report.onInstall({recovery::InstallStage::Failed,
                      recovery::InstallRefusal::Flash,
                      boot::SlotContent::Empty});

    const boot::InstallStatus status = cell.get();
    EXPECT_EQ(status.stage, boot::InstallStage::Failed);
    EXPECT_EQ(status.last, "flash");
    EXPECT_EQ(status.slot, boot::CardSlot::Empty);
}

// uses-cert: stamp GOLD 371F-A7BA-125A-F0B3
TEST(HealthInstallReport, LeavesOutWhatIsNotKnown)
{
    boot::InstallStatusCell cell;
    recovery_shell::HealthInstallReport report{cell};

    report.onInstall({recovery::InstallStage::Done, std::nullopt,
                      std::nullopt});

    const boot::InstallStatus status = cell.get();
    EXPECT_EQ(status.stage, boot::InstallStage::Done);
    EXPECT_FALSE(status.last.has_value());
    EXPECT_EQ(status.slot, boot::CardSlot::Unknown);
}

// uses-cert: stamp GOLD A049-E28E-A18F-CF3F
TEST(HealthInstallReport, NamesTheWaitAndTheCopyThatFailed)
{
    boot::InstallStatusCell cell;
    recovery_shell::HealthInstallReport report{cell};

    report.onInstall({recovery::InstallStage::Retrying,
                      recovery::InstallRefusal::Backup, std::nullopt});

    EXPECT_EQ(cell.get().stage, boot::InstallStage::Retrying);
    EXPECT_EQ(cell.get().last, "backup");
}

// uses-cert: stamp GOLD 1758-0A97-4B1D-539E
TEST(HealthInstallReport, TellsEveryContentOfTheSlot)
{
    boot::InstallStatusCell cell;
    recovery_shell::HealthInstallReport report{cell};
    const std::pair<boot::SlotContent, boot::CardSlot> wanted[] = {
        {boot::SlotContent::Empty, boot::CardSlot::Empty},
        {boot::SlotContent::Production, boot::CardSlot::Production},
        {boot::SlotContent::Safe, boot::CardSlot::Safe}};

    for (const auto& [content, slot] : wanted) {
        report.onInstall(
            {recovery::InstallStage::Idle, std::nullopt, content});

        EXPECT_EQ(cell.get().slot, slot);
    }
}

// uses-cert: stamp GOLD 2ED4-D003-EAA2-1C29
TEST(HealthInstallReport, NamesAnInstallationThatTookTooLong)
{
    boot::InstallStatusCell cell;
    recovery_shell::HealthInstallReport report{cell};

    report.onInstall({recovery::InstallStage::Retrying,
                      recovery::InstallRefusal::Deadline, std::nullopt});

    EXPECT_EQ(cell.get().last, "deadline");
}
