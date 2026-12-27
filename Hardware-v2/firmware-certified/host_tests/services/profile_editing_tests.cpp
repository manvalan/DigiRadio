// uses-cert: stamp-file GOLD 571D-CC70-57C4-A088
/// @file
/// Tests of the changes to the profile of the source in use.
#include <gtest/gtest.h>

#include <expected>
#include <thread>
#include <variant>

#include "fake_key_value_store.hpp"
#include "fake_millis_clock.hpp"
#include "fake_profile_sink.hpp"
#include "profile_values.hpp"
#include "source_selector_fakes.hpp"
#include "svc/profile_applier.hpp"
#include "svc/profile_editing.hpp"
#include "svc/source_selector.hpp"

namespace {

using namespace svc_test;
using svc::ProfiledSource;
using svc::ProfileEditError;
using svc::ProfilePatch;
using svc::SinkError;

const auto kPlain = core::SoundProfile::factory();

/// A patch that only changes the level.
// uses-cert: stamp GOLD F4D5-B42D-0AEE-6E5F
ProfilePatch levelPatch()
{
    ProfilePatch patch;
    patch.level = core::TrimGain::make(kPatchLevel).value();
    return patch;
}

/// The plain profile at the level of the patch.
// uses-cert: stamp GOLD 9982-6416-2201-B42B
core::SoundProfile quieter()
{
    return kPlain.withLevel(*levelPatch().level);
}

// uses-cert: stamp GOLD BB9C-F472-9EFD-E7FB
TEST(ProfilePatching, AnEmptyPatchChangesNothing)
{
    EXPECT_EQ(svc::patched(shapedProfile(), ProfilePatch{}),
              shapedProfile());
}

// uses-cert: stamp GOLD 9C18-BD83-CF5D-8FFB
TEST(ProfilePatching, EachPresentFieldIsTaken)
{
    ProfilePatch patch = levelPatch();
    patch.stages[kChangedStage] = testBand();
    patch.loudness = core::LoudnessMode::On;
    patch.bass = core::BassEnhancer{core::BassEnhancerMode::Off,
                                    kPlain.bass().intensity};

    const auto next = svc::patched(kPlain, patch);

    ASSERT_TRUE(next.has_value());
    EXPECT_EQ(next->stage(changedStage()), core::EqStage{testBand()});
    EXPECT_EQ(next->level(), *patch.level);
    EXPECT_EQ(next->loudness(), core::LoudnessMode::On);
    EXPECT_EQ(next->bass(), *patch.bass);
}

// uses-cert: stamp GOLD 5B6D-95F6-BDBD-B894
TEST(ProfilePatching, ABandOnTheFirstStageIsRefused)
{
    ProfilePatch patch;
    patch.stages.front() = testBand();

    EXPECT_EQ(svc::patched(kPlain, patch),
              std::unexpected(core::ProfileError::LockedStage));
}

/// Editing over a real selector and book, with a fake sink.
// uses-cert: stamp GOLD 9891-AE58-6037-8162
class ProfileEditingFixture : public ::testing::Test,
                              protected FakeBoard {
protected:
    station_test::FakeKeyValueStore store_;
    svc::ProfileBook book_{store_};
    FakeProfileSink sink_;
    FakeMillisClock clock_;
    svc::SourceSelector selector_{ports(), AudioSource::Fm};
    svc::ProfileEditing editing_{book_, sink_, selector_, clock_};

    // uses-cert: stamp GOLD 5B35-EC4C-1F48-E41D
    void SetUp() override { ASSERT_TRUE(book_.load().has_value()); }
};

// uses-cert: stamp GOLD B519-A301-507A-53FC
TEST_F(ProfileEditingFixture, AChangeSoundsAndIsRecorded)
{
    ASSERT_TRUE(selector_.select(AudioSource::Dab).has_value());

    EXPECT_TRUE(editing_.change(levelPatch()).has_value());

    EXPECT_EQ(sink_.calls, (std::vector<SinkCall>{
                               {ProfiledSource::Dab, quieter()}}));
    EXPECT_EQ(book_.profileOf(ProfiledSource::Dab), quieter());
    EXPECT_EQ(book_.profileOf(ProfiledSource::Fm), kPlain);
    EXPECT_EQ(editing_.read().source, ProfiledSource::Dab);
    EXPECT_EQ(editing_.read().profile, quieter());
}

// uses-cert: stamp GOLD 16A9-76ED-C8CE-408D
TEST_F(ProfileEditingFixture, TheWriteIsCountedFromTheChange)
{
    clock_.set(at(kMidway));
    ASSERT_TRUE(editing_.change(levelPatch()).has_value());

    book_.tick(at(kWriteDue));
    EXPECT_EQ(store_.state().writes, 0U);
    book_.tick(at(kMidway + kWriteDue));
    EXPECT_EQ(store_.state().writes, 1U);
}

// uses-cert: stamp GOLD 8BF0-5063-C5B0-C27A
TEST_F(ProfileEditingFixture, AnEmptyPatchCallsNothing)
{
    EXPECT_TRUE(editing_.change(ProfilePatch{}).has_value());
    EXPECT_TRUE(sink_.calls.empty());
}

// uses-cert: stamp GOLD 1E31-9040-BB69-EFD3
TEST_F(ProfileEditingFixture, ALockedStageCallsNothing)
{
    ProfilePatch patch;
    patch.stages.front() = testBand();

    EXPECT_EQ(editing_.change(patch),
              std::unexpected(ProfileEditError::LockedStage));
    EXPECT_TRUE(sink_.calls.empty());
}

// uses-cert: stamp GOLD 8F74-E979-EF84-D4B6
TEST_F(ProfileEditingFixture, AFailedSinkRestoresAndRecordsNothing)
{
    const std::pair<SinkError, ProfileEditError> cases[]{
        {SinkError::AnalogOff, ProfileEditError::AnalogOff},
        {SinkError::NotReady, ProfileEditError::NotReady},
        {SinkError::Timeout, ProfileEditError::Timeout},
        {SinkError::Failed, ProfileEditError::Failed},
        {SinkError::Rejected, ProfileEditError::Rejected},
        {SinkError::HeldStopping, ProfileEditError::Held},
        {SinkError::HeldOta, ProfileEditError::Held},
        {SinkError::HeldStandby, ProfileEditError::Held}};

    for (const auto& [sink, edit] : cases) {
        sink_.calls.clear();
        sink_.failOnce = sink;

        EXPECT_EQ(editing_.change(levelPatch()), std::unexpected(edit));
        EXPECT_EQ(sink_.calls,
                  (std::vector<SinkCall>{{ProfiledSource::Fm, quieter()},
                                         {ProfiledSource::Fm, kPlain}}));
        EXPECT_EQ(book_.profileOf(ProfiledSource::Fm), kPlain);
    }
}

// uses-cert: stamp GOLD 75D9-F8B5-2B3E-5079
TEST_F(ProfileEditingFixture, ABookThatCannotWriteCallsNothing)
{
    svc::ProfileBook unloaded{store_};
    svc::ProfileEditing editing{unloaded, sink_, selector_, clock_};

    EXPECT_EQ(editing.change(levelPatch()),
              std::unexpected(ProfileEditError::ReadOnly));
    EXPECT_TRUE(sink_.calls.empty());
}

// uses-cert: stamp GOLD 8CCD-0284-C62E-790D
TEST_F(ProfileEditingFixture, TheBeepHasNoProfileAndShowsTheLastRadio)
{
    ASSERT_TRUE(selector_.select(AudioSource::Dab).has_value());
    ASSERT_TRUE(selector_.select(AudioSource::Beep).has_value());

    EXPECT_EQ(editing_.change(levelPatch()),
              std::unexpected(ProfileEditError::NoProfile));
    EXPECT_TRUE(sink_.calls.empty());
    EXPECT_EQ(editing_.read().source, ProfiledSource::Dab);
}

/// A selector, a book and an editor wired as in the radio, over fakes.
// uses-cert: stamp GOLD 3AB0-2C63-593D-5CBB
struct Radio : FakeBoard {
    station_test::FakeKeyValueStore store;
    svc::ProfileBook book{store};
    FakeProfileSink sink;
    FakeMillisClock clock;
    svc::ProfileApplier applier{book, sink};
    svc::SourceSelector selector{shapingPorts(), AudioSource::Fm};
    svc::ProfileEditing editing{book, sink, selector, clock};

