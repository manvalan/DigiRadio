// uses-cert: stamp-file GOLD 216B-323F-84E1-4584
/// @file
/// Host tests of the scan data.

#include <gtest/gtest.h>

#include <array>
#include <thread>

#include "fake_radio_time.hpp"
#include "radio/scan_box.hpp"
#include "scan_test_constants.hpp"

namespace {

using radio::ScanCompleteness;

/// A box over the fake clock.
// uses-cert: stamp GOLD 922C-149F-5CF2-E058
struct Rig {
    radio_test::FakeRadioTime time;
    radio::ScanBox box{time};
};

/// A station on the found frequency.
// uses-cert: stamp GOLD E1BA-DCD8-4193-902A
radio::FoundFm station()
{
    return {.frequency = *radio::FmFrequency::make(
                core::Frequency<core::kHz>{radio_test::kSeekFoundKhz})};
}

/// Adds more stations than the box holds.
// uses-cert: stamp GOLD B485-BCAD-5A80-FB77
void overfill(radio::ScanBox& box)
{
    for (std::size_t i = 0; i <= radio::kScanFmCapacity; ++i) {
        box.add(station());
    }
}

// uses-cert: stamp GOLD 6A67-E05B-31E7-ABB6
TEST(ScanStationText, refusesLongAndControlTexts)
{
    EXPECT_FALSE(radio::StationText::make(radio_test::kTooLongName));
    EXPECT_FALSE(radio::StationText::make("a\nb"));
    EXPECT_EQ(radio::StationText::fitted("Uno").text(), "Uno");
}

// uses-cert: stamp GOLD 9F8F-A227-88F1-C828
TEST(ScanStationText, findsAPartIgnoringCase)
{
    const auto name = radio::StationText::fitted("Radio Uno");

    EXPECT_TRUE(name.contains(radio::StationText::fitted("UNO")));
    EXPECT_TRUE(name.contains(radio::StationText{}));
    EXPECT_FALSE(name.contains(radio::StationText::fitted("due")));
}

// uses-cert: stamp GOLD E55B-1F9A-3FF1-7583
TEST(ScanBoxData, marksADroppedStation)
{
    Rig rig;
    rig.box.begin({});
    overfill(rig.box);
    rig.box.finish({});

    std::array<std::optional<radio::FoundFm>, radio::kScanFmCapacity> out{};
    EXPECT_EQ(rig.box.copyFm(0, out), radio::kScanFmCapacity);
    EXPECT_EQ(rig.box.report().completeness, ScanCompleteness::Incomplete);
}

// uses-cert: stamp GOLD 993D-FC16-5642-B8CE
TEST(ScanBoxData, renamesAndCopiesFromAPlace)
{
    Rig rig;
    rig.box.begin({});
    rig.box.add(station());
    rig.box.add(station());
    rig.box.rename(1, radio::StationText::fitted("Uno"));

    std::array<std::optional<radio::FoundFm>, 2> out{};
    ASSERT_EQ(rig.box.copyFm(1, out), 1U);
    EXPECT_EQ(out.front()->name.text(), "Uno");
}

// uses-cert: stamp GOLD 83F7-373A-723D-8FC9
TEST(ScanBoxData, neverLowersProgressAndForgetsOnBegin)
{
    Rig rig;
    rig.box.begin({});
    rig.box.add(station());
    rig.box.progress(core::Ratio<core::percent>{2});
    rig.box.progress(core::Ratio<core::percent>{1});
    EXPECT_EQ(rig.box.report().progress.value(), 2);

    rig.box.begin({});
    std::array<std::optional<radio::FoundFm>, 2> out{};
    EXPECT_EQ(rig.box.copyFm(0, out), 0U);
}

// uses-cert: stamp GOLD 5CA7-09EA-2AB9-FF20
TEST(ScanBoxData, isReadWhileItIsWritten)
{
    Rig rig;
    rig.box.begin({});
    std::thread writer([&] { overfill(rig.box); });
    std::array<std::optional<radio::FoundFm>, 2> out{};
    for (std::size_t i = 0; i <= radio::kScanFmCapacity; ++i) {
        EXPECT_LE(rig.box.copyFm(0, out), out.size());
        static_cast<void>(rig.box.report());
    }
    writer.join();
}

}  // namespace
