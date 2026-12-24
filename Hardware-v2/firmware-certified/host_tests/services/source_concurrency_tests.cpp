// uses-cert: stamp-file GOLD B5D4-C75B-EED9-D9CF
/// @file
/// The selector used by several tasks at once; run also with the thread
/// sanitizer.
#include <gtest/gtest.h>

#include <algorithm>
#include <span>
#include <thread>

#include "source_selector_fakes.hpp"
#include "source_test_constants.hpp"
#include "svc/source_selector.hpp"

namespace {

using svc::AudioSource;
using svc_test::Call;
using svc_test::CallLog;

/// The calls of a change that goes through.
const CallLog kWholeSwitch{Call::Mute, Call::Wait, Call::Route,
                           Call::Profile, Call::Unmute};

/// Asks for two sources in turn, many times.
// uses-cert: stamp GOLD 8DDE-171C-0980-3013
void alternate(svc::ISourceSelect& selector, AudioSource first,
               AudioSource second)
{
    for (int i = 0; i < svc_test::kConcurrentSelects; ++i) {
        const AudioSource source = i % 2 == 0 ? first : second;
        EXPECT_TRUE(selector.select(source).has_value());
    }
}

/// Goes in and out of standby and syncs, many times.
// uses-cert: stamp GOLD 5210-F13C-2C36-A1FF
void sleepAndWake(svc::SourceSelector& selector)
{
    for (int i = 0; i < svc_test::kConcurrentSelects; ++i) {
        EXPECT_TRUE(selector.enter().has_value());
        EXPECT_TRUE(selector.sync().has_value());
        EXPECT_TRUE(selector.leave().has_value());
        EXPECT_TRUE(selector.reapply().has_value());
    }
}

/// Reads what any task may read while another changes it.
// uses-cert: stamp GOLD 9758-8197-443B-2D5C
void read(const svc::ISourceSelect& selector)
{
    for (int i = 0; i < svc_test::kConcurrentSelects; ++i) {
        EXPECT_NE(selector.current(), AudioSource::Bluetooth);
        const AudioSource radio = selector.lastRadio();
        EXPECT_TRUE(radio == AudioSource::Fm || radio == AudioSource::Dab);
    }
}

/// True when the log is only whole changes, one after the other.
// uses-cert: stamp GOLD 14EE-6A4E-A918-9AA5
bool isWholeSwitches(std::span<const Call> log)
{
    const std::size_t length = kWholeSwitch.size();
    if (log.size() % length != 0) {
        return false;
    }
    for (std::size_t at = 0; at < log.size(); at += length) {
        if (!std::ranges::equal(log.subspan(at, length), kWholeSwitch)) {
            return false;
        }
    }
    return true;
}

/// Two tasks changing the source never interleave their calls.
// uses-cert: stamp GOLD 7643-FCE2-6AB1-C47F
TEST(SourceSelectorTasks, ChangesFromTwoTasksNeverInterleave)
{
    svc_test::FakeBoard board;
    svc::SourceSelector selector{board.ports(), AudioSource::Fm};
    ASSERT_TRUE(selector.sync().has_value());
    board.log_.clear();

    std::thread radio(alternate, std::ref(selector), AudioSource::Fm,
                      AudioSource::Dab);
    std::thread other(alternate, std::ref(selector), AudioSource::Esp32,
                      AudioSource::Beep);
    std::thread reader(read, std::cref(selector));
    radio.join();
    other.join();
    reader.join();

    EXPECT_TRUE(isWholeSwitches(board.log_));
}

/// Standby, sync, reapply and changes may come from different tasks.
// uses-cert: stamp GOLD E177-C3CF-3628-EA7F
TEST(SourceSelectorTasks, StandbyAndChangesMayRunTogether)
{
    svc_test::FakeBoard board;
    svc::SourceSelector selector{board.ports(), AudioSource::Fm};

    std::thread changes(alternate, std::ref(selector), AudioSource::Dab,
                        AudioSource::Esp32);
    std::thread sleeper(sleepAndWake, std::ref(selector));
    changes.join();
    sleeper.join();

    EXPECT_TRUE(selector.leave().has_value());
    EXPECT_EQ(board.log_.back(), Call::Unmute);
}

}  // namespace
