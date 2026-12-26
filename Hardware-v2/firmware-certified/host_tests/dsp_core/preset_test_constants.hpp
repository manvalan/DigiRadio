// uses-cert: stamp-file GOLD 6E63-1FFC-80FA-0A93
/// @file
/// Names, slots and the factory table as the preset tests expect them.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

#include "core/quantity.hpp"
#include "dsp/eq_curve.hpp"
#include "dsp/eq_preset.hpp"

namespace dsp::test {

constexpr std::string_view kEmptyName;
constexpr std::string_view kShortestName = "a";
constexpr std::string_view kLongestName = "abcdefghijklmnopqrstuvwx";
constexpr std::string_view kTooLongName = "abcdefghijklmnopqrstuvwxy";
constexpr std::string_view kMyName = "Mine";
constexpr std::string_view kOtherName = "Other";

constexpr std::uint8_t kFirstSlot = 0;
constexpr std::uint8_t kLastSlot = 9;
constexpr std::uint8_t kSlotBeyond = 10;

constexpr std::array<std::int32_t, 10> kIsoCentres{
    31, 63, 125, 250, 500, 1000, 2000, 4000, 8000, 16000};

constexpr double kOctaveQ = 1.41;

/// Shapes of every factory preset: shelves at the ends, peaks between.
constexpr std::array<CurveBandType, 10> kFactoryBandShapes{
    CurveBandType::LowShelf, CurveBandType::Peak, CurveBandType::Peak,
    CurveBandType::Peak,     CurveBandType::Peak, CurveBandType::Peak,
    CurveBandType::Peak,     CurveBandType::Peak, CurveBandType::Peak,
    CurveBandType::HighShelf};

/// One row of the table: preset, name, gains in tenths of a dB.
// uses-cert: stamp GOLD 0004-D2B0-6C92-7B52
struct FactoryRow {
    FactoryPreset preset;
    std::string_view name;
    std::array<std::int32_t, 10> gains;
};

constexpr std::array<FactoryRow, 12> kFactoryRows{{
    {FactoryPreset::Neutral, "Neutral", {0, 0, 0, 0, 0, 0, 0, 0, 0, 0}},
    {FactoryPreset::Music, "Music", {10, 20, 20, 0, 0, 0, 5, 10, 20, 15}},
    {FactoryPreset::Bass, "Bass", {30, 50, 40, 10, 5, 0, 0, 0, 0, 0}},
    {FactoryPreset::Classical, "Classical",
     {5, 10, 5, 0, 0, 0, 0, 0, 10, 5}},
    {FactoryPreset::Voice, "Voice",
     {-60, -40, -30, 0, 10, 30, 30, 20, -10, -20}},
    {FactoryPreset::Night, "Night",
     {-40, -30, -20, 0, 0, 20, 15, 10, -20, -20}},
    {FactoryPreset::Rock, "Rock",
     {45, 45, 30, -30, -45, -25, 10, 35, 60, 65}},
    {FactoryPreset::Pop, "Pop",
     {-15, -15, 25, 45, 45, 30, 10, -10, -15, -15}},
    {FactoryPreset::Dance, "Dance",
     {55, 55, 45, 10, 0, -5, -30, -40, -40, -5}},
    {FactoryPreset::Live, "Live",
     {-35, -35, 0, 25, 30, 35, 35, 30, 20, 10}},
    {FactoryPreset::LargeHall, "Large Hall",
     {60, 60, 60, 40, 30, 0, -25, -35, -35, 0}},
    {FactoryPreset::Jazz, "Jazz", {20, 30, 20, 10, -10, -10, 0, 10, 20, 20}},
}};

}  // namespace dsp::test
