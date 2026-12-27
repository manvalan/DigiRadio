// uses-cert: stamp-file GOLD 8AD7-3879-5C8C-894E
/// @file
/// Values of the tests of the streams.
#pragma once

#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <string_view>

#include "core/point.hpp"
#include "core/quantity.hpp"

namespace stream_test {

/// Lengths around the limits of a URL.
constexpr std::size_t kShortestUrl = 8;
constexpr std::size_t kTooShortUrl = 7;
constexpr std::size_t kLongestUrl = 200;
constexpr std::size_t kTooLongUrl = 201;

/// Lengths around the limit of a title.
constexpr std::size_t kTitleLimit = 128;
constexpr std::size_t kBelowTitleLimit = 127;
constexpr std::size_t kLongTitle = 300;

/// ICY intervals.
constexpr core::Size<core::bytes> kNoInterval{0};
constexpr core::Size<core::bytes> kUsualInterval{8192};
constexpr core::Size<core::bytes> kLargestInterval{65535};

/// Amounts of the ring.
constexpr core::Size<core::bytes> kEmptyRing{0};
constexpr core::Size<core::bytes> kHalfRing{131072};
constexpr core::Size<core::bytes> kFullRing{262144};
constexpr core::Size<core::bytes> kOversizeRing{262145};
constexpr core::Size<core::bytes> kNegativeBytes{-1};

/// Every sample rate of MPEG audio and AAC.
constexpr auto kValidRates = std::to_array<std::int32_t>(
    {8000, 11025, 12000, 16000, 22050, 24000, 32000, 44100, 48000});
constexpr core::Frequency<core::Hz> kRateTooLow{7999};
constexpr core::Frequency<core::Hz> kRateBetween{44000};
constexpr core::Frequency<core::Hz> kRateTooHigh{96000};

/// Channels.
constexpr std::uint8_t kNoChannel = 0;
constexpr std::uint8_t kStereo = 2;
constexpr std::uint8_t kSurround = 6;

/// Bitrates.
constexpr std::uint16_t kBitrateTooLow = 7;
constexpr std::uint16_t kBitrateLowest = 8;
constexpr std::uint16_t kBitrateHighest = 512;
constexpr std::uint16_t kBitrateTooHigh = 513;

/// Corrections of the drift.
constexpr core::Deviation<core::ppm> kSmallDrift{-37};
constexpr core::Deviation<core::ppm> kDriftLimit{500};
constexpr core::Deviation<core::ppm> kDriftFloor{-500};
constexpr core::Deviation<core::ppm> kWildDrift{40000};
constexpr core::Deviation<core::ppm> kWildBackDrift{-40000};

/// A value no enum of the streams holds.
constexpr std::uint8_t kForeignValue = 200;

/// First bytes of frames of MPEG audio layer III and of ADTS.
constexpr std::string_view kMp3Frame = "\xff\xfb\x90\x64";
constexpr std::string_view kMp2v5Frame = "\xff\xe3\x18\xc4";
constexpr std::string_view kAdtsFrame = "\xff\xf1\x50\x80";
constexpr std::string_view kAdtsMpeg2Frame = "\xff\xf9\x50\x80";

/// Headers that look like a sync word and are none.
constexpr std::string_view kLayerOneFrame = "\xff\xff\x90\x64";
constexpr std::string_view kReservedVersion = "\xff\xeb\x90\x64";
constexpr std::string_view kBadBitrate = "\xff\xfb\xf0\x64";
constexpr std::string_view kBadRate = "\xff\xfb\x9c\x64";
constexpr std::string_view kCutMp3Header = "\xff\xfb";
constexpr std::string_view kCutAdtsHeader = "\xff";
constexpr std::string_view kNoSyncWord = "\x7f\xfb\x90\x64";

/// Playlists a station may chain.
constexpr std::size_t kAllowedHops = 3;

/// The interval of the ICY streams of the tests, as the header writes it.
constexpr std::string_view kShortInterval = "16";

/// Bytes each unit of the length byte stands for.
constexpr std::size_t kLengthUnit = 16;

/// The largest block of metadata.
constexpr std::size_t kLargestBlock = 4080;

/// A small ring and the pieces written into it.
constexpr core::Size<core::bytes> kSmallRing{16};
constexpr std::size_t kSmallRingBytes = 16;
constexpr std::size_t kPiece = 5;
constexpr std::size_t kOverflowPiece = 23;

/// Turns around the small ring.
constexpr std::size_t kWrapTurns = 200;

/// The ring of the two threads and the flow through it.
constexpr core::Size<core::bytes> kThreadRing{1021};
constexpr std::size_t kFlowBytes = 1000000;
constexpr std::size_t kProducerPiece = 379;
constexpr std::size_t kConsumerPiece = 241;

/// Far more than the flow needs, even under a sanitizer.
constexpr std::chrono::seconds kFlowTimeLimit{60};

/// The pattern of the flow: a period that divides no capacity.
constexpr std::size_t kPatternPeriod = 251;

/// The gate: levels around a quarter of the whole ring and around a block.
constexpr core::Size<core::bytes> kBelowQuarter{65535};
constexpr core::Size<core::bytes> kQuarter{65536};
constexpr core::Size<core::bytes> kAboveQuarter{65537};
constexpr core::Size<core::bytes> kBelowBlock{4095};
constexpr core::Size<core::bytes> kBlock{4096};

/// The gate: instants around the three seconds.
constexpr core::Instant<core::ms> kOpened{core::Delay<core::ms>{10000}};
constexpr core::Delay<core::ms> kBeforeStartTimeout{2999};
constexpr core::Delay<core::ms> kAtStartTimeout{3000};
constexpr core::Delay<core::ms> kAfterStartTimeout{3001};
constexpr core::Delay<core::ms> kNoTime{0};

/// The tone of the resampler tests.
constexpr double kToneHz = 1000.0;
constexpr double kToneAmplitude = 30000.0;

/// The largest error allowed on the tone, in steps of 16 bits, about -84 dB
/// below it: a cubic Hermite errs by 0.008 * w^3 * A (0.7 steps here), and
/// the rounding of input and output adds less than one step more.
constexpr int kToneErrorSteps = 2;

/// Output frames skipped at the start, where the past is still silence.
constexpr std::size_t kSettlingFrames = 4;

/// Rates of the resampler tests.
constexpr core::Frequency<core::Hz> kCdRate{44100};
constexpr core::Frequency<core::Hz> kDspRate{48000};

/// Frames of one second of output, and room for the output of the tests.
constexpr std::size_t kOneSecondFrames = 48000;
constexpr std::size_t kRoomFrames = 1000;

/// A signal that visits the whole range of 16 bits.
constexpr std::size_t kScramble = 7919;
constexpr std::size_t kSignalFrames = 4800;

/// Frames the output is behind the input at the end of a stream.
constexpr std::size_t kHeldFrames = 2;

/// Uneven pieces of input and output, in frames.
constexpr auto kInputPieces = std::to_array<std::size_t>({1, 7, 441, 13});
constexpr auto kOutputPieces = std::to_array<std::size_t>({5, 1, 320});

/// Ten seconds at 48 kHz, and the output a trim of 500 ppm adds or takes.
constexpr std::size_t kTrimFrames = 480000;
constexpr std::size_t kTrimmedMore = 480240;
constexpr std::size_t kTrimmedLess = 479760;
constexpr std::size_t kCountSlack = 3;

/// Largest step between two output frames of the tone, trim or not: the
/// slope of the tone, 30000 * 2 * pi * 1000 / 48000, and the rounding.
constexpr int kLargestToneStep = 3930;

/// The drift: the target of the whole ring and levels around it.
constexpr core::Size<core::bytes> kTargetLevel{131072};
constexpr core::Size<core::bytes> kLowLevel{65536};
constexpr core::Size<core::bytes> kHighLevel{196608};
constexpr core::Deviation<core::ppm> kNoDrift{0};
constexpr core::Deviation<core::ppm> kOneStep{10};
constexpr core::Deviation<core::ppm> kOneStepBack{-10};
constexpr core::Deviation<core::ppm> kHalfLimit{250};
constexpr core::Delay<core::ms> kBeforeDriftPeriod{999};
constexpr core::Delay<core::ms> kAtDriftPeriod{1000};
constexpr core::Delay<core::ms> kAfterDriftPeriod{1001};

/// Enough periods to reach any trim.
constexpr int kManyPeriods = 200;

/// One millisecond, to stand on either side of a time.
constexpr core::Delay<core::ms> kOneMs{1};

/// The waits of the reconnection.
constexpr auto kBackoffSteps = std::to_array<core::Delay<core::ms>>(
    {core::Delay<core::ms>{1000}, core::Delay<core::ms>{2000},
     core::Delay<core::ms>{5000}, core::Delay<core::ms>{10000},
     core::Delay<core::ms>{10000}, core::Delay<core::ms>{10000}});
constexpr core::Delay<core::ms> kFirstWait{1000};
constexpr core::Delay<core::ms> kSecondWait{2000};
constexpr core::Delay<core::ms> kFormatPause{30000};
constexpr core::Delay<core::ms> kSteadyTime{60000};

/// Longer than any wait.
constexpr core::Delay<core::ms> kLongAfter{3600000};

/// The limit of the web radio to let go of the output.
constexpr core::Delay<core::ms> kYieldTime{3000};

/// Three frames of the phone as they travel, and one stray byte.
constexpr std::string_view kPhoneBytes(
    "\x01\x00\xff\xff\x34\x12\x00\x80\xff\x7f\xcd\xab\x55", 13);
constexpr std::size_t kPhoneFrames = 3;

/// The samples they spell.
constexpr auto kPhoneSamples = std::to_array<std::int16_t>(
    {1, -1, 4660, -32768, 32767, -21555});

/// Room for more frames than the bytes hold.
constexpr std::size_t kPhoneRoom = 8;

}  // namespace stream_test
