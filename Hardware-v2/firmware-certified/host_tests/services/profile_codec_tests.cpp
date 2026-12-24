// uses-cert: stamp-file GOLD 246C-B37B-CBF8-BC68
/// @file
/// Tests of the four profiles and of their stored form.
#include <gtest/gtest.h>

#include <algorithm>
#include <cstdint>
#include <vector>

#include "core/crc32.hpp"
#include "core/little_endian.hpp"
#include "profile_test_constants.hpp"
#include "profile_values.hpp"
#include "svc/profile_codec.hpp"

namespace {

using namespace svc_test;
using svc::ProfileCodec;
using svc::ProfileDecodeError;
using svc::ProfiledSource;
using svc::ProfileSet;

/// Writes the CRC-32 of the bytes before it over the last four.
// uses-cert: stamp GOLD 77C6-9F3B-F43D-58F4
std::vector<std::uint8_t> sealed(std::vector<std::uint8_t> bytes)
{
    bytes.resize(bytes.size() - kCrcBytes);
    core::appendU32Le(bytes, core::crc32(bytes));
    return bytes;
}

/// The stored factory profiles with one byte changed and a right CRC.
// uses-cert: stamp GOLD 282F-2693-9D44-17C1
std::vector<std::uint8_t> withByte(std::size_t at, std::uint8_t value)
{
    auto bytes = ProfileCodec::encode(ProfileSet::factory());
    bytes.at(at) = value;
    return sealed(bytes);
}

/// The profiles with the DAB one shaped.
// uses-cert: stamp GOLD AB2D-E91E-07EE-9DE3
ProfileSet dabShaped()
{
    return ProfileSet::factory().with(ProfiledSource::Dab, shapedProfile());
}

// uses-cert: stamp GOLD 40D2-EFE2-F095-CCBA
TEST(ProfiledSources, EverySourceButTheBeepHasAProfile)
{
    using svc::AudioSource;
    using svc::profiledSource;

    EXPECT_EQ(profiledSource(AudioSource::Fm), ProfiledSource::Fm);
    EXPECT_EQ(profiledSource(AudioSource::Dab), ProfiledSource::Dab);
    EXPECT_EQ(profiledSource(AudioSource::Bluetooth),
              ProfiledSource::Bluetooth);
    EXPECT_EQ(profiledSource(AudioSource::Esp32), ProfiledSource::Esp32);
    EXPECT_FALSE(profiledSource(AudioSource::Beep).has_value());
}

// uses-cert: stamp GOLD 461D-16F6-0B19-1D67
TEST(ProfileSetValue, ChangingOneSourceLeavesTheOthers)
{
    const auto set = dabShaped();

    EXPECT_EQ(set.of(ProfiledSource::Dab), shapedProfile());
    EXPECT_EQ(set.of(ProfiledSource::Fm), core::SoundProfile::factory());
    EXPECT_EQ(set.of(ProfiledSource::Esp32), core::SoundProfile::factory());
    EXPECT_NE(set, ProfileSet::factory());
}

// uses-cert: stamp GOLD EFCA-CE5D-02DE-8041
TEST(ProfileCodecBytes, RoundTripsInItsFixedLength)
{
    const auto bytes = ProfileCodec::encode(dabShaped());

    EXPECT_EQ(bytes.size(), kStoredProfilesBytes);
    EXPECT_EQ(ProfileCodec::decode(bytes), dabShaped());
    EXPECT_EQ(ProfileCodec::encode(ProfileSet::factory()).size(),
              kStoredProfilesBytes);
}

// uses-cert: stamp GOLD 2963-EE46-4029-F148
TEST(ProfileCodecBytes, RoundTripsTheLoudnessOn)
{
    const auto loud = ProfileSet::factory().with(
        ProfiledSource::Dab, core::SoundProfile::factory().withLoudness(
                                 core::LoudnessMode::On));

    EXPECT_EQ(ProfileCodec::decode(ProfileCodec::encode(loud)), loud);
}

// uses-cert: stamp GOLD D4B2-427E-06B7-8B0A
TEST(ProfileCodecBytes, RefusesADamagedOrWronglySizedBlob)
{
    const auto good = ProfileCodec::encode(ProfileSet::factory());
    auto damaged = good;
    damaged.back() = static_cast<std::uint8_t>(~damaged.back());
    auto shorter = good;
    shorter.pop_back();
    auto longer = good;
    longer.push_back(0);
    const auto corrupt = std::unexpected(ProfileDecodeError::Corrupt);

    EXPECT_EQ(ProfileCodec::decode(damaged), corrupt);
    EXPECT_EQ(ProfileCodec::decode(shorter), corrupt);
    EXPECT_EQ(ProfileCodec::decode(longer), corrupt);
    EXPECT_EQ(ProfileCodec::decode({}), corrupt);
}

// uses-cert: stamp GOLD 1320-883A-C412-BFCA
TEST(ProfileCodecBytes, ReportsAnUnknownVersionFirst)
{
    EXPECT_EQ(ProfileCodec::decode(withByte(kVersionAt, kUnknownVersion)),
              std::unexpected(ProfileDecodeError::UnknownVersion));
    const std::vector<std::uint8_t> newer{kUnknownVersion};
    EXPECT_EQ(ProfileCodec::decode(newer),
              std::unexpected(ProfileDecodeError::UnknownVersion));
}

// uses-cert: stamp GOLD B0AC-9D94-1D57-9330
TEST(ProfileCodecBytes, RefusesValuesNoEncoderWrites)
{
    const auto corrupt = std::unexpected(ProfileDecodeError::Corrupt);

    EXPECT_EQ(ProfileCodec::decode(withByte(kStageOneKindAt, kUnknownKind)),
              corrupt);
    EXPECT_EQ(ProfileCodec::decode(withByte(kStageOneFrequencyAt, kJunk)),
              corrupt);
    EXPECT_EQ(ProfileCodec::decode(withByte(kStageOneKindAt, kBandKind)),
              corrupt);
    EXPECT_EQ(ProfileCodec::decode(withByte(kFirstLoudnessAt, kUnknownMode)),
              corrupt);
    EXPECT_EQ(ProfileCodec::decode(withByte(kFirstBassModeAt, kUnknownMode)),
              corrupt);
    EXPECT_EQ(ProfileCodec::decode(
                  withByte(kFirstBassIntensityAt, kTooMuchIntensity)),
              corrupt);
    EXPECT_EQ(
        ProfileCodec::decode(withByte(kFirstLevelAt, kTooHighLevelByte)),
        corrupt);
}

// uses-cert: stamp GOLD B591-BE76-3FDA-964E
TEST(ProfileCodecBytes, RefusesABandOnTheLockedStage)
{
    auto bytes = ProfileCodec::encode(dabShaped().with(
        ProfiledSource::Fm, shapedProfile()));
    const std::size_t stageBytes = kStageOneKindAt - kStageZeroKindAt;
    const auto band =
        bytes.begin() + kStageZeroKindAt + kChangedStage * stageBytes;
    std::copy_n(band, stageBytes, bytes.begin() + kStageZeroKindAt);

    EXPECT_EQ(ProfileCodec::decode(sealed(bytes)),
              std::unexpected(ProfileDecodeError::Corrupt));
}

}  // namespace
