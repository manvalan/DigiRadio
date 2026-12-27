// uses-cert: stamp-file GOLD 5B48-5368-68B6-C09C
/// @file
/// The numbers of a stream stay inside their ranges; the closed sets have
/// names.

#include <gtest/gtest.h>

#include <set>
#include <string_view>

#include "stream/stream_names.hpp"
#include "stream/stream_values.hpp"
#include "stream_test_constants.hpp"

namespace {

using namespace stream;
using namespace stream_test;

// uses-cert: stamp GOLD 3D45-1BA2-8B8B-4438
TEST(IcyMetaInterval, ReadsTheHeader)
{
    const auto usual = IcyMetaInterval::parse("8192");
    const auto spaced = IcyMetaInterval::parse(" 65535 ");
    ASSERT_TRUE(usual && spaced);
    EXPECT_EQ(usual->bytes(), kUsualInterval);
    EXPECT_EQ(spaced->bytes(), kLargestInterval);
    EXPECT_TRUE(usual->present());
}

// uses-cert: stamp GOLD 4DFB-EC56-8F87-4F28
TEST(IcyMetaInterval, ZeroMeansNoIcy)
{
    const auto zero = IcyMetaInterval::parse("0");
    ASSERT_TRUE(zero);
    EXPECT_FALSE(zero->present());
    EXPECT_FALSE(IcyMetaInterval::none().present());
    EXPECT_EQ(IcyMetaInterval::none().bytes(), kNoInterval);
}

// uses-cert: stamp GOLD 2189-E28F-C8D4-8468
TEST(IcyMetaInterval, RefusesWhatIsNoInterval)
{
    for (const std::string_view text : {"", "-1", "8k", "81 92", "+5"}) {
        const auto read = IcyMetaInterval::parse(text);
        ASSERT_FALSE(read) << text;
        EXPECT_EQ(read.error(), IcyIntervalError::NotANumber) << text;
    }
    const auto large = IcyMetaInterval::parse("65536");
    ASSERT_FALSE(large);
    EXPECT_EQ(large.error(), IcyIntervalError::TooLarge);
}

// uses-cert: stamp GOLD 1788-7970-4582-4F21
TEST(RingBytes, HoldsALevelInsideItsCapacity)
{
    const auto full = RingBytes::make(kFullRing, kFullRing);
    const auto empty = RingBytes::make(kEmptyRing, kHalfRing);
    ASSERT_TRUE(full && empty);
    EXPECT_EQ(full->level(), kFullRing);
    EXPECT_EQ(empty->level(), kEmptyRing);
    EXPECT_EQ(empty->capacity(), kHalfRing);
}

// uses-cert: stamp GOLD 98B8-F7B3-0870-BFB6
TEST(RingBytes, RefusesImpossibleRings)
{
    const auto over = RingBytes::make(kFullRing, kHalfRing);
    const auto big = RingBytes::make(kEmptyRing, kOversizeRing);
    const auto below = RingBytes::make(kNegativeBytes, kHalfRing);
    const auto none = RingBytes::make(kEmptyRing, kNegativeBytes);
    ASSERT_FALSE(over || big || below || none);
    EXPECT_EQ(over.error(), RingError::LevelAboveCapacity);
    EXPECT_EQ(big.error(), RingError::CapacityAboveLimit);
    EXPECT_EQ(below.error(), RingError::Negative);
    EXPECT_EQ(none.error(), RingError::Negative);
}

// uses-cert: stamp GOLD 644A-FF4A-0A1E-F473
TEST(SampleRate, TakesOnlyTheRatesOfMpegAndAac)
{
    for (const auto hertz : kValidRates) {
        const core::Frequency<core::Hz> rate(hertz);
        const auto made = SampleRate::make(rate);
        ASSERT_TRUE(made) << hertz;
        EXPECT_EQ(made->value(), rate);
    }
}

// uses-cert: stamp GOLD C34F-E1E2-8EF9-0A73
TEST(SampleRate, SaysWhyARateIsRefused)
{
    const auto low = SampleRate::make(kRateTooLow);
    const auto between = SampleRate::make(kRateBetween);
    const auto high = SampleRate::make(kRateTooHigh);
    ASSERT_FALSE(low || between || high);
    EXPECT_EQ(low.error(), core::RangeError::BelowMin);
    EXPECT_EQ(between.error(), core::RangeError::Gap);
    EXPECT_EQ(high.error(), core::RangeError::AboveMax);
}

// uses-cert: stamp GOLD 75C4-DAD2-A45C-70F1
TEST(ChannelCount, IsMonoOrStereo)
{
    EXPECT_TRUE(ChannelCount::make(1));
    EXPECT_TRUE(ChannelCount::make(kStereo));
    EXPECT_FALSE(ChannelCount::make(kNoChannel));
    EXPECT_FALSE(ChannelCount::make(kSurround));
}

// uses-cert: stamp GOLD C549-4561-A3A8-38A7
TEST(BitrateKbps, GoesFromEightTo512)
{
    EXPECT_TRUE(BitrateKbps::make(kBitrateLowest));
    EXPECT_TRUE(BitrateKbps::make(kBitrateHighest));
    EXPECT_FALSE(BitrateKbps::make(kBitrateTooLow));
    EXPECT_FALSE(BitrateKbps::make(kBitrateTooHigh));
}

// uses-cert: stamp GOLD 62C4-C360-EAFD-20B0
TEST(DriftPpm, IsNeverBeyondItsLimit)
{
    EXPECT_EQ(DriftPpm::clamped(kSmallDrift).value(), kSmallDrift);
    EXPECT_EQ(DriftPpm::clamped(kWildDrift).value(), kDriftLimit);
    EXPECT_EQ(DriftPpm::clamped(kWildBackDrift).value(), kDriftFloor);
}

// uses-cert: stamp GOLD 3C8E-F9B2-CCE6-69F0
TEST(StreamNames, CodecsAndStates)
{
    EXPECT_EQ(nameOf(StreamCodec::Mp3), "mp3");
    EXPECT_EQ(nameOf(StreamCodec::Aac), "aac");
    EXPECT_EQ(nameOf(StreamCodec::Unknown), "unknown");
    EXPECT_EQ(nameOf(StreamState::Idle), "idle");
    EXPECT_EQ(nameOf(StreamState::Connecting), "connecting");
    EXPECT_EQ(nameOf(StreamState::Buffering), "buffering");
    EXPECT_EQ(nameOf(StreamState::Playing), "playing");
    EXPECT_EQ(nameOf(StreamState::Error), "error");
    EXPECT_EQ(nameOf(StreamState::PausedUpdate), "paused_update");
    EXPECT_EQ(nameOf(StreamState::Yielded), "yielded");
    EXPECT_EQ(nameOf(StreamState::Unavailable), "unavailable");
}

// uses-cert: stamp GOLD AFE7-9C44-FA61-EBF4
TEST(StreamNames, ErrorsKeepTheNamesOfTheFirstGeneration)
{
    EXPECT_EQ(nameOf(StreamError::InvalidUrl), "invalid_url");
    EXPECT_EQ(nameOf(StreamError::ConnectFailed), "connect_failed");
    EXPECT_EQ(nameOf(StreamError::HttpStatus), "http_status");
    EXPECT_EQ(nameOf(StreamError::NotAudio), "not_audio");
    EXPECT_EQ(nameOf(StreamError::UnsupportedFormat), "unsupported_format");
    EXPECT_EQ(nameOf(StreamError::PlaylistLoop), "playlist_loop");
    EXPECT_EQ(nameOf(StreamError::DecoderFailed), "decoder_failed");
    EXPECT_EQ(nameOf(StreamError::Underrun), "underrun");
    EXPECT_EQ(nameOf(StreamError::OutOfMemory), "out_of_memory");
    EXPECT_EQ(nameOf(StreamError::AudioOutput), "audio_output");
    EXPECT_EQ(nameOf(StreamError::Esp32I2sOff), "esp32_i2s_off");
    EXPECT_EQ(nameOf(StreamError::DspNotRunning), "dsp_not_running");
    EXPECT_EQ(nameOf(StreamError::Held), "held");
}

// uses-cert: stamp GOLD EBC8-AA70-55EB-E574
TEST(StreamNames, FailuresOfTheDecoder)
{
    EXPECT_EQ(nameOf(DecodeError::Fail), "fail");
    EXPECT_EQ(nameOf(DecodeError::MemLack), "mem_lack");
    EXPECT_EQ(nameOf(DecodeError::DataLack), "data_lack");
    EXPECT_EQ(nameOf(DecodeError::HeaderParse), "header_parse");
    EXPECT_EQ(nameOf(DecodeError::NotSupport), "not_support");
    EXPECT_EQ(nameOf(DecodeError::BuffNotEnough), "buff_not_enough");
}

// uses-cert: stamp GOLD 129A-9112-D9B3-C74F
TEST(StreamNames, AValueOutsideTheSetIsUnknown)
{
    EXPECT_EQ(nameOf(static_cast<StreamCodec>(kForeignValue)), "unknown");
    EXPECT_EQ(nameOf(static_cast<StreamState>(kForeignValue)), "unknown");
    EXPECT_EQ(nameOf(static_cast<StreamError>(kForeignValue)), "unknown");
    EXPECT_EQ(nameOf(static_cast<DecodeError>(kForeignValue)), "unknown");
}

}  // namespace
