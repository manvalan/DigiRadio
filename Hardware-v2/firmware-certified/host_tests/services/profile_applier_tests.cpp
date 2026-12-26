// uses-cert: stamp-file GOLD 600F-2B66-9ED7-6FAC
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
// uses-cert: stamp GOLD 44BC-8643-A009-770F
class ProfileApplierFixture : public ::testing::Test {
protected:
    station_test::FakeKeyValueStore store_;
    svc::ProfileBook book_{store_};
    FakeProfileSink sink_;
    svc::ProfileApplier applier_{book_, sink_};

    // uses-cert: stamp GOLD EF9F-BDB8-D5F4-CF4D
    void SetUp() override
    {
        ASSERT_TRUE(book_.load().has_value());
        ASSERT_TRUE(book_.put(ProfiledSource::Dab, shapedProfile(),
                              at(kStart)));
    }
};

// uses-cert: stamp GOLD A912-60B6-B65F-333A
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

// uses-cert: stamp GOLD 9CB4-F9A2-3141-58B5
TEST_F(ProfileApplierFixture, TheBeepWritesNothing)
{
    EXPECT_TRUE(applier_.apply(AudioSource::Beep).has_value());

    EXPECT_TRUE(sink_.calls.empty());
    EXPECT_EQ(applier_.lastApply(), ProfileApply::None);
}

// uses-cert: stamp GOLD 7CC6-8FF3-C692-A813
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

// uses-cert: stamp GOLD FC30-48DF-9F35-9DA5
TEST_F(ProfileApplierFixture, TheSelectorShapesBetweenRouteAndUnmute)
{
    FakeBoard board;
    sink_.during = [&board] { board.log_.push_back(Call::Profile); };
    svc::SourcePorts ports = board.ports();
    svc::SourceSelector selector{
        {ports.route, ports.mute, ports.analog, ports.switching, ports.volume,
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
