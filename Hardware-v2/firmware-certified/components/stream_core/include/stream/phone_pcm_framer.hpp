// uses-cert: stamp-file GOLD 7DEC-4CAB-0F68-B918
/// @file
/// The bytes of the phone, as they come from TCP, into stereo frames.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

#include "stream/pcm_frame.hpp"
#include "stream/stream_constants.hpp"

namespace stream {

/// A frame as the phone sends it: s16le stereo, kPhoneFrameBytes bytes.
using PhoneFrame = StereoFrame;

/// Cuts the flow of one session into frames; the bytes of a frame not yet
/// whole stay for the next call. One object follows one connection.
// uses-cert: stamp GOLD E74F-A66B-87E6-6795
class PhonePcmFramer {
public:
    /// Turns bytes into frames until in is used up or room is full; both
    /// are left with what was not used.
    void frame(std::span<const std::uint8_t>& in,
               std::span<PhoneFrame>& room) noexcept;

private:
    std::array<std::uint8_t, kPhoneFrameBytes> partial_{};
    std::size_t held_ = 0;
};

}  // namespace stream
