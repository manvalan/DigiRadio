// uses-cert: stamp-file GOLD AA10-D151-CF1F-3515
/// @file
/// Host tests of the one letter summary of the radio.

#include <set>
#include <thread>

#include <gtest/gtest.h>

#include "service_rig.hpp"

namespace {

using radio::RadioBrief;
using radio_test::ServiceRig;
using radio_test::StoreSetup;

/// The commands of these tests.
const radio::RadioCommand kBootFm = radio::command::Boot{radio::Band::Fm};
const radio::RadioCommand kBootDab = radio::command::Boot{radio::Band::Dab};
const radio::RadioCommand kRefresh = radio::command::Refresh{};

/// Runs a command whose outcome the test reads from the summary only.
// uses-cert: stamp GOLD 54BF-4268-EF6F-25E2
void run(ServiceRig& rig, const radio::RadioCommand& command)
{
    static_cast<void>(rig.service.handle(command));
}

/// The letters another thread reads while the command talks to the chip.
// uses-cert: stamp GOLD E139-1C2C-BB2B-B407
std::set<RadioBrief> seenDuring(ServiceRig& rig,
                                const radio::RadioCommand& command)
{
    std::set<RadioBrief> seen;
    rig.chip.duringTransfer([&] {
        std::thread reader([&] { seen.insert(rig.service.brief()); });
        reader.join();
    });
    run(rig, command);
    rig.chip.duringTransfer({});
    return seen;
}

// uses-cert: stamp GOLD 937D-7267-07B4-5ECA
TEST(RadioBrief, LettersAreThoseOfTheProtocol)
{
    EXPECT_EQ(static_cast<char>(RadioBrief::Off), 'o');
    EXPECT_EQ(static_cast<char>(RadioBrief::Idle), 'i');
    EXPECT_EQ(static_cast<char>(RadioBrief::Booting), 'b');
    EXPECT_EQ(static_cast<char>(RadioBrief::Fm), 'f');
    EXPECT_EQ(static_cast<char>(RadioBrief::Dab), 'd');
    EXPECT_EQ(static_cast<char>(RadioBrief::Error), 'e');
}

// uses-cert: stamp GOLD 043D-84B5-3728-3472
TEST(RadioBrief, IsIdleWithTheAnalogSideOnAndNothingBooted)
{
    ServiceRig rig;
    const radio::IRadioBriefState& state = rig.service;
    EXPECT_EQ(state.brief(), RadioBrief::Idle);
    run(rig, kRefresh);
    EXPECT_EQ(state.brief(), RadioBrief::Idle);
}

// uses-cert: stamp GOLD C9BF-9BED-55F7-802C
TEST(RadioBrief, IsOffWithoutTheAnalogSideAndNotAnError)
{
    ServiceRig rig;
    run(rig, kBootFm);
    rig.seams.analog.on = false;
    run(rig, kBootFm);
    EXPECT_EQ(rig.service.brief(), RadioBrief::Off);
}

// uses-cert: stamp GOLD FB13-D677-850F-925D
TEST(RadioBrief, NamesTheBandThatRuns)
{
    ServiceRig rig;
    run(rig, kBootFm);
    EXPECT_EQ(rig.service.brief(), RadioBrief::Fm);
    run(rig, kBootDab);
    EXPECT_EQ(rig.service.brief(), RadioBrief::Dab);
}

// uses-cert: stamp GOLD 5FC8-B894-E45A-35C7
TEST(RadioBrief, ShowsAFailedCommandUntilOneWorks)
{
    ServiceRig rig{StoreSetup::BadDab};
    run(rig, kBootDab);
    EXPECT_EQ(rig.service.brief(), RadioBrief::Error);
    run(rig, kRefresh);
    EXPECT_EQ(rig.service.brief(), RadioBrief::Error);
    run(rig, kBootFm);
    EXPECT_EQ(rig.service.brief(), RadioBrief::Fm);
}

// uses-cert: stamp GOLD 41E4-D561-609B-4EAC
TEST(RadioBrief, IsBootingWhileTheChipBoots)
{
    ServiceRig rig;
    EXPECT_EQ(seenDuring(rig, kBootFm),
              std::set<RadioBrief>{RadioBrief::Booting});
    EXPECT_EQ(rig.service.brief(), RadioBrief::Fm);
    EXPECT_EQ(seenDuring(rig, kBootDab),
              std::set<RadioBrief>{RadioBrief::Booting});
    EXPECT_EQ(rig.service.brief(), RadioBrief::Dab);
}

// uses-cert: stamp GOLD 0BB6-3D5F-C3C1-4EDF
TEST(RadioBrief, IsReadByAnotherTaskWhileCommandsRun)
{
    ServiceRig rig;
    std::size_t off = 0;
    std::thread reader([&] {
        for (std::size_t i = 0; i < radio_test::kConcurrentReads; ++i) {
            off += rig.service.brief() == RadioBrief::Off ? 1 : 0;
        }
    });
    run(rig, kBootFm);
    run(rig, kBootDab);
    reader.join();
    EXPECT_EQ(off, 0);
}

}  // namespace
