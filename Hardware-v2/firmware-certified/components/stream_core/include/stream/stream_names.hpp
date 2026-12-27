// uses-cert: stamp-file GOLD FCD7-5865-4564-519E
/// @file
/// The closed sets of a stream and their names for the health and the JSON.
#pragma once

#include <cstdint>
#include <string_view>

namespace stream {

/// What the compressed bytes are.
enum class StreamCodec : std::uint8_t { Mp3, Aac, Unknown };

/// The states of the web radio.
enum class StreamState : std::uint8_t {
    Idle,
    Connecting,
    Buffering,
    Playing,
    Error,
    PausedUpdate,
    Yielded,
    Unavailable,
};

/// Why the web radio does not play.
enum class StreamError : std::uint8_t {
    InvalidUrl,
    ConnectFailed,
    HttpStatus,
    NotAudio,
    UnsupportedFormat,
    PlaylistLoop,
    DecoderFailed,
    Underrun,
    OutOfMemory,
    AudioOutput,
    Esp32I2sOff,
    DspNotRunning,
    Held,
};

/// Why the decoder failed on a block.
enum class DecodeError : std::uint8_t {
    Fail,
    MemLack,
    DataLack,
    HeaderParse,
    NotSupport,
    BuffNotEnough,
};

/// The name of the codec; "unknown" for a value outside the set.
[[nodiscard]] std::string_view nameOf(StreamCodec codec) noexcept;

/// The name of the state; "unknown" for a value outside the set.
[[nodiscard]] std::string_view nameOf(StreamState state) noexcept;

/// The name of the error; "unknown" for a value outside the set.
[[nodiscard]] std::string_view nameOf(StreamError error) noexcept;

/// The name of the failure; "unknown" for a value outside the set.
[[nodiscard]] std::string_view nameOf(DecodeError error) noexcept;

}  // namespace stream
