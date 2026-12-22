// uses-cert: stamp-file GOLD 2BC8-0D61-CF32-2D44
/// @file
/// Tests of the profile applied at a change of source.
#include <gtest/gtest.h>

#include <expected>

#include "fake_key_value_store.hpp"
#include "fake_profile_sink.hpp"
#include "profile_values.hpp"
#include "source_selector_fakes.hpp"
#include "svc/profile_applier.hpp"
#include "svc/source_selector.hpp"

namespace {

using namespace svc_test;
using svc::ProfileApply;
using svc::ProfiledSource;
using svc::SinkError;

/// An applier over a loaded book and a fake sink.
// uses-cert: stamp GOLD 54FD-28E3-2289-F0AD
class ProfileApplierFixture : public ::testing::Test {
protected:
    station_test::FakeKeyValueStore store_;
    svc::ProfileBook book_{store_};
    FakeProfileSink sink_;
    svc::ProfileApplier applier_{book_, sink_};

    // uses-cert: stamp GOLD 8559-FB63-4D39-C968
    void SetUp() override
    {
        ASSERT_TRUE(book_.load().has_value());
        ASSERT_TRUE(book_.put(ProfiledSource::Dab, shapedProfile(),
                              at(kStart)));
    }
};

// uses-cert: stamp GOLD C647-3305-E341-2F7C
TEST_F(ProfileApplierFixture, EachSourceGetsItsOwnProfile)
{
    const auto plain = core::SoundProfile::factory();
    EXPECT_EQ(applier_.lastApply(), ProfileApply::None);

    for (const auto source : {AudioSource::Fm, AudioSource::Dab,
                              AudioSource::Bluetooth, AudioSource::Esp32}) {
        EXPECT_TRUE(applier_.apply(source).has_value());
    }

    EXPECT_EQ(sink_.calls,
              (std::vector<SinkCall>{
                  {ProfiledSource::Fm, plain},
                  {ProfiledSource::Dab, shapedProfile()},
                  {ProfiledSource::Bluetooth, plain},
                  {ProfiledSource::Esp32, plain}}));
    EXPECT_EQ(applier_.lastApply(), ProfileApply::Applied);
}

// uses-cert: stamp GOLD E59E-B450-5F0C-3540
TEST_F(ProfileApplierFixture, TheBeepWritesNothing)
{
    EXPECT_TRUE(applier_.apply(AudioSource::Beep).has_value());

    EXPECT_TRUE(sink_.calls.empty());
    EXPECT_EQ(applier_.lastApply(), ProfileApply::None);
}

// uses-cert: stamp GOLD DBEA-A371-9063-6E2D
TEST_F(ProfileApplierFixture, EveryFailureOfTheSinkIsAFailedProfile)
{
    for (const auto error :
         {SinkError::AnalogOff, SinkError::NotReady, SinkError::Timeout,
          SinkError::Failed, SinkError::Rejected}) {
        sink_.failOnce = error;
        EXPECT_EQ(applier_.apply(AudioSource::Fm),
                  std::unexpected(SourceError::ProfileFailed));
        EXPECT_EQ(applier_.lastApply(), ProfileApply::Failed);
    }
}

// uses-cert: stamp GOLD 1169-DA7A-8897-2E82
TEST_F(ProfileApplierFixture, TheSelectorShapesBetweenRouteAndUnmute)
{
    FakeBoard board;
    sink_.during = [&board] { board.log_.push_back(Call::Profile); };
    svc::SourcePorts ports = board.ports();
    svc::SourceSelector selector{
        {ports.route, ports.mute, ports.analog, ports.wait, ports.volume,
         ports.chosen, applier_},
        AudioSource::Fm};
    ASSERT_TRUE(selector.sync().has_value());
    board.log_.clear();

    EXPECT_TRUE(selector.select(AudioSource::Dab).has_value());

    EXPECT_EQ(board.log_, (CallLog{Call::Mute, Call::Wait, Call::Route,
                                   Call::Profile, Call::Unmute}));
    EXPECT_EQ(sink_.calls.back(),
              (SinkCall{ProfiledSource::Dab, shapedProfile()}));
}

}  // namespace
