// uses-cert: stamp-file GOLD 158C-5A58-0C6B-A1CF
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
// uses-cert: stamp GOLD 8E9D-6AB2-9055-87F4
void run(ServiceRig& rig, const radio::RadioCommand& command)
{
    static_cast<void>(rig.service.handle(command));
}

/// The letters another thread reads while the command talks to the chip.
// uses-cert: stamp GOLD 0B24-F398-A35B-3743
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

// uses-cert: stamp GOLD F466-7D09-17B0-1B9C
TEST(RadioBrief, LettersAreThoseOfTheProtocol)
{
    EXPECT_EQ(static_cast<char>(RadioBrief::Off), 'o');
    EXPECT_EQ(static_cast<char>(RadioBrief::Idle), 'i');
    EXPECT_EQ(static_cast<char>(RadioBrief::Booting), 'b');
    EXPECT_EQ(static_cast<char>(RadioBrief::Fm), 'f');
    EXPECT_EQ(static_cast<char>(RadioBrief::Dab), 'd');
    EXPECT_EQ(static_cast<char>(RadioBrief::Error), 'e');
}

// uses-cert: stamp GOLD A735-54E0-A7D2-4107
TEST(RadioBrief, IsIdleWithTheAnalogSideOnAndNothingBooted)
{
    ServiceRig rig;
    const radio::IRadioBriefState& state = rig.service;
    EXPECT_EQ(state.brief(), RadioBrief::Idle);
    run(rig, kRefresh);
    EXPECT_EQ(state.brief(), RadioBrief::Idle);
}

// uses-cert: stamp GOLD F631-0CF9-1ACF-63EA
TEST(RadioBrief, IsOffWithoutTheAnalogSideAndNotAnError)
{
    ServiceRig rig;
    run(rig, kBootFm);
    rig.seams.analog.on = false;
    run(rig, kBootFm);
    EXPECT_EQ(rig.service.brief(), RadioBrief::Off);
}

// uses-cert: stamp GOLD 77E8-91DE-2348-5FD4
TEST(RadioBrief, NamesTheBandThatRuns)
{
    ServiceRig rig;
    run(rig, kBootFm);
    EXPECT_EQ(rig.service.brief(), RadioBrief::Fm);
    run(rig, kBootDab);
    EXPECT_EQ(rig.service.brief(), RadioBrief::Dab);
}

// uses-cert: stamp GOLD BD7B-1EF9-6A79-96DB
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

// uses-cert: stamp GOLD B1B7-FD95-B96B-9337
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

// uses-cert: stamp GOLD 3480-48A2-F8F3-F1FB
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
