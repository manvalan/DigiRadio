// uses-cert: stamp-file GOLD 6BC0-E7BB-F491-FD58
/// @file
/// Host tests of the silence of a scan and of what comes back after it.

#include <gtest/gtest.h>

#include <algorithm>
#include <span>

#include "fake_dab_band.hpp"
#include "scan_service_rig.hpp"

namespace {

constexpr radio::ScanRequest kFull{.kind = radio::ScanKind::Full};
constexpr radio::ScanRequest kSeek{.kind = radio::ScanKind::Seek};

/// A rig that listens to the middle station.
// uses-cert: stamp GOLD 2D1A-3300-BB08-D978
struct Rig : radio_test::ScanServiceRig {
    // uses-cert: stamp GOLD 7D0C-3858-2183-1102
    Rig()
    {
        base.chip.replies().air().dab = &dab;
        band.air(radio_test::kLowStation);
        band.air(radio_test::kMidStation);
        const auto mid = radio::FmFrequency::make(
            core::Frequency<core::kHz>{radio_test::kMidStationKhz});
        static_cast<void>(give(
            radio::command::TuneFm{*mid, radio::TuneOrigin::Person}));
        atBoot = band.mutes().size();
    }

    /// Whether AUDIO_MUTE was set, then cleared, since the boot.
    // uses-cert: stamp GOLD B845-0EB6-B352-CFB9
    bool silencedAndGaveBack() const
    {
        const auto& written = band.mutes();
        return written.size() >= atBoot + 2 &&
               std::ranges::equal(std::span(written).last(2),
                                  radio_test::kMutedThenUnmuted);
    }

    /// Values written by the boot.
    std::size_t atBoot = 0;
    radio_test::FakeDabBand dab;
};

// uses-cert: stamp GOLD 5B0B-BB7E-F360-1482
TEST(ScanRestore, mutesAScanAndTunesTheStationBack)
{
    Rig rig;
    ASSERT_TRUE(rig.start(kFull));

    rig.runToEnd();

    EXPECT_EQ(rig.band.tuned(), radio_test::kMidStation);
    EXPECT_TRUE(rig.silencedAndGaveBack());
    // R10: the return to the station is a tune the radio made by itself.
    EXPECT_EQ(rig.base.service.publications().selfTunes, 1U);
}

// uses-cert: stamp GOLD 7636-D4A1-2DFF-E509
TEST(ScanRestore, comesBackFromDabToFm)
{
    Rig rig;
    auto request = kFull;
    request.band = radio::Band::Dab;
    ASSERT_TRUE(rig.start(request));

    rig.runToEnd();

    EXPECT_EQ(rig.base.service.health().chip.band, radio::Band::Fm);
    EXPECT_EQ(rig.band.tuned(), radio_test::kMidStation);
}

// uses-cert: stamp GOLD 0FE7-D1E1-9860-481A
TEST(ScanRestore, givesBackWhenCancelled)
{
    Rig rig;
    ASSERT_TRUE(rig.start(kFull));
    static_cast<void>(rig.give(radio::command::AdvanceScan{}));

    static_cast<void>(rig.give(radio::command::CancelScan{}));

    EXPECT_EQ(rig.band.tuned(), radio_test::kMidStation);
    EXPECT_TRUE(rig.silencedAndGaveBack());
}

// uses-cert: stamp GOLD 8591-5212-4BCA-E9C6
TEST(ScanRestore, tunesTheStationBackWhenASeekRunsOutOfTime)
{
    Rig rig;
    rig.band.slowDown(radio_test::kSlowLooks);
    auto request = kSeek;
    request.budget = radio_test::kShortBudget;
    ASSERT_TRUE(rig.start(request));

    rig.runToEnd();

    EXPECT_EQ(rig.report().state, radio::ScanState::Failed);
    EXPECT_EQ(rig.band.tuned(), radio_test::kMidStation);
    EXPECT_EQ(rig.band.mutes().size(), rig.atBoot);
}

// uses-cert: stamp GOLD A7AD-2624-E6C2-DD2E
TEST(ScanRestore, staysOnTheStationOfASeek)
{
    Rig rig;
    ASSERT_TRUE(rig.start(kSeek));

    rig.runToEnd();

    EXPECT_EQ(rig.band.tuned(), radio_test::kLowStation);
}

/// Z08: a Find that finds its station stays on it, as a seek does, and
/// the radio tuned it by itself (R10): it does not go back to the station
/// of before.
// uses-cert: stamp GOLD E6E5-3395-0EB2-3FBC
TEST(ScanRestore, staysOnTheStationAFindFinds)
{
    Rig rig;
    rig.band.air(radio_test::kHighStation);
    rig.names.tell(radio_test::kHighStation, radio_test::kHighName);
    ASSERT_TRUE(rig.start(
        {.kind = radio::ScanKind::Find,
         .name = radio::StationText::fitted(radio_test::kHighName)}));

    rig.runToEnd();

    ASSERT_TRUE(rig.report().tally.match.has_value());
    EXPECT_EQ(rig.band.tuned(), radio_test::kHighStation);
    EXPECT_EQ(rig.base.service.publications().selfTunes, 1U);
}

}  // namespace
