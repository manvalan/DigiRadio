// uses-cert: stamp-file GOLD 67FE-0423-6DE3-7AD6
/// @file
/// The tables of the names of the closed sets.

#include "stream/stream_names.hpp"

#include <array>
#include <cstddef>
#include <utility>

#include "stream/stream_constants.hpp"

namespace stream {

namespace {

/// Names of the codecs, in the order of StreamCodec.
constexpr auto kCodecNames = std::to_array<std::string_view>({
    kCodecMp3Name,
    kCodecAacName,
    kUnknownName,
});

/// Names of the states, in the order of StreamState.
constexpr auto kStateNames = std::to_array<std::string_view>({
    kStateIdleName,
    kStateConnectingName,
    kStateBufferingName,
    kStatePlayingName,
    kStateErrorName,
    kStatePausedUpdateName,
    kStateYieldedName,
    kStateUnavailableName,
});

/// Names of the errors, in the order of StreamError.
constexpr auto kErrorNames = std::to_array<std::string_view>({
    kErrorInvalidUrlName,
    kErrorConnectFailedName,
    kErrorHttpStatusName,
    kErrorNotAudioName,
    kErrorUnsupportedName,
    kErrorPlaylistLoopName,
    kErrorDecoderName,
    kErrorUnderrunName,
    kErrorMemoryName,
    kErrorAudioOutputName,
    kErrorI2sOffName,
    kErrorDspName,
    kErrorHeldName,
});

/// Names of the failures of the decoder, in the order of DecodeError.
constexpr auto kDecodeNames = std::to_array<std::string_view>({
    kDecodeFailName,
    kDecodeMemLackName,
    kDecodeDataLackName,
    kDecodeHeaderName,
    kDecodeNotSupportName,
    kDecodeBuffName,
});

static_assert(kCodecNames.size() ==
              std::to_underlying(StreamCodec::Unknown) + 1);
static_assert(kStateNames.size() ==
              std::to_underlying(StreamState::Unavailable) + 1);
static_assert(kErrorNames.size() ==
              std::to_underlying(StreamError::Held) + 1);
static_assert(kDecodeNames.size() ==
              std::to_underlying(DecodeError::BuffNotEnough) + 1);

/// The name of the value in its table, or unknown when it has none.
template <typename Enum, std::size_t Count>
// uses-cert: stamp GOLD 4C4F-B621-1C27-7284
std::string_view nameIn(const std::array<std::string_view, Count>& names,
                        Enum value) noexcept
{
    const auto index = static_cast<std::size_t>(std::to_underlying(value));
    return index < Count ? names[index] : kUnknownName;
}

}  // namespace

// uses-cert: stamp GOLD 5EFD-96FD-8182-BB74
std::string_view nameOf(StreamCodec codec) noexcept
{
    return nameIn(kCodecNames, codec);
}

// uses-cert: stamp GOLD 9A21-18BE-6E53-5F3B
std::string_view nameOf(StreamState state) noexcept
{
    return nameIn(kStateNames, state);
}

// uses-cert: stamp GOLD 310C-612D-9ECA-6AE9
std::string_view nameOf(StreamError error) noexcept
{
    return nameIn(kErrorNames, error);
}

// uses-cert: stamp GOLD 5A29-5036-5186-BE58
std::string_view nameOf(DecodeError error) noexcept
{
    return nameIn(kDecodeNames, error);
}

}  // namespace stream
