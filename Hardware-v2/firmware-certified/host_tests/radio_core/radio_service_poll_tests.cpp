// uses-cert: stamp-file GOLD 1ECE-2CA2-D723-9524
/// @file
/// Host tests of the loan of the chip to a periodic job.

#include <functional>

#include <gtest/gtest.h>

#include "radio/chip_work.hpp"
#include "service_rig.hpp"

namespace {

using radio_test::ServiceRig;

/// A job that counts its runs and answers as told.
// uses-cert: stamp GOLD E590-FB24-EE99-E9F7
class CountingWork final : public radio::IChipWork {
public:
    // uses-cert: stamp GOLD 0070-104D-771D-8D0A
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
// uses-cert: stamp GOLD 2D0C-860D-AC6E-DD21
struct BootedRig {
    // uses-cert: stamp GOLD 22D8-05F8-C5E3-E601
    BootedRig()
    {
        EXPECT_TRUE(rig.service
                        .handle(radio::command::Boot{radio::Band::Dab})
                        .outcome);
    }

    ServiceRig rig;
    CountingWork work;
};

// uses-cert: stamp GOLD 46A6-818E-C8B4-627D
bool isAnalogOff(const radio::RadioStatus& status)
{
    return !status && status.error() == radio::RadioError::AnalogOff;
}

// uses-cert: stamp GOLD 5689-91CC-6667-CBB9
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

// uses-cert: stamp GOLD BCE6-24D3-6D32-356D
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

// uses-cert: stamp GOLD 4670-CBC4-9B5F-5D8B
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

// uses-cert: stamp GOLD 4190-DC46-4AB0-CD25
TEST(RadioServicePoll, ADropDuringTheJobIsAnalogOff)
{
    BootedRig booted;
    booted.work.during = [&] { booted.rig.seams.analog.on = false; };
    EXPECT_TRUE(isAnalogOff(booted.rig.service.poll(booted.work)));
}

// uses-cert: stamp GOLD 1BB0-D5F2-7BD1-16D8
TEST(RadioServicePoll, AMuteChipIsForgotten)
{
    BootedRig booted;
    booted.work.answer = std::unexpected(radio::RadioError::ChipMute);
    EXPECT_FALSE(booted.rig.service.poll(booted.work));
    EXPECT_EQ(booted.rig.service.health().chip.run,
              radio::ChipRun::NotBooted);
}

}  // namespace
