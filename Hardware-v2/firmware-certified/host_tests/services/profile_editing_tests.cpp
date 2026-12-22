// uses-cert: stamp-file GOLD A9A2-BE85-F3BD-F567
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
// uses-cert: stamp GOLD 8659-66B7-3322-C189
ProfilePatch levelPatch()
{
    ProfilePatch patch;
    patch.level = core::TrimGain::make(kPatchLevel).value();
    return patch;
}

/// The plain profile at the level of the patch.
// uses-cert: stamp GOLD 8CFE-042B-A9C9-F964
core::SoundProfile quieter()
{
    return kPlain.withLevel(*levelPatch().level);
}

// uses-cert: stamp GOLD 1452-D81E-542A-BAE7
TEST(ProfilePatching, AnEmptyPatchChangesNothing)
{
    EXPECT_EQ(svc::patched(shapedProfile(), ProfilePatch{}),
              shapedProfile());
}

// uses-cert: stamp GOLD CB2A-6C65-CFD7-BF2D
TEST(ProfilePatching, EachPresentFieldIsTaken)
{
    ProfilePatch patch = levelPatch();
    patch.stages[kChangedStage] = testBand();
    patch.loudness = core::LoudnessMode::Off;
    patch.bass = core::BassEnhancer{core::BassEnhancerMode::Off,
                                    kPlain.bass().intensity};

    const auto next = svc::patched(kPlain, patch);

    ASSERT_TRUE(next.has_value());
    EXPECT_EQ(next->stage(changedStage()), core::EqStage{testBand()});
    EXPECT_EQ(next->level(), *patch.level);
    EXPECT_EQ(next->loudness(), core::LoudnessMode::Off);
    EXPECT_EQ(next->bass(), *patch.bass);
}

// uses-cert: stamp GOLD 3246-0807-5924-557C
TEST(ProfilePatching, ABandOnTheFirstStageIsRefused)
{
    ProfilePatch patch;
    patch.stages.front() = testBand();

    EXPECT_EQ(svc::patched(kPlain, patch),
              std::unexpected(core::ProfileError::LockedStage));
}

/// Editing over a real selector and book, with a fake sink.
// uses-cert: stamp GOLD 3D17-90A7-B706-7C9F
class ProfileEditingFixture : public ::testing::Test,
                              protected FakeBoard {
protected:
    station_test::FakeKeyValueStore store_;
    svc::ProfileBook book_{store_};
    FakeProfileSink sink_;
    FakeMillisClock clock_;
    svc::SourceSelector selector_{ports(), AudioSource::Fm};
    svc::ProfileEditing editing_{book_, sink_, selector_, clock_};

    // uses-cert: stamp GOLD 72C9-0BF0-A699-85BC
    void SetUp() override { ASSERT_TRUE(book_.load().has_value()); }
};

// uses-cert: stamp GOLD 6DB3-54E1-37E4-DD6F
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

// uses-cert: stamp GOLD 531C-9B9D-DF11-08EE
TEST_F(ProfileEditingFixture, TheWriteIsCountedFromTheChange)
{
    clock_.set(at(kMidway));
    ASSERT_TRUE(editing_.change(levelPatch()).has_value());

    book_.tick(at(kWriteDue));
    EXPECT_EQ(store_.state().writes, 0U);
    book_.tick(at(kMidway + kWriteDue));
    EXPECT_EQ(store_.state().writes, 1U);
}

// uses-cert: stamp GOLD 337E-3963-5298-0CBF
TEST_F(ProfileEditingFixture, AnEmptyPatchCallsNothing)
{
    EXPECT_TRUE(editing_.change(ProfilePatch{}).has_value());
    EXPECT_TRUE(sink_.calls.empty());
}

// uses-cert: stamp GOLD 3C27-FB3D-F072-D349
TEST_F(ProfileEditingFixture, ALockedStageCallsNothing)
{
    ProfilePatch patch;
    patch.stages.front() = testBand();

    EXPECT_EQ(editing_.change(patch),
              std::unexpected(ProfileEditError::LockedStage));
    EXPECT_TRUE(sink_.calls.empty());
}

// uses-cert: stamp GOLD B02B-B3E4-E367-8474
TEST_F(ProfileEditingFixture, AFailedSinkRestoresAndRecordsNothing)
{
    const std::pair<SinkError, ProfileEditError> cases[]{
        {SinkError::AnalogOff, ProfileEditError::AnalogOff},
        {SinkError::NotReady, ProfileEditError::NotReady},
        {SinkError::Timeout, ProfileEditError::Timeout},
        {SinkError::Failed, ProfileEditError::Failed},
        {SinkError::Rejected, ProfileEditError::Rejected}};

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

// uses-cert: stamp GOLD 78E3-4CB5-A012-9313
TEST_F(ProfileEditingFixture, ABookThatCannotWriteCallsNothing)
{
    svc::ProfileBook unloaded{store_};
    svc::ProfileEditing editing{unloaded, sink_, selector_, clock_};

    EXPECT_EQ(editing.change(levelPatch()),
              std::unexpected(ProfileEditError::ReadOnly));
    EXPECT_TRUE(sink_.calls.empty());
}

// uses-cert: stamp GOLD 085E-A443-AEC0-ADF2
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
// uses-cert: stamp GOLD B0A3-4538-9C39-13A4
struct Radio : FakeBoard {
    station_test::FakeKeyValueStore store;
    svc::ProfileBook book{store};
    FakeProfileSink sink;
    FakeMillisClock clock;
    svc::ProfileApplier applier{book, sink};
    svc::SourceSelector selector{shapingPorts(), AudioSource::Fm};
    svc::ProfileEditing editing{book, sink, selector, clock};

    /// The fake ports, with the real applier as the profile port.
    // uses-cert: stamp GOLD 108E-5B18-AB30-0AC1
    svc::SourcePorts shapingPorts()
    {
        const svc::SourcePorts fakes = ports();
        return {fakes.route,  fakes.mute,   fakes.analog, fakes.wait,
                fakes.volume, fakes.chosen, applier};
    }
};

/// Asks for DAB and ESP32 in turn, many times.
// uses-cert: stamp GOLD 0BC4-44C0-13A9-E9D2
void changeSources(svc::ISourceSelect& selection)
{
    for (int i = 0; i < kConcurrentRounds; ++i) {
        const auto next = i % 2 == 0 ? AudioSource::Dab : AudioSource::Esp32;
        EXPECT_TRUE(selection.select(next).has_value());
    }
}

/// Changes and reads the profile in use, many times.
// uses-cert: stamp GOLD DF0C-C409-6C2D-5E09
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
// uses-cert: stamp GOLD F062-3EBA-7EB4-DF4E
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
