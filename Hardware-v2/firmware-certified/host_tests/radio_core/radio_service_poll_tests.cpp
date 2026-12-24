// uses-cert: stamp-file GOLD CF11-17E8-93F6-6A44
/// @file
/// Host tests of the loan of the chip to a periodic job.

#include <functional>

#include <gtest/gtest.h>

#include "radio/chip_work.hpp"
#include "service_rig.hpp"

namespace {

using radio_test::ServiceRig;

/// A job that counts its runs and answers as told.
// uses-cert: stamp GOLD 9D1B-0735-3BB3-417E
class CountingWork final : public radio::IChipWork {
public:
    // uses-cert: stamp GOLD 21BC-F884-972D-A90D
    radio::RadioStatus run(radio::RadioHardware&) override
    {
        ++runs;
        if (during) {
            during();
        }
        return answer;
    }

    int runs{0};
    radio::RadioStatus answer{};
    std::function<void()> during;
};

/// A rig with the DAB application booted.
// uses-cert: stamp GOLD 1CE5-F675-5D89-A36D
struct BootedRig {
    // uses-cert: stamp GOLD 23E5-BD65-3C11-5D31
    BootedRig()
    {
        EXPECT_TRUE(rig.service
                        .handle(radio::command::Boot{radio::Band::Dab})
                        .outcome);
    }

    ServiceRig rig;
    CountingWork work;
};

// uses-cert: stamp GOLD 0C08-3553-B1D7-EFB9
bool isAnalogOff(const radio::RadioStatus& status)
{
    return !status && status.error() == radio::RadioError::AnalogOff;
}

// uses-cert: stamp GOLD 19B9-20C1-3091-4A7F
TEST(RadioServicePoll, RunsTheJobAndKeepsTheLastError)
{
    BootedRig booted;
    booted.work.answer = std::unexpected(radio::RadioError::BadReply);
    EXPECT_FALSE(booted.rig.service.poll(booted.work));
    EXPECT_EQ(booted.work.runs, 1);
    EXPECT_FALSE(booted.rig.service.health().lastError.has_value());
    EXPECT_EQ(booted.rig.service.health().chip.run,
              radio::ChipRun::Booted);
}

// uses-cert: stamp GOLD 09DB-C4FF-E596-CA3F
TEST(RadioServicePoll, WithTheAnalogSideOffNeitherJobNorBus)
{
    BootedRig booted;
    booted.rig.seams.analog.on = false;
    const auto transfers = booted.rig.chip.transfers();
    EXPECT_TRUE(isAnalogOff(booted.rig.service.poll(booted.work)));
    EXPECT_EQ(booted.work.runs, 0);
    EXPECT_EQ(booted.rig.chip.transfers(), transfers);
    EXPECT_EQ(booted.rig.service.health().chip.run,
              radio::ChipRun::NotBooted);
}

// uses-cert: stamp GOLD 7BF0-1558-38AE-4FDC
TEST(RadioServicePoll, ForgetsTheChipAfterANewPowerOn)
{
    BootedRig booted;
    booted.rig.seams.analog.cycles =
        booted.rig.seams.analog.cycles.next();
    EXPECT_TRUE(isAnalogOff(booted.rig.service.poll(booted.work)));
    EXPECT_EQ(booted.work.runs, 0);
    EXPECT_TRUE(booted.rig.service.poll(booted.work));
    EXPECT_EQ(booted.work.runs, 1);
}

// uses-cert: stamp GOLD 963F-E3FF-D715-83F2
TEST(RadioServicePoll, ADropDuringTheJobIsAnalogOff)
{
    BootedRig booted;
    booted.work.during = [&] { booted.rig.seams.analog.on = false; };
    EXPECT_TRUE(isAnalogOff(booted.rig.service.poll(booted.work)));
}

// uses-cert: stamp GOLD 40A7-F651-0DDB-DDE8
TEST(RadioServicePoll, AMuteChipIsForgotten)
{
    BootedRig booted;
    booted.work.answer = std::unexpected(radio::RadioError::ChipMute);
    EXPECT_FALSE(booted.rig.service.poll(booted.work));
    EXPECT_EQ(booted.rig.service.health().chip.run,
              radio::ChipRun::NotBooted);
}

}  // namespace
