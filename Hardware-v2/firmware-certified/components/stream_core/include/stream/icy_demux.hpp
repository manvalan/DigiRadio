// uses-cert: stamp-file GOLD EB65-777C-DD39-1346
/// @file
/// ICY metadata taken out of the audio of a station.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

#include "stream/stream_constants.hpp"
#include "stream/stream_title.hpp"
#include "stream/stream_values.hpp"

namespace stream {

/// Where the audio bytes of a station go.
// uses-cert: stamp GOLD C7A3-8F6F-0D37-D34F
class IAudioBytes {
public:
    virtual ~IAudioBytes() = default;

    /// Takes the next audio bytes, in order; the span lives for the call.
    virtual void appendAudio(std::span<const std::uint8_t> bytes) = 0;
};

/// Separates audio and metadata, however the bytes are cut into reads.
/// After every interval of audio comes one length byte L and L * 16 bytes
/// of metadata. One object follows one connection.
// uses-cert: stamp GOLD A385-C485-C8EA-1E70
class IcyDemux {
public:
    /// A stream with the interval its headers declare.
    explicit IcyDemux(IcyMetaInterval interval) noexcept;

    /// Takes the next bytes of the connection and gives out their audio.
    void push(std::span<const std::uint8_t> in, IAudioBytes& out);

    /// The last title announced; empty before the first.
    [[nodiscard]] const StreamTitle& title() const noexcept;

    /// How many times the title changed.
    [[nodiscard]] std::uint32_t titleChanges() const noexcept;

private:
    void takeAudio(std::span<const std::uint8_t>& in, IAudioBytes& out);
    void takeLength(std::span<const std::uint8_t>& in) noexcept;
    void takeMetadata(std::span<const std::uint8_t>& in) noexcept;
    void readTitle() noexcept;

    IcyMetaInterval interval_;
    std::size_t audioLeft_;
    std::size_t metadataLeft_ = 0;
    std::size_t blockSize_ = 0;
    std::array<char, kMaxIcyBlockBytes> block_{};
    StreamTitle title_;
    std::uint32_t changes_ = 0;
};

}  // namespace stream
