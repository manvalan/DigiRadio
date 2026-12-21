// uses-cert: stamp-file GOLD F6E6-45C5-A0C9-7411
/// @file
/// Tests of the source selection on fake ports.
#include <gtest/gtest.h>

#include <expected>
#include <vector>

#include "source_selector_fakes.hpp"
#include "svc/source_constants.hpp"
#include "svc/source_selector.hpp"

namespace {

using svc::AudioSource;
using svc::SourceError;
using svc_test::Answer;
using svc_test::Call;
using svc_test::CallLog;

/// The calls of a change that goes through.
const CallLog kWholeSwitch{Call::Mute, Call::Wait, Call::Route,
                           Call::Unmute};

/// Fixture: a selector on FM over fake ports.
// uses-cert: stamp GOLD 94E3-7872-AB32-9D7B
class SourceSelectorFixture : public ::testing::Test {
protected:
    CallLog log_;
    svc_test::FakeRoute route_{log_};
    svc_test::FakeMute mute_{log_};
    svc_test::FakeAnalog analog_;
    svc_test::FakeWait wait_{log_};
    svc::SourceSelector selector_{{route_, mute_, analog_, wait_},
                                  AudioSource::Fm};
};

// uses-cert: stamp GOLD BBD2-27D7-4F79-9BDB
TEST_F(SourceSelectorFixture, StartsOnTheInitialSourceWithoutCalls)
{
    EXPECT_EQ(selector_.current(), AudioSource::Fm);
    EXPECT_TRUE(log_.empty());
}

// uses-cert: stamp GOLD 0C4F-8288-D542-372E
TEST_F(SourceSelectorFixture, RefusesWithoutCallsWhileAnalogIsOff)
{
    analog_.on = false;

    EXPECT_EQ(selector_.select(AudioSource::Dab),
              std::unexpected(SourceError::AnalogOff));
    EXPECT_EQ(selector_.current(), AudioSource::Fm);
    EXPECT_TRUE(log_.empty());
}

// uses-cert: stamp GOLD DF48-1AF5-BE49-0E45
TEST_F(SourceSelectorFixture, SwitchesMutedWithOneWaitBeforeTheRoute)
{
    EXPECT_TRUE(selector_.select(AudioSource::Dab).has_value());
    EXPECT_EQ(log_, kWholeSwitch);
    EXPECT_EQ(route_.routed, std::vector<AudioSource>{AudioSource::Dab});
    EXPECT_EQ(wait_.waitedMs,
              std::vector<std::uint32_t>{svc::kSourceMuteSettleMs});
    EXPECT_EQ(selector_.current(), AudioSource::Dab);
}

// uses-cert: stamp GOLD 3997-BA84-93AC-FC53
TEST_F(SourceSelectorFixture, SameSourceSucceedsWithoutCalls)
{
    EXPECT_TRUE(selector_.select(AudioSource::Fm).has_value());
    EXPECT_TRUE(log_.empty());
}

/// A failed mute may have half silenced the output: it is reopened at once
/// and the route is not touched.
// uses-cert: stamp GOLD 2332-07D3-C964-D78A
TEST_F(SourceSelectorFixture, FailedMuteReopensAtOnceWithoutRouting)
{
    mute_.muteAnswer = std::unexpected(SourceError::MuteFailed);

    EXPECT_EQ(selector_.select(AudioSource::Dab),
              std::unexpected(SourceError::MuteFailed));
    EXPECT_EQ(log_, (CallLog{Call::Mute, Call::Unmute}));
    EXPECT_EQ(selector_.current(), AudioSource::Fm);
    log_.clear();
    EXPECT_TRUE(selector_.select(AudioSource::Fm).has_value());
    EXPECT_TRUE(log_.empty());
}

// uses-cert: stamp GOLD DDB5-92DF-5226-A389
TEST_F(SourceSelectorFixture, FailedRouteUnmutesAndKeepsTheSource)
{
    route_.answer = std::unexpected(SourceError::RouteFailed);

    EXPECT_EQ(selector_.select(AudioSource::Dab),
              std::unexpected(SourceError::RouteFailed));
    EXPECT_EQ(log_, kWholeSwitch);
    EXPECT_EQ(selector_.current(), AudioSource::Fm);
}

// uses-cert: stamp GOLD F78B-F584-617D-DE9C
TEST_F(SourceSelectorFixture, FailedUnmuteStillRecordsTheNewSource)
{
    mute_.unmuteAnswer = std::unexpected(SourceError::UnmuteFailed);

    EXPECT_EQ(selector_.select(AudioSource::Dab),
              std::unexpected(SourceError::UnmuteFailed));
    EXPECT_EQ(selector_.current(), AudioSource::Dab);
}

/// After a failed unmute, selecting the same source again retries the
/// unmute, so the radio does not stay silent (Verifica PR 59, B1).
// uses-cert: stamp GOLD 192B-F725-A1B4-F369
TEST_F(SourceSelectorFixture, SameSourceRetriesAFailedUnmute)
{
    mute_.unmuteAnswer = std::unexpected(SourceError::UnmuteFailed);
    EXPECT_FALSE(selector_.select(AudioSource::Dab).has_value());
    mute_.unmuteAnswer = Answer{};
    log_.clear();

    EXPECT_TRUE(selector_.select(AudioSource::Dab).has_value());
    EXPECT_EQ(log_, (CallLog{Call::Unmute}));
    log_.clear();
    EXPECT_TRUE(selector_.select(AudioSource::Dab).has_value());
    EXPECT_TRUE(log_.empty());
}

/// When mute and unmute both fail, the next selection of the same source
/// tries to unmute again.
// uses-cert: stamp GOLD E1EE-D405-6ECE-6139
TEST_F(SourceSelectorFixture, SameSourceUnmutesWhenTheReopeningFailed)
{
    mute_.muteAnswer = std::unexpected(SourceError::MuteFailed);
    mute_.unmuteAnswer = std::unexpected(SourceError::UnmuteFailed);
    EXPECT_EQ(selector_.select(AudioSource::Dab),
              std::unexpected(SourceError::MuteFailed));
    mute_.unmuteAnswer = Answer{};
    log_.clear();

    EXPECT_TRUE(selector_.select(AudioSource::Fm).has_value());
    EXPECT_EQ(log_, (CallLog{Call::Unmute}));
}

}  // namespace
