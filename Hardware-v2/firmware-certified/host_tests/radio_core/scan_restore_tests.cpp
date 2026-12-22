// uses-cert: stamp-file GOLD 599D-E17A-F9F4-D733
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
// uses-cert: stamp GOLD 9C73-5AC9-FB3A-7B79
struct Rig : radio_test::ScanServiceRig {
    // uses-cert: stamp GOLD CA4E-DE30-27B0-AD31
    Rig()
    {
        base.chip.replies().air().dab = &dab;
        band.air(radio_test::kLowStation);
        band.air(radio_test::kMidStation);
        const auto mid = radio::FmFrequency::make(
            core::Frequency<core::kHz>{radio_test::kMidStationKhz});
        static_cast<void>(give(radio::command::TuneFm{*mid}));
        atBoot = band.mutes().size();
    }

    /// Whether AUDIO_MUTE was set, then cleared, since the boot.
    // uses-cert: stamp GOLD 68C0-D5BA-8B52-9B00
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

// uses-cert: stamp GOLD C61B-9A67-4198-035A
TEST(ScanRestore, mutesAScanAndTunesTheStationBack)
{
    Rig rig;
    ASSERT_TRUE(rig.start(kFull));

    rig.runToEnd();

    EXPECT_EQ(rig.band.tuned(), radio_test::kMidStation);
    EXPECT_TRUE(rig.silencedAndGaveBack());
}

// uses-cert: stamp GOLD 3CC5-565A-ED50-5F1B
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

// uses-cert: stamp GOLD 66CF-9EA6-B2E4-6D90
TEST(ScanRestore, givesBackWhenCancelled)
{
    Rig rig;
    ASSERT_TRUE(rig.start(kFull));
    static_cast<void>(rig.give(radio::command::AdvanceScan{}));

    static_cast<void>(rig.give(radio::command::CancelScan{}));

    EXPECT_EQ(rig.band.tuned(), radio_test::kMidStation);
    EXPECT_TRUE(rig.silencedAndGaveBack());
}

// uses-cert: stamp GOLD E7BD-DC7B-EF94-D5FB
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

// uses-cert: stamp GOLD 3976-FEE3-87B6-7F35
TEST(ScanRestore, staysOnTheStationOfASeek)
{
    Rig rig;
    ASSERT_TRUE(rig.start(kSeek));

    rig.runToEnd();

    EXPECT_EQ(rig.band.tuned(), radio_test::kLowStation);
}

}  // namespace