    /// The fake ports, with the real applier as the profile port.
    // uses-cert: stamp GOLD 17FA-5DF2-3BE9-5BBB
    svc::SourcePorts shapingPorts()
    {
        const svc::SourcePorts fakes = ports();
        return {fakes.route,  fakes.mute,   fakes.analog, fakes.switching,
                fakes.volume, fakes.chosen, applier};
    }
};

/// Asks for DAB and ESP32 in turn, many times.
// uses-cert: stamp GOLD ACF6-5467-BD30-DD14
void changeSources(svc::ISourceSelect& selection)
{
    for (int i = 0; i < kConcurrentRounds; ++i) {
        const auto next = i % 2 == 0 ? AudioSource::Dab : AudioSource::Esp32;
        EXPECT_TRUE(selection.select(next).has_value());
    }
}

/// Changes and reads the profile in use, many times.
// uses-cert: stamp GOLD CA8F-B1ED-E7C3-E193
void editProfiles(svc::IProfileEditor& editor)
{
    for (int i = 0; i < kConcurrentRounds; ++i) {
        const auto patch = i % 2 == 0 ? levelPatch() : ProfilePatch{};
        EXPECT_TRUE(editor.change(patch).has_value());
        static_cast<void>(editor.read());
    }
}

/// Every profile written is the one of the source routed at that moment,
/// while one task changes the source and another the profile.
// uses-cert: stamp GOLD 3A60-DD5A-6E91-7030
TEST(ProfileEditingTasks, AProfileNeverLandsOnAnotherSource)
{
    Radio radio;
    ASSERT_TRUE(radio.book.load().has_value());
    ASSERT_TRUE(radio.selector.sync().has_value());
    radio.sink.during = [&radio] {
        EXPECT_EQ(svc::profiledSource(radio.route_.routed.back()),
                  radio.sink.calls.back().source);
    };

    std::thread changes(changeSources, std::ref(radio.selector));
    std::thread edits(editProfiles, std::ref(radio.editing));
    changes.join();
    edits.join();
}

}  // namespace
