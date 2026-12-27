// uses-cert: stamp-file GOLD 1EB2-7226-33D8-18E8
/// @file
/// Values of the streams, grouped by topic.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <string_view>

#include "core/quantity.hpp"

namespace stream {

// --- texts ---------------------------------------------------------------

/// Spaces that may surround a value in a header or in a playlist line.
constexpr std::string_view kBlankChars = " \t\r\n";

// --- URL of a station ----------------------------------------------------

/// Shortest URL accepted.
constexpr std::size_t kMinUrlBytes = 8;

/// Longest URL accepted, as in the first generation.
constexpr std::size_t kMaxUrlBytes = 200;

/// Scheme of a URL in clear.
constexpr std::string_view kPlainScheme = "http://";

/// Scheme of a URL over TLS.
constexpr std::string_view kTlsScheme = "https://";

/// First byte a URL may hold: the one after the space.
constexpr unsigned char kFirstUrlByte = 0x21;

/// Last byte a URL may hold: the one before delete.
constexpr unsigned char kLastUrlByte = 0x7E;

/// Characters that end the authority of a URL.
constexpr std::string_view kAuthorityEnds = "/?#";

/// Smallest port of a URL.
constexpr std::uint32_t kMinPort = 1;

/// Largest port of a URL.
constexpr std::uint32_t kMaxPort = 65535;

/// Bytes of the two brackets around an IPv6 host.
constexpr std::size_t kBracketBytes = 2;

// --- title of the song ---------------------------------------------------

/// Longest title kept, in bytes of UTF-8.
constexpr std::size_t kMaxTitleBytes = 128;

/// Longest UTF-8 sequence.
constexpr std::size_t kMaxUtf8Bytes = 4;

/// First byte that is not a control character.
constexpr unsigned char kFirstPrintableByte = 0x20;

/// The delete control character.
constexpr unsigned char kDeleteByte = 0x7F;

/// What a byte that is no UTF-8 shows as.
constexpr std::string_view kBadByteText = "?";

// --- ICY -----------------------------------------------------------------

/// Largest number of audio bytes between two blocks of metadata.
constexpr std::uint32_t kMaxIcyInterval = 65535;

// --- ring ----------------------------------------------------------------

/// Largest ring of compressed bytes.
constexpr std::int64_t kMaxRingBytes = 262144;

/// Share of the ring that starts the sound at once, in percent.
constexpr std::int64_t kStartFillPercent = 25;

/// A whole, in percent.
constexpr std::int64_t kWholePercent = 100;

/// How long a slow server is waited for before the sound starts anyway.
constexpr core::Delay<core::ms> kStartTimeout{3000};

/// The least the ring holds for the sound to start after kStartTimeout:
/// the smallest prefill of the first generation.
constexpr core::Size<core::bytes> kStartBlockBytes{4096};

// --- audio format --------------------------------------------------------

/// Sample rates of MPEG audio and AAC, in hertz, ascending.
constexpr auto kSampleRates = std::to_array<std::int32_t>(
    {8000, 11025, 12000, 16000, 22050, 24000, 32000, 44100, 48000});

/// Channels a stream may carry.
// uses-cert: stamp GOLD F722-7BF4-F49F-A755
struct ChannelRange {
    /// Mono.
    static constexpr std::uint8_t kMin = 1;
    /// Stereo.
    static constexpr std::uint8_t kMax = 2;
};

/// Bitrates a station may declare, in kbit/s.
// uses-cert: stamp GOLD 07B2-0FB1-C238-CEBD
struct BitrateRange {
    /// Smallest one.
    static constexpr std::uint16_t kMin = 8;
    /// Largest one.
    static constexpr std::uint16_t kMax = 512;
};

/// Largest correction of the drift, either way, in ppm.
constexpr std::int32_t kMaxDriftPpm = 500;

// --- resampler -----------------------------------------------------------

/// The rate of the output towards the DSP.
constexpr core::Frequency<core::Hz> kOutputRate{48000};

/// Input frames each output frame is made from: a cubic needs four.
constexpr std::size_t kInterpolatorTaps = 4;

/// Input frames taken before the first output: the last of them is the one
/// after the second, which the first cubic ends on.
constexpr std::uint64_t kPrimingFrames = 3;

/// One input frame on the fixed-point scale of the position.
constexpr std::uint64_t kPhaseOne = std::uint64_t{1} << 32U;

/// A whole, in parts per million.
constexpr std::int64_t kPpmWhole = 1000000;

/// Coefficients of the cubic Hermite (Catmull-Rom) interpolator.
constexpr float kHermiteHalf = 0.5F;
constexpr float kHermiteThreeHalves = 1.5F;
constexpr float kHermiteFiveHalves = 2.5F;

// --- drift ---------------------------------------------------------------

/// Level of the ring the trim steers to, in percent: half, as in the first
/// generation.
constexpr std::int64_t kDriftTargetPercent = 50;

/// Shortest time between two moves of the trim.
constexpr core::Delay<core::ms> kDriftPeriod{1000};

/// Largest move of the trim at once, in ppm: slow enough not to be heard.
constexpr std::int32_t kDriftStepPpm = 10;

// --- reconnection --------------------------------------------------------

/// Waits after one failure and the next ones; the last one repeats.
constexpr auto kReconnectBackoff = std::to_array<core::Delay<core::ms>>(
    {core::Delay<core::ms>{1000}, core::Delay<core::ms>{2000},
     core::Delay<core::ms>{5000}, core::Delay<core::ms>{10000}});

/// Wait after a format that cannot be played: it will not change soon.
constexpr core::Delay<core::ms> kUnsupportedPause{30000};

/// Sound without a break that makes the backoff start over.
constexpr core::Delay<core::ms> kSteadySound{60000};

// --- priority of the phone -----------------------------------------------

/// How long the web radio has to let go of the output for the phone.
constexpr core::Delay<core::ms> kYieldLimit{3000};

// --- audio of the phone --------------------------------------------------

/// Bytes of one frame of the phone: two samples of 16 bits, little endian.
constexpr std::size_t kPhoneFrameBytes = 4;

// --- names for the health and the JSON -----------------------------------

/// Name of a value that has none.
constexpr std::string_view kUnknownName = "unknown";

/// Names of the codecs.
constexpr std::string_view kCodecMp3Name = "mp3";
constexpr std::string_view kCodecAacName = "aac";

/// Names of the states of the web radio.
constexpr std::string_view kStateIdleName = "idle";
constexpr std::string_view kStateConnectingName = "connecting";
constexpr std::string_view kStateBufferingName = "buffering";
constexpr std::string_view kStatePlayingName = "playing";
constexpr std::string_view kStateErrorName = "error";
constexpr std::string_view kStatePausedUpdateName = "paused_update";
constexpr std::string_view kStateYieldedName = "yielded";
constexpr std::string_view kStateUnavailableName = "unavailable";

/// Names of the errors of the stream.
constexpr std::string_view kErrorInvalidUrlName = "invalid_url";
constexpr std::string_view kErrorConnectFailedName = "connect_failed";
constexpr std::string_view kErrorHttpStatusName = "http_status";
constexpr std::string_view kErrorNotAudioName = "not_audio";
constexpr std::string_view kErrorUnsupportedName = "unsupported_format";
constexpr std::string_view kErrorPlaylistLoopName = "playlist_loop";
constexpr std::string_view kErrorDecoderName = "decoder_failed";
constexpr std::string_view kErrorUnderrunName = "underrun";
constexpr std::string_view kErrorMemoryName = "out_of_memory";
constexpr std::string_view kErrorAudioOutputName = "audio_output";
constexpr std::string_view kErrorI2sOffName = "esp32_i2s_off";
constexpr std::string_view kErrorDspName = "dsp_not_running";
constexpr std::string_view kErrorHeldName = "held";

/// Names of the errors of the decoder.
constexpr std::string_view kDecodeFailName = "fail";
constexpr std::string_view kDecodeMemLackName = "mem_lack";
constexpr std::string_view kDecodeDataLackName = "data_lack";
constexpr std::string_view kDecodeHeaderName = "header_parse";
constexpr std::string_view kDecodeNotSupportName = "not_support";
constexpr std::string_view kDecodeBuffName = "buff_not_enough";

// --- playlists and content types -----------------------------------------

/// Playlists a station may chain before the address counts as a loop.
constexpr std::size_t kMaxPlaylistHops = 3;

/// Characters that end a line of a playlist.
constexpr std::string_view kLineEndChars = "\r\n";

/// The byte order mark of a UTF-8 text.
constexpr std::string_view kUtf8Bom = "\xEF\xBB\xBF";

/// First line of an extended M3U.
constexpr std::string_view kM3uHeader = "#EXTM3U";

/// Start of the tags only HLS uses.
constexpr std::string_view kHlsTagPrefix = "#EXT-X-";

/// First line of a PLS.
constexpr std::string_view kPlsHeader = "[playlist]";

/// Key of an entry of a PLS, before its number.
constexpr std::string_view kPlsFileKey = "File";

/// Content types of MPEG audio.
constexpr std::string_view kMimeMpeg = "audio/mpeg";

/// Content types of AAC.
constexpr std::string_view kMimeAac = "audio/aac";
constexpr std::string_view kMimeAacPlus = "audio/aacp";

/// Content types of playlists.
constexpr std::string_view kMimeAudioXMpegUrl = "audio/x-mpegurl";
constexpr std::string_view kMimeAudioMpegUrl = "audio/mpegurl";
constexpr std::string_view kMimeAppleMpegUrl = "application/vnd.apple.mpegurl";
constexpr std::string_view kMimeAppXMpegUrl = "application/x-mpegurl";
constexpr std::string_view kMimeScpls = "audio/x-scpls";

/// Content types that say nothing: the first bytes decide.
constexpr std::string_view kMimeOctetStream = "application/octet-stream";
constexpr std::string_view kMimeTextPlain = "text/plain";

/// The tag an MP3 file may start with.
constexpr std::string_view kId3Mark = "ID3";

// --- frame headers of MPEG audio and ADTS --------------------------------

/// First byte of the sync word of both.
constexpr std::uint8_t kSyncByte = 0xFF;

/// Second byte of an MPEG audio header: rest of the sync word.
constexpr std::uint8_t kMpegSyncMask = 0xE0;

/// Second byte: the version bits, and their reserved value.
constexpr std::uint8_t kMpegVersionMask = 0x18;
constexpr std::uint8_t kMpegVersionReserved = 0x08;

/// Second byte: the layer bits, and their value for layer III.
constexpr std::uint8_t kMpegLayerMask = 0x06;
constexpr std::uint8_t kMpegLayerThree = 0x02;

/// Third byte: the bitrate and rate fields, all ones when invalid.
constexpr std::uint8_t kMpegBitrateMask = 0xF0;
constexpr std::uint8_t kMpegRateMask = 0x0C;

/// Bytes of an MPEG audio header needed to recognise it.
constexpr std::size_t kMpegHeaderBytes = 3;

/// Second byte of an ADTS header: rest of the sync word and layer 00.
constexpr std::uint8_t kAdtsMask = 0xF6;
constexpr std::uint8_t kAdtsValue = 0xF0;

/// Bytes of an ADTS header needed to recognise it.
constexpr std::size_t kAdtsHeaderBytes = 2;

// --- blocks of ICY metadata ----------------------------------------------

/// Bytes each unit of the length byte stands for.
constexpr std::size_t kIcyLengthUnit = 16;

/// Largest block of metadata: the largest length byte times the unit.
constexpr std::size_t kMaxIcyBlockBytes =
    std::numeric_limits<std::uint8_t>::max() * kIcyLengthUnit;

/// What opens the title in a block of metadata.
constexpr std::string_view kIcyTitleKey = "StreamTitle='";

/// What closes it.
constexpr std::string_view kIcyValueEnd = "';";

}  // namespace stream
