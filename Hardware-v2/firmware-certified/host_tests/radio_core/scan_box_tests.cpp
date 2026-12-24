// uses-cert: stamp-file GOLD A5FF-4E79-063C-D4C4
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
// uses-cert: stamp GOLD 5901-A90E-267A-0756
struct Rig {
    radio_test::FakeRadioTime time;
    radio::ScanBox box{time};
};

/// A station on the found frequency.
// uses-cert: stamp GOLD 8568-86B1-5A1A-E966
radio::FoundFm station()
{
    return {.frequency = *radio::FmFrequency::make(
                core::Frequency<core::kHz>{radio_test::kSeekFoundKhz})};
}

/// Adds more stations than the box holds.
// uses-cert: stamp GOLD 0EFE-2B94-7457-9C23
void overfill(radio::ScanBox& box)
{
    for (std::size_t i = 0; i <= radio::kScanFmCapacity; ++i) {
        box.add(station());
    }
}

// uses-cert: stamp GOLD 619A-16AE-9159-FC11
TEST(ScanStationText, refusesLongAndControlTexts)
{
    EXPECT_FALSE(radio::StationText::make(radio_test::kTooLongName));
    EXPECT_FALSE(radio::StationText::make("a\nb"));
    EXPECT_EQ(radio::StationText::fitted("Uno").text(), "Uno");
}

// uses-cert: stamp GOLD 863F-C034-EC35-B6A0
TEST(ScanStationText, findsAPartIgnoringCase)
{
    const auto name = radio::StationText::fitted("Radio Uno");

    EXPECT_TRUE(name.contains(radio::StationText::fitted("UNO")));
    EXPECT_TRUE(name.contains(radio::StationText{}));
    EXPECT_FALSE(name.contains(radio::StationText::fitted("due")));
}

// uses-cert: stamp GOLD D83B-0CCD-4575-7FC3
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

// uses-cert: stamp GOLD AB74-18C5-2E69-B9EF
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

// uses-cert: stamp GOLD 7D92-5848-6B92-4631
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

// uses-cert: stamp GOLD A416-5536-B5C1-91EB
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
